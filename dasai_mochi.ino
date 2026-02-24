// ============================================================
//  DASAI MOCHI - Sistema de Animaciones con Acelerómetro
//  Hardware: XIAO ESP32-S3 + SSD1306 128x64 + MPU6050
//  Librería: u8g2
// ============================================================
//
//  ESTRUCTURA DE ARCHIVOS:
//  dasai_mochi/
//  ├── dasai_mochi.ino       ← este archivo (lógica principal)
//  ├── animations.h          ← índice y configuración de animaciones
//  ├── anim_idle.h           ← frames de reposo
//  ├── anim_shake.h          ← frames al sacudir
//  ├── anim_sleep.h          ← frames durmiendo
//  ├── anim_happy.h          ← frames feliz (al activarse)
//  ├── anim_startled.h       ← frames sorprendido (movimiento brusco)
//  └── anim_looking.h        ← frames mirando alrededor
//
//  CÓMO AGREGAR UNA ANIMACIÓN NUEVA:
//  1. Crea anim_nueva.h con tus frames en PROGMEM
//  2. En animations.h: #include "anim_nueva.h" y agrega a ANIM_LIST
//  3. En este archivo: agrega lógica de cuándo usarla (opcional)
//  ¡Sin tocar nada más!
// ============================================================

#include <U8g2lib.h>
#include <Wire.h>
#include "animations.h"

// ─── CONFIGURACIÓN DE HARDWARE ───────────────────────────────
// Pantalla SSD1306 128x64 I2C
// Cambia el constructor según tu pantalla:
// SSD1306 128x64:  U8G2_SSD1306_128X64_NONAME_F_HW_I2C
// SSD1306 128x32:  U8G2_SSD1306_128X32_UNIVISION_F_HW_I2C
U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);

// MPU6050 - dirección I2C
#define MPU_ADDR 0x68
#define MPU_PWR  0x6B
#define MPU_ACCEL 0x3B

// ─── PARÁMETROS AJUSTABLES ───────────────────────────────────
#define FRAME_DELAY_MS       80    // velocidad de animación (ms entre frames)
#define SHAKE_THRESHOLD      15000 // umbral para detectar movimiento (valores raw MPU)
#define STARTLED_THRESHOLD   25000 // umbral para movimiento BRUSCO
#define IDLE_TO_SLEEP_MS     15000 // tiempo quieto antes de dormir (15 segundos)
#define HAPPY_DURATION_MS    3000  // duración de la animación "happy" al despertar
#define CHECK_ACCEL_EVERY    5     // revisar acelerómetro cada N frames

// ─── ESTADOS DEL MOCHI ───────────────────────────────────────
enum MochiState {
  STATE_HAPPY,     // al encender o despertar
  STATE_IDLE,      // reposo normal
  STATE_SHAKE,     // siendo sacudido
  STATE_STARTLED,  // movimiento muy brusco
  STATE_LOOKING,   // mirando alrededor (movimiento suave después de quieto)
  STATE_SLEEP      // durmiendo (quieto por mucho tiempo)
};

// ─── VARIABLES GLOBALES ──────────────────────────────────────
MochiState currentState    = STATE_HAPPY;
MochiState previousState   = STATE_HAPPY;
int        currentFrame    = 0;
int        frameCheckCount = 0;
unsigned long lastMoveTime = 0;
unsigned long stateStartTime = 0;
bool       firstBoot       = true;

// ─── LECTURA DE ACELERÓMETRO ─────────────────────────────────
struct AccelData {
  int16_t x, y, z;
  int32_t magnitude; // magnitud de movimiento (sin raíz cuadrada para eficiencia)
};

AccelData readAccel() {
  AccelData data;
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(MPU_ACCEL);
  Wire.endTransmission(false);
  Wire.requestFrom(MPU_ADDR, 6, true);

  data.x = (Wire.read() << 8) | Wire.read();
  data.y = (Wire.read() << 8) | Wire.read();
  data.z = (Wire.read() << 8) | Wire.read();

  // Magnitud aproximada (evitamos sqrt para rapidez)
  data.magnitude = abs(data.x) + abs(data.y) + abs(data.z);
  return data;
}

