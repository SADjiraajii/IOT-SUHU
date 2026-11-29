/*
  Tugas Materi 10 - Kontrol Jarak Jauh (Web/Mobile)
  ESP32 + DHT22 + Relay (GPIO 26) + LED PWM (GPIO 2) via MQTT

  Library yang dibutuhkan (Library Manager):
  - PubSubClient (Nick O'Leary)
  - DHT sensor library (Adafruit) + Adafruit Unified Sensor

  GANTI NIM di bawah dengan NIM kamu!
*/

#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>

// ====== KONFIGURASI ======
const char* WIFI_SSID = "Wokwi-GUEST";   // ganti jika pakai ESP32 asli
const char* WIFI_PASS = "";              // password WiFi
const char* MQTT_SERVER = "192.168.1.100";  // <-- GANTI dengan IP laptop kamu (ipconfig)
const int   MQTT_PORT = 1883;

const char* NIM = "NIM";                 // <-- GANTI DENGAN NIM KAMU

#define DHT_PIN    4
#define DHT_TYPE   DHT22
#define RELAY_PIN  26
#define LED_PIN    2

#define PWM_FREQ   5000
#define PWM_RES    8      // 8 bit -> 0-255

// ====== VARIABEL ======
WiFiClient espClient;
PubSubClient client(espClient);
DHT dht(DHT_PIN, DHT_TYPE);

String topicSuhu, topicRelay, topicPwm;
unsigned long lastPublish = 0;
const unsigned long PUBLISH_INTERVAL = 3000;  // 3 detik

// Kompatibel dengan ESP32 Arduino core 2.x dan 3.x
void pwmSetup() {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(LED_PIN, PWM_FREQ, PWM_RES);
#else
  ledcSetup(0, PWM_FREQ, PWM_RES);
  ledcAttachPin(LED_PIN, 0);
#endif
}

void pwmWrite(int value) {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(LED_PIN, value);
#else
  ledcWrite(0, value);
#endif
}

void setupWifi() {
  Serial.print("Menghubungkan ke WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi terhubung, IP: " + WiFi.localIP().toString());
}

void callback(char* topic, byte* payload, unsigned int length) {
  String msg;
  for (unsigned int i = 0; i < length; i++) msg += (char)payload[i];
  msg.trim();
  String t = String(topic);

  Serial.println("[" + t + "] " + msg);

  if (t == topicRelay) {
    if (msg.equalsIgnoreCase("ON")) {
      digitalWrite(RELAY_PIN, HIGH);
      Serial.println("Relay ON");
    } else if (msg.equalsIgnoreCase("OFF")) {
      digitalWrite(RELAY_PIN, LOW);
      Serial.println("Relay OFF");
    }
  } else if (t == topicPwm) {
    int val = constrain(msg.toInt(), 0, 255);
    pwmWrite(val);
    Serial.println("PWM = " + String(val));
  }
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Menghubungkan ke MQTT...");
    String clientId = "esp32-" + String(NIM) + "-" + String(random(0xffff), HEX);
    if (client.connect(clientId.c_str())) {
      Serial.println("terhubung");
      client.subscribe(topicRelay.c_str());
      client.subscribe(topicPwm.c_str());
    } else {
      Serial.print("gagal, rc=");
      Serial.print(client.state());
      Serial.println(" coba lagi 3 detik");
      delay(3000);
    }
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW);
  pwmSetup();
  pwmWrite(0);
  dht.begin();

  topicSuhu  = "iot/" + String(NIM) + "/sensor/suhu";
  topicRelay = "iot/" + String(NIM) + "/aktuator/relay";
  topicPwm   = "iot/" + String(NIM) + "/aktuator/pwm";

  setupWifi();
  client.setServer(MQTT_SERVER, MQTT_PORT);
  client.setCallback(callback);
}

void loop() {
  if (!client.connected()) reconnect();
  client.loop();

  unsigned long now = millis();
  if (now - lastPublish >= PUBLISH_INTERVAL) {
    lastPublish = now;

    float suhu = dht.readTemperature();
    if (isnan(suhu)) {
      Serial.println("Gagal membaca DHT22!");
      return;
    }
    char buf[10];
    dtostrf(suhu, 4, 1, buf);
    client.publish(topicSuhu.c_str(), buf);
    Serial.println("Suhu terkirim: " + String(buf) + " C");
  }
}
