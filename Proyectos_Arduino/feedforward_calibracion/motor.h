#pragma once          //directiva que indica al compilador añadir una vez este archivo
#include <Arduino.h>
#include "config.h"

enum Modo { MODO_RPM, MODO_PWM };   //Estados de operación en el motor: rpm y pwm

struct Motor {
  uint8_t pinPWM, pinLow, pinHigh;  // Hardware
  float ppr;                        // Pulsos por revolución
  float pendiente, inter;           // Calibración (feedforward): PWM = pendiente * RPM + intervalos
  // Referencia
  float ref;                        // RPM objetivo (modo RPM)
  // Estado del PID
  float integral, lastError;        // Última medición / cálculo (para imprimir)
  float error, rpm, salidaPID;
  Modo modo;                        // Modo de operación (al final para no alterar el inicializador de mot[])
  int  pwmManual;                   // PWM directo (modo PWM)
};

extern Motor mot[NUM_MOTORES];      //Estructura donde se dan las características numéricas de los motores

// Ganancias PID
extern float Kp, Ki, Kd;

// Configura pines del puente H y fija el sentido de giro
void motorInit();

// Modo RPM: feedforward + PID hacia 'rpm'
void motorSetRPM(uint8_t i, float rpm);

// Modo PWM: lazo abierto, sin PID ni feedforward
void motorSetPWM(uint8_t i, int pwm);

// Detiene todos los motores (modo RPM con referencia 0)
void motorParar();

// Devuelve el PWM 0-255 a aplicar según el modo del motor
int motorCalcularSalida(Motor& m);

// Escribe el PWM en el pin del motor i
void motorEscribirPWM(uint8_t i, int pwm);
