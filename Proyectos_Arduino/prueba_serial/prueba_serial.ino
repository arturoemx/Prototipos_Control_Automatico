//############################### Pines para usar ###############################
const int pwmPin = 9;        //Salida al motor 1
const int pwmPinB = 10;      //Salida al motor 2
const int encoderPinA = 2;   //Canal A del encoder 1
const int encoderPinB = 3;   //Canal A del encoder 2
const int Pin_LOW = 7;
const int Pin_HIGH = 8;
const int Pin_LOWB = 5;
const int Pin_HIGHB = 6;
//############################### Parámetros del sistema ###############################
int valorRecibido = 0.0;
const float R_max = 220.0;  // Velocidad máxima deseada (ej. RPM)
const float R_min = 0.0;
const float dt = 0.05;      // Tiempo entre ciclos (50 ms)
float PPR = 374.0;          //Pulsos por revolución del motor 1
float PPR2 = 374.0;          //Pulsos por revolución del motor 2
//############################### Encoder ###############################
volatile long encoderCount = 0;
volatile long encoderCount2 = 0;
long lastEncoderCount = 0;
long lastEncoderCount2 = 0;
//############################### PID ###############################
float referencia = 0;
float error = 0;
float error2 = 0;
float integral = 0;
float integral2 = 0;
float tmpInt = 0;
float tmpInt2 = 0;
float derivada = 0;
float derivada2 = 0;
float lastError = 0;
float lastError2 = 0;
//############################### Constantes PID  ###############################
float Kp = 0.93;   
float Ki = 44.2;   
float Kd = 0.00630;
//Para el conteo de tiempo
unsigned long previousMillis = 0;
void setup() {
  Serial.begin(115200); // Inicializa la comunicación serie a 115200 baudios
  pinMode(pwmPin, OUTPUT);
  pinMode(pwmPinB, OUTPUT);
  pinMode(Pin_LOW, OUTPUT);  
  pinMode(Pin_HIGH, OUTPUT);
  pinMode(Pin_LOWB, OUTPUT);  
  pinMode(Pin_HIGHB, OUTPUT);
  pinMode(encoderPinA, INPUT_PULLUP);
  pinMode(encoderPinB, INPUT_PULLUP);

  attachInterrupt(digitalPinToInterrupt(encoderPinA), encoderISR, RISING);
  attachInterrupt(digitalPinToInterrupt(encoderPinB), encoderISR2, RISING);
  digitalWrite(Pin_HIGH, HIGH);  
  digitalWrite(Pin_LOW, LOW);
  digitalWrite(Pin_HIGHB, HIGH);  
  digitalWrite(Pin_LOWB, LOW);
}

void loop() {
  // Verifica si hay datos disponibles en el puerto serie
  if (Serial.available() > 0) {
    String entrada = Serial.readStringUntil('\n');      //Detecta si hay un salto de línea
    entrada.trim();                                     //Elimina caracteres invisibles
    if (entrada.length() > 0) {                         //Verifica si es una entrada válida
      float val = entrada.toFloat();                    //Convierte el valor de entrada a número flotante
      // Solo actualiza la referencia si se recibió un número válido
      if (val >= 0.0) {
        referencia = constrain(val, R_min, R_max);      //Se restringe que sea un número dentro del límite
      }
    }
  }
  unsigned long currentMillis = millis();         //Se inicia la captura de tiempo
  if (currentMillis - previousMillis >= 50) {     //Se capturan periodos de 50 ms
    previousMillis = currentMillis;               //Se actualiza el último periodo para comparar con el actual
  
    // Calcular velocidad (en pulsos por 50ms)
    noInterrupts();
    long currentEncoder = encoderCount;           //Se toma el valor actual del encoder con la interrupción
    long currentEncoder2 = encoderCount2;
    interrupts();
    float velocidad = (currentEncoder - lastEncoderCount) / dt; //Se calcula la velocidad con v= delta_x/dt
    lastEncoderCount = currentEncoder;                          //Actualizamos el último valor del encoder
    float velocidad2 = (currentEncoder2 - lastEncoderCount2) / dt;
    lastEncoderCount2 = currentEncoder2;
    //Convertir pulsos a RPM
    float rpm = (velocidad/PPR)*60.0;
    float rpm2 = (velocidad2/PPR2)*60.0;
    //Algoritmo del PID
    error = referencia - rpm;                         //Se calcula el error con los rpm de referencia y los reales
    error2 = referencia - rpm2;
    float P = Kp * error;                             //Cálculo de la constante proporcional
    float P_2 = Kp*error2;
    float D = Kd * ((error-lastError)/dt);            //Cálculo de la constante derivativa
    float D_2 = Kd*((error2-lastError2)/dt);
    integral  += (error * dt);                //Valor temporal en la integral para evitar saturación
    //integral = constrain(integral, 0.0, 100000.0 / Ki);
    integral2 += (error2 * dt);
    //integral2 = constrain(integral2, 0.0, 10000.0 / Ki);
    float I = Ki * integral;                            //Cálculo de la contante integral
    float I_2 = Ki * integral2;
    lastError = error;                                //Se actualiza el valor del último error
    lastError2 = error2;   
    float salida = P + I + D;
    float salida2 = P_2 + I_2 + D_2;
    int salidaPWM = constrain((int)(salida), 0, 255);     //Salida final al pin PWM del Arduino
    int salidaPWM2 = constrain((int) (salida2), 0, 255);
    analogWrite(pwmPin, salidaPWM);                                    // PWM constante en una sola dirección
    analogWrite(pwmPinB, salidaPWM2);
    //Señales para ver en el graficador
    Serial.print("Ref:");   Serial.print(referencia);
    Serial.print(",RPM1:"); Serial.print(rpm);
    Serial.print(",Err1:"); Serial.print(error);
    Serial.print(",PWM1:"); Serial.print(salida);
    Serial.print(",RPM2:"); Serial.print(rpm2);
    Serial.print(",Err2:"); Serial.print(error2);
    Serial.print(",PWM2:"); Serial.print(salida2);
    Serial.print(",Integral:"); Serial.print(integral);
    Serial.print(",Integral_2:"); Serial.println(integral2);
  }
}
void encoderISR() {
  encoderCount++;  // Siempre incrementa,   solo gira en un sentido
}
void encoderISR2(){
  encoderCount2++;  
}
