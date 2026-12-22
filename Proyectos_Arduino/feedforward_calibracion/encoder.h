#pragma once      //directiva que indica al compilador añadir una vez este archivo
#include <Arduino.h>

// Configura pines y registra las interrupciones de ambos encoders
void encoderInit();

// RPM del motor i desde la última llamada (ppr = pulsos por revolución)
float encoderLeerRPM(uint8_t i, float ppr);
