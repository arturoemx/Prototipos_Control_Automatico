#include "comandos.h"
#include "config.h"
#include "motor.h"
#include "calibracion.h"
#include <stdlib.h>
#include <ctype.h>

static char buf[32];
static uint8_t len = 0;
static bool desbordado = false;

// Aplica la acción al motor m (0 = ambos, 1, 2 = individual)
static void aplicarPWM(int m, int pwm) {
  for (uint8_t i = 0; i < NUM_MOTORES; i++)
    if (m == 0 || m == i + 1) motorSetPWM(i, pwm);
}
// Misma función que en aplicarPWM pero con RPM
static void aplicarRPM(int m, float rpm) {
  for (uint8_t i = 0; i < NUM_MOTORES; i++)
    if (m == 0 || m == i + 1) motorSetRPM(i, rpm);
}

// s apunta al dígito del motor. Devuelve el inicio del valor (tras separadores) o nullptr.
static const char* parseMotor(const char* s, int& m) {
  if (s[0] < '0' || s[0] > '2') return nullptr;
  m = s[0] - '0';
  const char* p = s + 1;
  while (*p == ' ' || *p == ',') p++;
  return (*p) ? p : nullptr;
}

// Lee exactamente 'cuantos' enteros separados por comas/espacios; no admite texto sobrante.
static bool leerEnteros(const char* p, long* out, uint8_t cuantos) {
  for (uint8_t j = 0; j < cuantos; j++) {
    while (*p == ' ' || *p == ',') p++;
    char* fin = nullptr;
    out[j] = strtol(p, &fin, 10);
    if (fin == p) return false;
    p = fin;
  }
  while (*p == ' ') p++;
  return *p == 0;
}

static void procesarComando(const char* s) {
  // Durante la calibración solo se acepta la parada
  if (calibracionActiva() && s[0] != 'S') {
    Serial.println(F("#ERR calibrando: envia S para cancelar"));
    return;
  }

  switch (s[0]) {
    case 'M': {
      int m = 0;
      const char* v = parseMotor(s + 1, m);
      char* fin = nullptr;
      long pwm = v ? strtol(v, &fin, 10) : 0;
      if (!v || fin == v || *fin) { Serial.println(F("#ERR formato: M<0-2>,<pwm>")); return; }
      pwm = constrain(pwm, 0, 255);
      aplicarPWM(m, (int)pwm);
      Serial.print(F("#OK M")); Serial.print(m); Serial.print(','); Serial.println(pwm);
      break;
    }
    case 'R': {
      int m = 0;
      const char* v = parseMotor(s + 1, m);
      char* fin = nullptr;
      double rpm = v ? strtod(v, &fin) : 0;
      if (!v || fin == v || *fin || rpm < 0) { Serial.println(F("#ERR formato: R<0-2>,<rpm>")); return; }
      rpm = constrain(rpm, R_min, R_max);
      aplicarRPM(m, (float)rpm);
      Serial.print(F("#OK R")); Serial.print(m); Serial.print(','); Serial.println(rpm);
      break;
    }
    case 'C': {
      int m = 0;
      const char* v = parseMotor(s + 1, m);
      long a[3];
      if (!v || !leerEnteros(v, a, 3)) {
        Serial.println(F("#ERR formato: C<0-2>,<pwm_min>,<pwm_max>,<intervalos>"));
        return;
      }
      calibracionIniciar(m, (int)a[0], (int)a[1], (int)a[2]);   // imprime sus propios mensajes
      break;
    }
    case 'S':
      calibracionCancelar();
      motorParar();
      Serial.println(F("#OK S"));
      break;
    default: {
      // Compatibilidad: un número solo = RPM para ambos motores
      if (isdigit(s[0]) || s[0] == '.') {
        char* fin = nullptr;
        double rpm = strtod(s, &fin);
        if (fin != s && !*fin) {
          rpm = constrain(rpm, R_min, R_max);
          aplicarRPM(0, (float)rpm);
          Serial.print(F("#OK R0,")); Serial.println(rpm);
          return;
        }
      }
      Serial.println(F("#ERR comando"));
    }
  }
}

void comandosLeer() {
  while (Serial.available() > 0) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      if (desbordado) {
        Serial.println(F("#ERR linea demasiado larga"));
      } else if (len > 0) {
        buf[len] = 0;
        procesarComando(buf);
      }
      len = 0;
      desbordado = false;
    } else if (c == ' ' && len == 0) {
      // ignora espacios iniciales
    } else if (len < sizeof(buf) - 1) {
      buf[len++] = toupper(c);
    } else {
      desbordado = true;
    }
  }
}
