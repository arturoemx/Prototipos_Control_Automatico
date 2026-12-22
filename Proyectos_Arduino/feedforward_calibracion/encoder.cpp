#include "encoder.h"
#include "config.h"
/*
  variables que guardan la cuenta actual y la anterior para el cálculo
  de la velocidad en rpm
*/
static volatile long cuenta[NUM_MOTORES] = {0, 0};
static long ultimaCuenta[NUM_MOTORES]    = {0, 0};
/*
  Rutinas de interrupción para guardar la cuenta de los encoders, solo acumulan
*/
static void isr0() { cuenta[0]++; }
static void isr1() { cuenta[1]++; }

void encoderInit() {
  /*
      encoderInit - inicializa los pines donde va conectado el encoder
      e inicializa las interrupciones externas
  */
  for (uint8_t i = 0; i < NUM_MOTORES; i++) {
    pinMode(PIN_ENC[i], INPUT_PULLUP);
  }
  attachInterrupt(digitalPinToInterrupt(PIN_ENC[0]), isr0, RISING);
  attachInterrupt(digitalPinToInterrupt(PIN_ENC[1]), isr1, RISING);
}

float encoderLeerRPM(uint8_t i, float ppr) {
  /*
      encoderLeerRPM - se almacenan los pulsos contados por el encoder para obtener la velocidad en rpm,
      se calcula la diferencia de pulsos para obtener la velocidad y se actualiza la última cuenta para continuar
      con el 
      Entrada:
        * i - primer motor (1), segundo motor (2), ambos motores (0)
        * ppr - pulsos por revolución previamente calculados
      Salida: velocidad en rpm
  */
  noInterrupts();
  long actual = cuenta[i];
  interrupts();

  long delta = actual - ultimaCuenta[i];
  ultimaCuenta[i] = actual;

  float velocidad = delta / dt;       // pulsos por segundo
  return (velocidad / ppr) * 60.0;    // velocidad en rpm
}
