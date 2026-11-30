#include <Arduino.h>

#define SERIAL_BAUD       115200
#define LOG_TOGGLES       1        // лог перемикань у Serial
#define LOG_UNTIL_MS      2000     // логувати лише перші 2 с
#define REPORT_PERIOD_MS  10000

#define LED1_PIN          9
#define LED2_PIN          10
#define LED3_PIN          11
#define LED1_PERIOD_MS    200
#define LED2_PERIOD_MS    500
#define LED3_PERIOD_MS    1000

typedef struct {
  const char *name;
  uint8_t  pin;
  uint32_t period_ms;
  uint32_t last_ms;
  uint32_t toggles;
  bool     on;
} blink_t;

static blink_t leds[] = {
  { "LED1", LED1_PIN, LED1_PERIOD_MS, 0, 0, false },
  { "LED2", LED2_PIN, LED2_PERIOD_MS, 0, 0, false },
  { "LED3", LED3_PIN, LED3_PERIOD_MS, 0, 0, false },
};
#define LED_COUNT (sizeof(leds) / sizeof(leds[0]))

static uint32_t last_report_ms = 0;
static uint32_t loop_count     = 0;

static void blink_init(blink_t *b, uint32_t now)
{
  pinMode(b->pin, OUTPUT);
  digitalWrite(b->pin, LOW);
  b->on = false;
  b->last_ms = now;
}

/* Неблокуючий крок: нічого не чекає, лише перевіряє, чи настав час */
static void blink_update(blink_t *b, uint32_t now)
{
  if (now - b->last_ms < b->period_ms) {   // беззнакова різниця — переживає переповнення millis()
    return;
  }
  b->last_ms += b->period_ms;              // без накопичення дрейфу
  b->on = !b->on;
  digitalWrite(b->pin, b->on ? HIGH : LOW);
  b->toggles++;

  if (LOG_TOGGLES && now <= LOG_UNTIL_MS) {
    Serial.printf("%5lu мс  %s -> %s\n", (unsigned long)now, b->name, b->on ? "ON" : "OFF");
  }
}

void setup()
{
  Serial.begin(SERIAL_BAUD);
  uint32_t now = millis();
  for (size_t i = 0; i < LED_COUNT; i++) {
    blink_init(&leds[i], now);
  }
  last_report_ms = now;
  Serial.println("Superloop: 3 незалежні LED-задачі");
}

void loop()
{
  uint32_t now = millis();
  for (size_t i = 0; i < LED_COUNT; i++) {
    blink_update(&leds[i], now);
  }
  loop_count++;

  if (now - last_report_ms >= REPORT_PERIOD_MS) {
    last_report_ms += REPORT_PERIOD_MS;
    Serial.printf("--- %lu мс: ітерацій loop %lu (%.1f за мс)\n",
                  (unsigned long)now, (unsigned long)loop_count,
                  loop_count / (float)REPORT_PERIOD_MS);
    for (size_t i = 0; i < LED_COUNT; i++) {
      Serial.printf("    %s: %lu перемикань\n", leds[i].name, (unsigned long)leds[i].toggles);
    }
    loop_count = 0;
  }
}