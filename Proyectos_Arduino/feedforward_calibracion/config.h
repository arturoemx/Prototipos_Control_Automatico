#pragma once    //directiva que indica al compilador añadir una vez este archivo
#include <Arduino.h>

//############################### Parámetros del sistema ###############################
const uint8_t NUM_MOTORES = 2;

const float R_max = 220.0;   // Velocidad máxima deseada (RPM)
const float R_min = 0.0;
const float dt    = 0.05;    // Tiempo entre ciclos (50 ms)
const unsigned long PERIODO_MS = 50;

// Encoders (interrupciones externas): motor 1 -> pin 2, motor 2 -> pin 3
const uint8_t PIN_ENC[NUM_MOTORES] = {2, 3};
