#include <SoftwareSerial.h>
#include <math.h>
SoftwareSerial mySerial(A0, A1);  // RX, TX
const int PWM2A = 11;             // delante izquierda
const int PWM2B = 3;              // delante derecha
const int PWM0A = 6;              // atras izquierda
const int PWM0B = 5;              // atras derecha
const int DIR_CLK = 4;
const int DIR_EN = 7;
const int DATA = 8;
const int DIR_LATCH = 12;
// Estados de movimiento originales del chasis Mecanum
const int Stop = 0;
const int Move_Forward = 39;
const int Move_Backward = 216;
const int Left_Move = 116;
const int Right_Move = 139;
const int Right_Rotate = 149;
const int Left_Rotate = 106;
const int Upper_Left_Move = 36;
const int Upper_Right_Move = 3;
const int Lower_Left_Move = 80;
const int Lower_Right_Move = 136;
const int Drift_Left = 20;
const int Drift_Right = 10;
// Velocidades PWM de motores (0 - 255)
int Speed1 = 255;
int Speed2 = 255;
int Speed3 = 255;
int Speed4 = 255;
// Temporización no bloqueante
unsigned long stopTime = 0;
bool moving = false;
// Lectura de trama %x,y,modo#
const byte MAX_FRAME_LEN = 24;
char frameBuffer[MAX_FRAME_LEN];
byte frameIndex = 0;
bool receivingFrame = false;
void Motor(int Dir, int S1, int S2, int S3, int S4) {
  analogWrite(PWM2A, S1);
  analogWrite(PWM2B, S2);
  analogWrite(PWM0A, S3);
  analogWrite(PWM0B, S4);
  digitalWrite(DIR_LATCH, LOW);
  shiftOut(DATA, DIR_CLK, MSBFIRST, Dir);
  digitalWrite(DIR_LATCH, HIGH);
}
// Modo 1: avance, retroceso, diagonales y derrape/desplazamiento Mecanum
int movimientoConDesplazamiento(float x, float y) {
  const float umbral = 0.25f;
  bool tieneX = fabs(x) > umbral;
  bool tieneY = fabs(y) > umbral;
  if (tieneX && tieneY) {
    if (x > 0 && y > 0) return Upper_Right_Move;
    if (x < 0 && y > 0) return Upper_Left_Move;
    if (x > 0 && y < 0) return Lower_Right_Move;
    if (x < 0 && y < 0) return Lower_Left_Move;
  }
  if (tieneX && fabs(x) >= fabs(y)) {
    return (x > 0) ? Drift_Right : Drift_Left;
  }
  if (tieneY) {
    return (y > 0) ? Move_Forward : Move_Backward;
  }
  return Stop;
}

// Modo 0: rotación estática sobre el eje
int rotacionEstatica(float x, float y) {
  const float tol = 0.05f;
  const float umbral = 0.2f;
  bool esCeroUno = (fabs(x) <= tol) && (fabs(y - 1.0f) <= tol);
  bool esCeroMenosUno = (fabs(x) <= tol) && (fabs(y + 1.0f) <= tol);
  if (esCeroUno || esCeroMenosUno) {
    return Stop;
  }
  if (x > umbral) {
    return Right_Rotate;
  } else if (x < -umbral) {
    return Left_Rotate;
  }
  return Stop;
}
int calcularPwm(float force, bool hayMovimiento) {
  if (!hayMovimiento || force <= 0.01f) {
    return 0;
  }
  float f = constrain(force, 0.0f, 1.0f);
  const int pwmMin = 120;  // Ajusta según el torque mínimo real de tus motores con carga
  return pwmMin + (int)(f * (255 - pwmMin));
}
void procesarVectorFrame(char *buffer) {
  char *tokenX = strtok(buffer, ",");
  char *tokenY = strtok(NULL, ",");
  char *tokenModo = strtok(NULL, ",");
  char *tokenForce = strtok(NULL, ",");
  if (tokenX == NULL || tokenY == NULL || tokenModo == NULL || tokenForce == NULL) {
    return;
  }
  if (tokenModo[1] != '\0' || (tokenModo[0] != '0' && tokenModo[0] != '1')) {
    return;
  }
  int modo = (tokenModo[0] == '1') ? 1 : 0;
  float vx = atof(tokenX);
  float vy = atof(tokenY);
  float force = atof(tokenForce);
  if (isnan(vx) || isinf(vx) || isnan(vy) || isinf(vy) || isnan(force) || isinf(force)) {
    return;
  }
  int dir = Stop;
  unsigned long duration = 100;
  if (modo == 1) {
    dir = movimientoConDesplazamiento(vx, vy);
    duration = 250;
  } else {
    dir = rotacionEstatica(vx, vy);
    duration = 100;
  }
  if (dir == Stop) {
    Motor(Stop, 0, 0, 0, 0);
    moving = false;
  } else {
    int pwm = 255;
    if (modo == 1) pwm = calcularPwm(force, dir != Stop);
    Motor(dir, pwm, pwm, pwm, pwm);
    stopTime = millis() + duration;
    moving = true;
  }
}
void setup() {
  mySerial.begin(9600);
  Serial.begin(9600);
  pinMode(DIR_CLK, OUTPUT);
  pinMode(DATA, OUTPUT);
  pinMode(DIR_EN, OUTPUT);
  pinMode(DIR_LATCH, OUTPUT);
  pinMode(PWM0B, OUTPUT);
  pinMode(PWM0A, OUTPUT);
  pinMode(PWM2A, OUTPUT);
  pinMode(PWM2B, OUTPUT);
  Motor(Stop, 0, 0, 0, 0);
}

void loop() {
  if (moving && (long)(millis() - stopTime) >= 0) {
    Motor(Stop, 0, 0, 0, 0);
    moving = false;
  }
  while (mySerial.available() > 0) {
    char c = mySerial.read();
    if (c == '%') {
      receivingFrame = true;
      frameIndex = 0;
      frameBuffer[0] = '\0';
    } else if (receivingFrame && c == '#') {
      frameBuffer[frameIndex] = '\0';
      receivingFrame = false;
      procesarVectorFrame(frameBuffer);
      frameIndex = 0;
    } else if (receivingFrame) {
      if (frameIndex < MAX_FRAME_LEN - 1) {
        frameBuffer[frameIndex++] = c;
      } else {
        receivingFrame = false;
        frameIndex = 0;
      }
    }
  }
}