// ─── LÓGICA DE ESTADOS ───────────────────────────────────────
void updateState(AccelData accel) {
  unsigned long now = millis();

  // Movimiento muy brusco → STARTLED (prioridad máxima)
  if (accel.magnitude > STARTLED_THRESHOLD) {
    if (currentState != STATE_STARTLED) {
      previousState = currentState;
      currentState = STATE_STARTLED;
      currentFrame = 0;
      stateStartTime = now;
    }
    lastMoveTime = now;
    return;
  }

  // Sacudiendo → SHAKE
  if (accel.magnitude > SHAKE_THRESHOLD) {
    if (currentState != STATE_SHAKE && currentState != STATE_STARTLED) {
      currentState = STATE_SHAKE;
      currentFrame = 0;
      stateStartTime = now;
    }
    lastMoveTime = now;
    return;
  }

  // Volviendo de STARTLED → LOOKING (mira alrededor confundido)
  if (currentState == STATE_STARTLED) {
    // Espera a que termine la animación startled
    AnimConfig& cfg = animations[STATE_STARTLED];
    if (currentFrame >= cfg.frameCount) {
      currentState = STATE_LOOKING;
      currentFrame = 0;
      stateStartTime = now;
    }
    return;
  }

  // Volviendo de SHAKE → IDLE
  if (currentState == STATE_SHAKE) {
    if (accel.magnitude <= SHAKE_THRESHOLD) {
      currentState = STATE_IDLE;
      currentFrame = 0;
      stateStartTime = now;
    }
    return;
  }

  // Volviendo de LOOKING → IDLE
  if (currentState == STATE_LOOKING) {
    AnimConfig& cfg = animations[STATE_LOOKING];
    if (currentFrame >= cfg.frameCount) {
      currentState = STATE_IDLE;
      currentFrame = 0;
      stateStartTime = now;
    }
    return;
  }

  // HAPPY termina → IDLE
  if (currentState == STATE_HAPPY) {
    AnimConfig& cfg = animations[STATE_HAPPY];
    if (currentFrame >= cfg.frameCount) {
      currentState = STATE_IDLE;
      currentFrame = 0;
    }
    return;
  }

  // Quieto por mucho tiempo → SLEEP
  if (currentState == STATE_IDLE) {
    if (now - lastMoveTime > IDLE_TO_SLEEP_MS) {
      currentState = STATE_SLEEP;
      currentFrame = 0;
      stateStartTime = now;
    }
    return;
  }

  // Movimiento detectado estando dormido → HAPPY (despertó!)
  if (currentState == STATE_SLEEP) {
    if (accel.magnitude > SHAKE_THRESHOLD / 3) {
      currentState = STATE_HAPPY;
      currentFrame = 0;
      stateStartTime = now;
      lastMoveTime = now;
    }
    return;
  }
}

// ─── DIBUJAR FRAME ACTUAL ────────────────────────────────────
void drawCurrentFrame() {
  AnimConfig& cfg = animations[currentState];

  // Avanzar frame
  currentFrame++;

  // Loop o detener según configuración
  if (currentFrame >= cfg.frameCount) {
    if (cfg.loop) {
      currentFrame = 0;
    } else {
      currentFrame = cfg.frameCount - 1; // quedarse en último frame
    }
  }

  // Dibujar bitmap
  u8g2.clearBuffer();
  u8g2.drawXBMP(0, 0, 128, 64,
    (const uint8_t*)pgm_read_ptr(&cfg.frames[currentFrame]));
  u8g2.sendBuffer();
}

// ─── SETUP ───────────────────────────────────────────────────
void setup() {
  Serial.begin(115200);

  // Inicializar pantalla
  u8g2.begin();
  u8g2.clearBuffer();
  u8g2.sendBuffer();

  // Inicializar MPU6050
  Wire.begin();
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(MPU_PWR);
  Wire.write(0); // despertar MPU
  Wire.endTransmission(true);
  delay(100);

  Serial.println("Dasai Mochi iniciado!");

  // Comenzar con animación feliz
  currentState = STATE_HAPPY;
  currentFrame = 0;
  lastMoveTime = millis();
}

// ─── LOOP PRINCIPAL ──────────────────────────────────────────
void loop() {
  // Revisar acelerómetro cada N frames (no en cada frame para no frenar la animación)
  frameCheckCount++;
  if (frameCheckCount >= CHECK_ACCEL_EVERY) {
    frameCheckCount = 0;
    AccelData accel = readAccel();
    updateState(accel);

    // Debug en serial (puedes comentar esto en producción)
    Serial.print("Estado: ");
    Serial.print(currentState);
    Serial.print(" | Mov: ");
    Serial.println(accel.magnitude);
  }

  drawCurrentFrame();
  delay(FRAME_DELAY_MS);
}
