#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <esp_sleep.h>
#include "driver/rtc_io.h"

#define ESPNOW_CHANNEL 6
#define TRIGGER_ID 3

// XIAO ESP32-C6: D1 is GPIO1
static constexpr gpio_num_t WAKE_PIN = GPIO_NUM_1;

#define LED_PIN  LED_BUILTIN
#define LED_ON   HIGH
#define LED_OFF  LOW

uint8_t RX_MAC[6] = { 0xDC, 0xB4, 0xD9, 0x0B, 0xDB, 0xC8 };

struct __attribute__((packed)) Msg {
  uint32_t magic;
  uint8_t  id;
};

static void lockEspNowChannel(uint8_t ch) {
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  esp_wifi_set_promiscuous(true);
  esp_wifi_set_channel(ch, WIFI_SECOND_CHAN_NONE);
  esp_wifi_set_promiscuous(false);
}

static inline bool pressed_runtime() {
  // runtime read is fine
  return digitalRead((int)WAKE_PIN) == LOW;
}

static inline bool pressed_rtc() {
  // RTC read used for the "wait for release" right before sleeping
  return rtc_gpio_get_level(WAKE_PIN) == 0;
}

void setup() {
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LED_ON);

  // Runtime config (for reading while awake)
  pinMode((int)WAKE_PIN, INPUT_PULLUP);

  // *** IMPORTANT: configure pull-up that persists in deep sleep ***
  rtc_gpio_init(WAKE_PIN);
  rtc_gpio_set_direction(WAKE_PIN, RTC_GPIO_MODE_INPUT_ONLY);
  rtc_gpio_pullup_en(WAKE_PIN);
  rtc_gpio_pulldown_dis(WAKE_PIN);

  // --- ESP-NOW ---
  lockEspNowChannel(ESPNOW_CHANNEL);

  if (esp_now_init() != ESP_OK) {
    while (true) {
      digitalWrite(LED_PIN, LED_ON);
      delay(80);
      digitalWrite(LED_PIN, LED_OFF);
      delay(80);
    }
  }

  esp_now_peer_info_t peer{};
  memcpy(peer.peer_addr, RX_MAC, 6);
  peer.channel = ESPNOW_CHANNEL;
  peer.encrypt = false;
  peer.ifidx = WIFI_IF_STA;

  if (esp_now_add_peer(&peer) != ESP_OK) {
    while (true) {
      digitalWrite(LED_PIN, LED_ON);
      delay(300);
      digitalWrite(LED_PIN, LED_OFF);
      delay(300);
    }
  }

  // --- SEND ONCE ---
  Msg m{ 0xBEEFBEEF, (uint8_t)TRIGGER_ID };
  esp_now_send(RX_MAC, (uint8_t*)&m, sizeof(m));
  delay(80); // allow airtime

  digitalWrite(LED_PIN, LED_OFF);

  // --- WAIT FOR RELEASE (prevents wake-loop if button held) ---
  while (pressed_runtime() || pressed_rtc()) {
    delay(10);
  }
  delay(30);

  // --- EXT1 wake on LOW (C6 uses EXT1) ---
  uint64_t mask = (1ULL << (uint8_t)WAKE_PIN);
  esp_sleep_enable_ext1_wakeup(mask, ESP_EXT1_WAKEUP_ANY_LOW);

  // --- DEEP SLEEP ---
  esp_deep_sleep_start();
}

void loop() {}
