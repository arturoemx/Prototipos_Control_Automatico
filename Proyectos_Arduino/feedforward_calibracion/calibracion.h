#pragma once  //directiva que indica al compilador añadir una vez este archivo
#include <Arduino.h>

// Calibración automática del feedforward: PWM = pendiente * RPM + inter
//
// Barre el PWM desde pwm_min hasta pwm_max en 'intervalos' pasos (intervalos + 1 puntos),
// mide las RPM estabilizadas en cada punto y ajusta una recta por mínimos cuadrados.
// m: 0 = ambos (uno después del otro), 1 = motor 1, 2 = motor 2.
// Devuelve false (e imprime el motivo) si los parámetros no son válidos.
bool calibracionIniciar(int m, int pwmMin, int pwmMax, int intervalos);

bool calibracionActiva();

// Cancela la calibración en curso (no detiene los motores: lo hace quien llama)
void calibracionCancelar();

// Llamar una vez por periodo de control, DESPUÉS de medir las RPM y ANTES de
// calcular las salidas de PWM.
void calibracionTick();
