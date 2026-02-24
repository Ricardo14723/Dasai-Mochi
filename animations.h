// ============================================================
//  animations.h - Índice central de todas las animaciones
//  
//  CÓMO AGREGAR UNA ANIMACIÓN NUEVA:
//  1. Crea tu archivo anim_nueva.h con los frames
//  2. Haz #include "anim_nueva.h" abajo
//  3. Agrega una entrada en el array ANIM_LIST
//  4. Asigna el estado correspondiente en el .ino
// ============================================================

#pragma once
#include <avr/pgmspace.h>

// Incluir todos los archivos de animaciones
#include "anim_idle.h"
#include "anim_shake.h"
#include "anim_sleep.h"
#include "anim_happy.h"
#include "anim_startled.h"
#include "anim_looking.h"

// ─── ESTRUCTURA DE CONFIGURACIÓN ─────────────────────────────
// Cada animación tiene: sus frames, cuántos son, y si hace loop
struct AnimConfig {
  const unsigned char** frames;  // puntero al array de frames
  uint8_t frameCount;            // cantidad de frames
  bool    loop;                  // true = repite, false = se queda en último frame
  uint8_t frameDelay;            // delay adicional en ms (0 = usa el global)
};

// ─── TABLA DE ANIMACIONES ────────────────────────────────────
// IMPORTANTE: el orden debe coincidir con el enum MochiState en .ino
// STATE_HAPPY=0, STATE_IDLE=1, STATE_SHAKE=2, STATE_STARTLED=3,
// STATE_LOOKING=4, STATE_SLEEP=5

AnimConfig animations[] = {
  // { array_de_frames,        cantidad, loop,  delay_extra }
  { anim_happy_frames,     ANIM_HAPPY_COUNT,    false,  0 },  // STATE_HAPPY
  { anim_idle_frames,      ANIM_IDLE_COUNT,     true,   0 },  // STATE_IDLE
  { anim_shake_frames,     ANIM_SHAKE_COUNT,    true,   0 },  // STATE_SHAKE
  { anim_startled_frames,  ANIM_STARTLED_COUNT, false,  0 },  // STATE_STARTLED
  { anim_looking_frames,   ANIM_LOOKING_COUNT,  false,  0 },  // STATE_LOOKING
  { anim_sleep_frames,     ANIM_SLEEP_COUNT,    true,   0 },  // STATE_SLEEP
};

// Verificar que coincida con el enum (protección en tiempo de compilación)
static_assert(sizeof(animations)/sizeof(animations[0]) == 6,
  "ERROR: La cantidad de animaciones no coincide con el enum MochiState!");
