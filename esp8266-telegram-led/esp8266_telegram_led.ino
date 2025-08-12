#include <ESP8266WiFi.h>
#include <WiFiClientSecure.h>
#include <UniversalTelegramBot.h>
#include <ArduinoJson.h>

// ================== НАСТРОЙКИ ==================
// Заполните данные Wi-Fi и Telegram Bot API Token
const char* WIFI_SSID = "YOUR_WIFI_SSID";         // <-- укажите вашу Wi‑Fi сеть
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD"; // <-- укажите пароль от Wi‑Fi

// Получите токен у @BotFather в Telegram и вставьте сюда
const char* TELEGRAM_BOT_TOKEN = "YOUR_TELEGRAM_BOT_TOKEN"; // например: 123456789:AA...xyz

// Используем встроенный светодиод платы (обычно активный низ, GPIO2 для NodeMCU)
#ifndef LED_BUILTIN
#define LED_BUILTIN 2
#endif
const bool LED_ACTIVE_LOW = true;  // у большинства плат ESP8266 встроенный LED активен по низкому уровню

// Как часто опрашивать Telegram, мс
const unsigned long BOT_POLL_INTERVAL_MS = 1000;

// На сколько зажигать LED после получения сообщения, мс
const unsigned long LED_ON_DURATION_MS = 2000;
// =================================================

WiFiClientSecure secureClient;
UniversalTelegramBot bot(TELEGRAM_BOT_TOKEN, secureClient);

unsigned long lastBotPollMs = 0;

void setLed(bool on) {
  if (LED_ACTIVE_LOW) {
    digitalWrite(LED_BUILTIN, on ? LOW : HIGH);
  } else {
    digitalWrite(LED_BUILTIN, on ? HIGH : LOW);
  }
}

void connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  unsigned long startAttempt = millis();
  const unsigned long timeoutMs = 30000; // 30 секунд

  while (WiFi.status() != WL_CONNECTED && millis() - startAttempt < timeoutMs) {
    delay(500);
  }
}

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  setLed(false);

  Serial.begin(115200);
  delay(200);
  Serial.println();
  Serial.println(F("Booting..."));

  connectWiFi();
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print(F("WiFi connected. IP: "));
    Serial.println(WiFi.localIP());
  } else {
    Serial.println(F("WiFi connection failed. Check SSID/PASSWORD."));
  }

  // Для упрощения отключаем проверку сертификата Telegram (api.telegram.org)
  // В проде лучше использовать fingerprint/сертификат
  secureClient.setInsecure();

  // Устанавливаем long polling
  bot.longPoll = 60; // секунд
}

void handleNewMessages(int numNewMessages) {
  for (int i = 0; i < numNewMessages; i++) {
    // Любое входящее сообщение зажигает светодиод
    Serial.printf("Msg from: %s | text: %s\n", bot.messages[i].from_name.c_str(), bot.messages[i].text.c_str());

    setLed(true);
    delay(LED_ON_DURATION_MS);
    setLed(false);

    // Не обязательно, но можно ответить пользователю
    String chat_id = bot.messages[i].chat_id;
    bot.sendMessage(chat_id, "LED включен на 2 секунды\n(ESP8266)", "");
  }
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    // Пытаться переподключиться при потере Wi‑Fi
    connectWiFi();
  }

  unsigned long now = millis();
  if (now - lastBotPollMs >= BOT_POLL_INTERVAL_MS) {
    int numNewMessages = bot.getUpdates(bot.last_message_received + 1);
    while (numNewMessages) {
      handleNewMessages(numNewMessages);
      numNewMessages = bot.getUpdates(bot.last_message_received + 1);
    }
    lastBotPollMs = now;
  }
}