#include "calibracion.h"
#include "config.h"
#include "motor.h"

// --- Ajustes de la calibración (en ticks de PERIODO_MS = 50 ms) ---
static const uint8_t  MAX_PUNTOS      = 16;     // intervalos máximos = MAX_PUNTOS - 1
static const uint16_t TICKS_ASENTAR   = 40;     // 2.0 s para estabilizar cada punto
static const uint16_t TICKS_MEDIR     = 20;     // 1.0 s de promedio
static const uint16_t TICKS_PAUSA     = 40;     // 2.0 s entre un motor y el otro (modo ambos)
static const float    RPM_MIN_VALIDO  = 5.0;    // por debajo se considera zona muerta y se descarta

enum Estado { CAL_OFF, CAL_PAUSA, CAL_ASENTAR, CAL_MEDIR };

static Estado   estado = CAL_OFF;
static uint8_t  cur = 0, ultimo = 0;            // motor en calibración y último de la secuencia
static int      pmin = 0, pmax = 0, intervalos = 1;
static uint8_t  k = 0;                          // punto actual
static uint16_t ticks = 0;
static float    sumaRPM = 0;
static uint16_t nMed = 0;
static float    px[MAX_PUNTOS], py[MAX_PUNTOS]; // x = RPM medida, y = PWM aplicado
static uint8_t  nValidos = 0;

static int pwmPunto(uint8_t punto) {
  return pmin + (int)(((long)(pmax - pmin) * punto + intervalos / 2) / intervalos);
}

static void soltarTodos() {
  for (uint8_t i = 0; i < NUM_MOTORES; i++) motorSetPWM(i, 0);
}

static void empezarMotor(uint8_t i) {
  cur = i;
  k = 0;
  nValidos = 0;
  ticks = 0;
  estado = CAL_ASENTAR;
  soltarTodos();
  motorSetPWM(cur, pwmPunto(0));
  Serial.print(F("#CAL inicio M")); Serial.println(cur + 1);
}

// Regresión lineal por mínimos cuadrados
static void terminarMotor() {
  Serial.print(F("#CAL M")); Serial.print(cur + 1);
  if (nValidos < 2) {
    Serial.println(F(" sin puntos validos suficientes: se conserva la calibracion anterior"));
    return;
  }

  float xm = 0, ym = 0;
  for (uint8_t j = 0; j < nValidos; j++) { xm += px[j]; ym += py[j]; }
  xm /= nValidos;
  ym /= nValidos;

  float sxx = 0, sxy = 0, syy = 0;
  for (uint8_t j = 0; j < nValidos; j++) {
    float dx = px[j] - xm, dy = py[j] - ym;
    sxx += dx * dx;
    sxy += dx * dy;
    syy += dy * dy;
  }
  if (sxx <= 0) {
    Serial.println(F(" RPM sin variacion: se conserva la calibracion anterior"));
    return;
  }

  float pend  = sxy / sxx;
  float inter = ym - pend * xm;
  float r2    = (syy > 0) ? (sxy * sxy) / (sxx * syy) : 1.0;

  mot[cur].pendiente = pend;      // se aplica ya (en RAM; se pierde al reiniciar)
  mot[cur].inter     = inter;

  Serial.print(F(" pendiente="));  Serial.print(pend, 4);
  Serial.print(F(" inter="));      Serial.print(inter, 2);
  Serial.print(F(" R2="));         Serial.print(r2, 4);
  Serial.print(F(" puntos="));     Serial.println(nValidos);
}

bool calibracionIniciar(int m, int pwmMin, int pwmMax, int n) {
  if (estado != CAL_OFF)            { Serial.println(F("#ERR cal: ya hay una calibracion en curso")); return false; }
  if (m < 0 || m > 2)               { Serial.println(F("#ERR cal: motor debe ser 0, 1 o 2")); return false; }
  if (pwmMin < 0 || pwmMax > 255 || pwmMin >= pwmMax)
                                    { Serial.println(F("#ERR cal: se requiere 0 <= pwm_min < pwm_max <= 255")); return false; }
  if (n < 1 || n > MAX_PUNTOS - 1 || n > pwmMax - pwmMin)
                                    { Serial.print(F("#ERR cal: intervalos entre 1 y ")); Serial.println(MAX_PUNTOS - 1); return false; }

  pmin = pwmMin;
  pmax = pwmMax;
  intervalos = n;

  if (m == 0)      { ultimo = NUM_MOTORES - 1; empezarMotor(0); }
  else             { ultimo = m - 1;           empezarMotor(m - 1); }

  Serial.print(F("#CAL parametros: pwm ")); Serial.print(pmin);
  Serial.print(F("..")); Serial.print(pmax);
  Serial.print(F(", puntos ")); Serial.println(intervalos + 1);
  return true;
}

bool calibracionActiva() {
  return estado != CAL_OFF;
}

void calibracionCancelar() {
  if (estado == CAL_OFF) return;
  estado = CAL_OFF;
  Serial.println(F("#CAL cancelada"));
}

void calibracionTick() {
  if (estado == CAL_OFF) return;
  ticks++;

  switch (estado) {
    case CAL_PAUSA:
      if (ticks >= TICKS_PAUSA) empezarMotor(cur + 1);
      break;

    case CAL_ASENTAR:
      if (ticks >= TICKS_ASENTAR) {
        estado = CAL_MEDIR;
        ticks = 0;
        sumaRPM = 0;
        nMed = 0;
      }
      break;

    case CAL_MEDIR:
      sumaRPM += mot[cur].rpm;
      nMed++;
      if (ticks >= TICKS_MEDIR) {
        float rpmProm = sumaRPM / nMed;
        int pwm = pwmPunto(k);

        Serial.print(F("#CAL M")); Serial.print(cur + 1);
        Serial.print(F(" pwm=")); Serial.print(pwm);
        Serial.print(F(" rpm=")); Serial.println(rpmProm, 2);

        if (rpmProm >= RPM_MIN_VALIDO) {
          px[nValidos] = rpmProm;
          py[nValidos] = pwm;
          nValidos++;
        }

        k++;
        ticks = 0;
        if (k <= intervalos) {
          motorSetPWM(cur, pwmPunto(k));
          estado = CAL_ASENTAR;
        } else {
          terminarMotor();
          if (cur < ultimo) {
            soltarTodos();
            estado = CAL_PAUSA;
          } else {
            estado = CAL_OFF;
            motorParar();
            Serial.println(F("#CAL fin"));
          }
        }
      }
      break;

    default:
      break;
  }
}
