#include "config.h"
#include "encoder.h"
#include "motor.h"
#include "calibracion.h"
#include "comandos.h"

unsigned long previousMillis = 0;

void setup() {
  Serial.begin(115200);
  motorInit();
  encoderInit();
}

void loop() {
  //Comandos por puerto serie (M de motor en PWM, R para RPM, C para calibrar, S para detener o RPM suelto)
  comandosLeer();

  unsigned long currentMillis = millis();
  if (currentMillis - previousMillis >= PERIODO_MS) {
    previousMillis = currentMillis;

    //Medición de RPM
    for (uint8_t i = 0; i < NUM_MOTORES; i++) {
      mot[i].rpm = encoderLeerRPM(i, mot[i].ppr);
    }

    //Calibración (si está activa, fija el PWM de los motores)
    calibracionTick();

    //Salida según modo: PWM directo o feedforward + PID
    for (uint8_t i = 0; i < NUM_MOTORES; i++) {
      int pwm = motorCalcularSalida(mot[i]);
      motorEscribirPWM(i, pwm);
    }

    //Datos por serial, para verlo en el monitor hay que quitar los comentarios
    Serial.print(",RPM1:");   Serial.print(mot[0].rpm);
    Serial.print(",RPM2:");   Serial.print(mot[1].rpm);
    Serial.print(",Err1:");   Serial.print(mot[0].error);
    Serial.print(",Err2:");   Serial.print(mot[1].error);
    Serial.print(",PID1:");   Serial.print(mot[0].salidaPID);
    Serial.print(",PID2:");   Serial.println(mot[1].salidaPID);
  }
}
