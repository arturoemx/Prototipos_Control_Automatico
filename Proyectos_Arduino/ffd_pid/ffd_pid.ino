//############################### Pines para usar ###############################
const int pwmPin = 9;        // Salida al motor 1
const int pwmPinB = 10;      // Salida al motor 2
const int encoderPinA = 2;   // Canal A del encoder 1
const int encoderPinB = 3;   // Canal A del encoder 2
const int Pin_HIGHA = 5;
const int Pin_LOWA = 6;
const int Pin_HIGHB = 7;
const int Pin_LOWB = 8;

//############################### Parámetros del sistema ###############################
const float R_max = 320.0;  // Velocidad máxima deseada (RPM)
const float R_min = 0.0;
const float dt = 0.05;      // Tiempo entre ciclos (50 ms)
float PPR = 374.0;          // Pulsos por revolución del motor 1
float PPR2 = 374.0;         // Pulsos por revolución del motor 2

//############################### Calibración (Mínimos Cuadrados) ###############################
const float M1_PENDIENTE = 0.2937;
const float M1_INTERSECCION = -2.57;

const float M2_PENDIENTE = 0.3110;
const float M2_INTERSECCION = 4.86;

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
float lastError = 0;
float lastError2 = 0;

//############################### Constantes PID (Ajustadas para acompañar al Feedforward) ###############################
// Nota: Se reducen respecto al PID puro porque el Feedforward ya aporta ~90% del PWM
float Kp = 1.8;   
float Ki = 42.2;   
float Kd = 0.00625;

unsigned long previousMillis = 0;

void setup() {
  Serial.begin(115200);
  pinMode(pwmPin, OUTPUT);
  pinMode(pwmPinB, OUTPUT);
  pinMode(Pin_HIGHA, OUTPUT);  
  pinMode(Pin_LOWA, OUTPUT);
  pinMode(Pin_HIGHA, OUTPUT);  
  pinMode(Pin_LOWB, OUTPUT);
  pinMode(encoderPinA, INPUT_PULLUP);
  pinMode(encoderPinB, INPUT_PULLUP);

  attachInterrupt(digitalPinToInterrupt(encoderPinA), encoderISR, RISING);
  attachInterrupt(digitalPinToInterrupt(encoderPinB), encoderISR2, RISING);
  
  digitalWrite(Pin_HIGHA, HIGH);  
  digitalWrite(Pin_LOWA, LOW);
  digitalWrite(Pin_HIGHB, HIGH);  
  digitalWrite(Pin_LOWB, LOW);
}

void loop() {
  if (Serial.available() > 0) {
    String entrada = Serial.readStringUntil('\n');
    entrada.trim();
    if (entrada.length() > 0) {
      float val = entrada.toFloat();
      if (val >= 0.0) {
        referencia = constrain(val, R_min, R_max);
      }
    }
  }

  unsigned long currentMillis = millis();
  if (currentMillis - previousMillis >= 50) {
    previousMillis = currentMillis;
  
    // Calcular velocidad
    noInterrupts();
    long currentEncoder = encoderCount;
    long currentEncoder2 = encoderCount2;
    interrupts();

    float velocidad = (currentEncoder - lastEncoderCount) / dt;
    lastEncoderCount = currentEncoder;
    float velocidad2 = (currentEncoder2 - lastEncoderCount2) / dt;
    lastEncoderCount2 = currentEncoder2;

    float rpm = (velocidad / PPR) * 60.0;
    float rpm2 = (velocidad2 / PPR2) * 60.0;

    // Si la referencia es 0, detener motores y limpiar acumuladores
    if (referencia <= 0.0) {
      integral = 0;
      integral2 = 0;
      lastError = 0;
      lastError2 = 0;
      analogWrite(pwmPin, 0);
      analogWrite(pwmPinB, 0);
      return;
    }

    // 1. Cálculo de Prealimentación (Feedforward) usando tus rectas de calibración
    float ff1 = (M1_PENDIENTE * referencia) + M1_INTERSECCION;
    float ff2 = (M2_PENDIENTE * referencia) + M2_INTERSECCION;

    // 2. Cálculo del PID (Corrección de error residual)
    error = referencia - rpm;
    error2 = referencia - rpm2;

    float P = Kp * error;
    float P_2 = Kp * error2;

    float D = Kd * ((error - lastError) / dt);
    float D_2 = Kd * ((error2 - lastError2) / dt);

    // Anti-windup: limitar la integral para evitar saturación
    integral += (error * dt);
    integral = constrain(integral, -50.0 / Ki, 50.0 / Ki);
    
    integral2 += (error2 * dt);
    integral2 = constrain(integral2, -50.0 / Ki, 50.0 / Ki);

    float I = Ki * integral;
    float I_2 = Ki * integral2;

    lastError = error;
    lastError2 = error2;   

    // 3. Salida Total = Feedforward + PID
    float salida = ff1 + P + I + D;
    float salida2 = ff2 + P_2 + I_2 + D_2;

    int salidaPWM = constrain((int)round(salida), 0, 255);
    int salidaPWM2 = constrain((int)round(salida2), 0, 255);

    analogWrite(pwmPin, salidaPWM);
    analogWrite(pwmPinB, salidaPWM2);

    // Señales para el Serial Plotter
    //Serial.print("Ref:");   Serial.print(referencia);
    Serial.print(",RPM1:"); Serial.print(rpm);
    Serial.print(",Err1:"); Serial.print(error);
    Serial.print(",PWM1:"); Serial.print(salida);
    //Serial.print(",FF1:");  Serial.print(ff1);
    Serial.print(",RPM2:"); Serial.print(rpm2);
    Serial.print(",Err2:"); Serial.print(error2);
    Serial.print(",PWM2:"); Serial.println(salida2);
    //Serial.print(",FF2:");  Serial.println(ff2);
  }
}

void encoderISR() {
  encoderCount++;
}

void encoderISR2() {
  encoderCount2++;  
}
