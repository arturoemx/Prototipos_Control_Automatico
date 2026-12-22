#pragma once        //directiva que indica al compilador añadir una vez este archivo
#include <Arduino.h>

// Lee el puerto serie sin bloquear y ejecuta los comandos completos recibidos.
// Llamar en cada vuelta de loop().
//
// Comandos (terminados en salto de línea, no distinguen mayúsculas):
//   M<m>,<pwm>                        PWM directo en lazo abierto  (m: 0=ambos, 1, 2; pwm 0-255)
//   R<m>,<rpm>                        Referencia de RPM con PID    (m: 0=ambos, 1, 2)
//   C<m>,<pwm_min>,<pwm_max>,<n>      Calibración del feedforward  (n = intervalos, n+1 puntos)
//   <rpm>                             Compatibilidad: RPM para ambos motores (como antes)
//   S                                 Parada total / cancela calibración
// Mientras hay una calibración activa solo se acepta S.
// Las respuestas empiezan con '#' para poder filtrarlas del flujo de datos.
void comandosLeer();
