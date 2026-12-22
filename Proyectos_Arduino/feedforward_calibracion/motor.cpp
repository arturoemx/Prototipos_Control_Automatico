#include "motor.h"

//Ganancias PID de ambos motores
float Kp = 1.08;
float Ki = 3.2;
float Kd = 0.0625;

Motor mot[NUM_MOTORES] = {
  //  PWM Low High  PPR  pend    inter   ref  int  lastE err  rpm  sPID  (modo y pwmManual quedan en 0)
  {   9,  6,  5,  374.0, 0.2937, -2.57,  0,   0,   0,    0,   0,   0 },   // Motor 1
  {  10,  8,  7,  374.0, 0.3110,  4.86,  0,   0,   0,    0,   0,   0 }    // Motor 2
};

static float pwmBase(const Motor& m, float rpmObjetivo) {
  /*
   pwmBase - recibe como referencia un dato de la estructura Motor  
   Recibe la velocidad objetivo en rpm, si el rpm objetivo es 0 o menor
   entonces se detiene el motor o los motores en uso, si no es el caso entonces se devuelve
   el valor pwm con base en la ecuación de una línea recta.
                       Y[pwm] = m[pendiente]*X[rpmDeseado] + b[intesección]
*/
  if (rpmObjetivo <= 0.0) return 0.0;
  return (m.pendiente * rpmObjetivo) + m.inter;
}

static void reiniciarPID(Motor& m) {
  /*
      reiniciarPID - se usa cuando se usa el modo PWM, pone en ceros las cuentas realizadas por el controlador PID
      Recibe como entrada por referencia valores de integral, último error y error actual
      
      Esto funciona cuando de entra al modo PWM y reinicia dichas cuentas.
  */
  m.integral = 0;
  m.lastError = 0;
  m.error = 0;
}

void motorInit() {
  /*
      motorInit - inicializa los pines para controlar los motores con el puente H
      No recibe entradas, activa automáticamente los pines de ambos motores
  */
  for (uint8_t i = 0; i < NUM_MOTORES; i++) {
    pinMode(mot[i].pinPWM, OUTPUT);
    pinMode(mot[i].pinLow, OUTPUT);
    pinMode(mot[i].pinHigh, OUTPUT);
    digitalWrite(mot[i].pinHigh, HIGH);
    digitalWrite(mot[i].pinLow, LOW);
  }
}

void motorSetRPM(uint8_t i, float rpm) {
  /*
      motorSetRPM - establece el modo de operación en velocidad RPM.
      Entradas:
          * i -> número del motor a activar: 1, 2 para motor1 y motor2, respectivamente;
                 0 para poner ambos motores en operación RPM, va de la mano con el comando
                                              "R[i],RPM"
          * rpm -> valor rpm deseado, máximo 220 RPM
      esta función no devuelve ningún valor y solo se pueden activar dos motores, si se desean más
      entonces hay que adaptar la lógica.
  */
  mot[i].modo = MODO_RPM;
  mot[i].ref = rpm;
}

void motorSetPWM(uint8_t i, int pwm) {
  /*
      motorSetPWM - establece el modo de operación PWM en los motores, aquí no se aplica el controlador PID;
      funciona de igual manera que motorSetRPM y se activa con el siguiente comando:
                                            "M[i],PWM"
      se restringe a 255 el pwm debido a que el periférico integrado al arduino tiene una resolución de 8 bits,
      no puede generar un pwm mayor a ese valor.
  */
  mot[i].modo = MODO_PWM;
  mot[i].pwmManual = constrain(pwm, 0, 255);
  mot[i].ref = 0;
  reiniciarPID(mot[i]);       // al volver a modo RPM el PID arranca limpio
}

void motorParar() {
  /*
      motorParar - detiene ambos motores en automático cuando se ingresa algunos de estos comandos en el monitor serie:
                          "R0,0"  -> operación en RPM
                          "M0,0"  -> operación en PWM
                          "0"     -> velocidad en RPM
                          "s"     -> comando general
  */
  for (uint8_t i = 0; i < NUM_MOTORES; i++) {
    mot[i].modo = MODO_RPM;
    mot[i].ref = 0;
    mot[i].pwmManual = 0;
  }
}

int motorCalcularSalida(Motor& m) {
  /*
      motorCalcularSalida - determina el valor de salida en el/los motores dependiendo del estado de operación
      en modo PWM se manda el valor a uno o ambos motores el ancho de pulso, ejemplo:
                              "M0,120" - esto manda a ambos motores un valor pwm de 120
      en modo RPM se manda el valor deseado en RPM, se da una prealimentación para ayudar al controlador PID tener un
      error cercano a cero, esta función va de la mano también con los comandos para velocidades en rpm, ejemplos:
                              "R2,120" - manda al motor 2 una velocidad objetivo de 120 RPM
                              "120" o también "R0,120" - manda a ambos motores la misma velocidad objetivo
      Entrada: parámetros por referencia existentes en la estructura Motor
      Salida: valor PWM si se trabaja en ese modo de operación o salida PWM equivalente a la velocidad en RPM con ffd + PID
  */
  // Lazo abierto: PWM directo
  if (m.modo == MODO_PWM) {
    reiniciarPID(m);
    m.salidaPID = m.pwmManual;
    return m.pwmManual;
  }

  // Modo RPM, referencia 0: apaga y reinicia el PID
  if (m.ref <= 0.0) {
    reiniciarPID(m);
    m.salidaPID = 0;
    return 0;
  }

  // Modo RPM: feedforward + PID
  float base = pwmBase(m, m.ref);
  m.error = m.ref - m.rpm;

  float P = Kp * m.error;
  float D = Kd * ((m.error - m.lastError) / dt);

  m.integral += m.error * dt;
  m.integral = constrain(m.integral, -50.0 / Ki, 50.0 / Ki);
  float I = Ki * m.integral;

  m.salidaPID = base + P + I + D;
  m.lastError = m.error;

  return constrain((int)round(m.salidaPID), 0, 255);
}

void motorEscribirPWM(uint8_t i, int pwm) {
  /*
      motorEscribirPWM - manda en los pines de control en el puente H el pwm directo o resultante
      del controlador ffd + pid
      Recibe el pin del motor que activará y la señal pwm.
  */
  analogWrite(mot[i].pinPWM, pwm);
}
