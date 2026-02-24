# Dasai Mochi - Sistema de Animaciones

## Estructura de archivos

```
dasai_mochi/
├── dasai_mochi.ino     ← Lógica principal (NO necesitas modificar esto)
├── animations.h        ← Índice de animaciones (agregar nuevas aquí)
├── anim_idle.h         ← Reposo (loop)
├── anim_shake.h        ← Sacudiendo (loop mientras hay movimiento)
├── anim_sleep.h        ← Durmiendo (loop, después de 15s quieto)
├── anim_happy.h        ← Feliz al encender/despertar (una vez)
├── anim_startled.h     ← Sorprendido por movimiento brusco (una vez)
└── anim_looking.h      ← Mirando alrededor (una vez, luego vuelve a idle)
```

---

## Cómo crear tus animaciones

### Herramientas recomendadas
- **Photopea** (photopea.com) — editor gratuito online, exporta PNG frame por frame
- **Aseprite** — el mejor para pixel art animado (de pago)
- **image2cpp** (javl.github.io/image2cpp/) — convierte PNG → código Arduino

### Pasos
1. Crea tu animación en Photopea a **128×64 píxeles**, blanco sobre negro
2. Exporta cada frame como `frame_00.png`, `frame_01.png`, etc.
3. Ve a **image2cpp** y configura:
   - Canvas size: `128 x 64`
   - Background color: `Black`
   - Invert image colors: según tu diseño
   - Output format: `Arduino code`
   - Identifier: `anim_idle` (o el nombre que uses)
4. Copia el resultado y reemplaza los bitmaps en el `.h` correspondiente
5. Actualiza `#define ANIM_IDLE_COUNT` con la cantidad real de frames

---

## Cómo agregar una animación nueva

1. **Crea el archivo** `anim_nueva.h` (copia `anim_happy.h` como plantilla)
2. **En `animations.h`**:
   - Agrega `#include "anim_nueva.h"`
   - Agrega una entrada al array `animations[]`
3. **En `dasai_mochi.ino`**:
   - Agrega `STATE_NUEVA` al enum `MochiState`
   - Agrega la lógica de cuándo activarla en `updateState()`
   - Actualiza el `static_assert` count

---

## Diagrama de estados

```
    [ENCENDIDO]
         ↓
      HAPPY ──────────────────────────→ IDLE
     (1 vez)                          (loop)
                                        ↓ ↑
                              quieto 15s  │ cualquier movimiento
                                        ↓ │
                                      SLEEP
                                     (loop)

IDLE/SLEEP ──movimiento suave──→ SHAKE (loop mientras dura)
                                    ↓
                              sin movimiento
                                    ↓
                                  IDLE

IDLE/SHAKE ──movimiento brusco──→ STARTLED (1 vez)
                                      ↓
                                   LOOKING (1 vez, mira alrededor)
                                      ↓
                                    IDLE
```

---

## Hardware

| Componente | Modelo | Precio aprox. |
|-----------|--------|--------------|
| Microcontrolador | XIAO ESP32-S3 | $7 USD |
| Pantalla | SSD1306 OLED 128×64 I2C | $3-5 USD |
| Acelerómetro | MPU6050 | $1-2 USD |
| Batería | LiPo 3.7V 300mAh | $4 USD |
| Cargador | TP4056 con protección | $1 USD |

**Conexiones I2C (SDA/SCL compartidos):**
- SDA → GPIO 5 (XIAO)
- SCL → GPIO 6 (XIAO)
- VCC → 3.3V
- GND → GND

---

## Librerías requeridas (Arduino IDE)

- `U8g2` by olikraus
- `Wire` (incluida en ESP32)

---

## Ajuste de sensibilidad (dasai_mochi.ino)

```cpp
#define FRAME_DELAY_MS       80    // velocidad animación (menor = más rápido)
#define SHAKE_THRESHOLD      15000 // sensibilidad a movimiento normal
#define STARTLED_THRESHOLD   25000 // sensibilidad a movimiento brusco
#define IDLE_TO_SLEEP_MS     15000 // segundos quieto antes de dormir
#define CHECK_ACCEL_EVERY    5     // revisar acelerómetro cada N frames
```

Usa el **Monitor Serial** (115200 baud) para ver los valores en tiempo real
y calibrar los umbrales para tu muñeco específico.
