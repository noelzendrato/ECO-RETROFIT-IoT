
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <time.h>

// ===============================
// PIN ESP32
// ===============================
#define BUTTON_PIN 18
#define LED_PIN 5
#define POWER_PIN 34

// LED INDIKATOR KONDISI MESIN
#define LED_GREEN 16
#define LED_YELLOW 17
#define LED_RED 19

// ===============================
// WIFI WOKWI
// ===============================
const char* ssid = "Wokwi-GUEST";
const char* wifiPassword = "";

// ===============================
// EMQX SERVERLESS
// ===============================
const char* mqttServer =
  "c2e92191.aka.us-east-1.emqxsl.com";

const int mqttPort = 8883;

const char* mqttUsername = "ecoreto_device";
const char* mqttPassword = "Eco-Retro33!";

const char* mqttClientId = "EcoRetrofitESP32_01";

const char* mqttTopic =
  "ecoreetrofit/demo/esp32monitor01";

const char* rootCACertificate = R"EOF(-----BEGIN CERTIFICATE-----
MIIDjjCCAnagAwIBAgIQAzrx5qcRqaC7KGSxHQn65TANBgkqhkiG9w0BAQsFADBh
MQswCQYDVQQGEwJVUzEVMBMGA1UEChMMRGlnaUNlcnQgSW5jMRkwFwYDVQQLExB3
d3cuZGlnaWNlcnQuY29tMSAwHgYDVQQDExdEaWdpQ2VydCBHbG9iYWwgUm9vdCBH
MjAeFw0xMzA4MDExMjAwMDBaFw0zODAxMTUxMjAwMDBaMGExCzAJBgNVBAYTAlVT
MRUwEwYDVQQKEwxEaWdpQ2VydCBJbmMxGTAXBgNVBAsTEHd3dy5kaWdpY2VydC5j
b20xIDAeBgNVBAMTF0RpZ2lDZXJ0IEdsb2JhbCBSb290IEcyMIIBIjANBgkqhkiG
9w0BAQEFAAOCAQ8AMIIBCgKCAQEAuzfNNNx7a8myaJCtSnX/RrohCgiN9RlUyfuI
2/Ou8jqJkTx65qsGGmvPrC3oXgkkRLpimn7Wo6h+4FR1IAWsULecYxpsMNzaHxmx
1x7e/dfgy5SDN67sH0NO3Xss0r0upS/kqbitOtSZpLYl6ZtrAGCSYP9PIUkY92eQ
q2EGnI/yuum06ZIya7XzV+hdG82MHauVBJVJ8zUtluNJbd134/tJS7SsVQepj5Wz
tCO7TG1F8PapspUwtP1MVYwnSlcUfIKdzXOS0xZKBgyMUNGPHgm+F6HmIcr9g+UQ
vIOlCsRnKPZzFBQ9RnbDhxSJITRNrw9FDKZJobq7nMWxM4MphQIDAQABo0IwQDAP
BgNVHRMBAf8EBTADAQH/MA4GA1UdDwEB/wQEAwIBhjAdBgNVHQ4EFgQUTiJUIBiV
5uNu5g/6+rkS7QYXjzkwDQYJKoZIhvcNAQELBQADggEBAGBnKJRvDkhj6zHd6mcY
1Yl9PMWLSn/pvtsrF9+wX3N3KjITOYFnQoQj8kVnNeyIv/iPsGEMNKSuIEyExtv4
NeF22d+mQrvHRAiGfzZ0JFrabA0UWTW98kndth/Jsw1HKj2ZL7tcu7XUIOGZX1NG
Fdtom/DzMNU+MeKNhJ7jitralj41E6Vf8PlwUHBHQRFXGU7Aj64GxJUTFy8bJZ91
8rGOmaFvE7FBcf6IKshPECBV1/MUReXgRPTqh5Uykw7+U0b6LJ3/iyK5S9kJRaTe
pLiaWN0bfVKfjllDiIGknibVb63dDcY3fe0Dkhvld1927jyNxF1WW6LZZm6zNTfl
MrY=
-----END CERTIFICATE-----)EOF";

// ===============================
// MQTT CLIENT
// ===============================
WiFiClientSecure espClient;
PubSubClient client(espClient);

// ===============================
// DATA MONITORING
// ===============================
const float VOLTAGE = 220.0;
const float MAX_CURRENT = 2.0;

bool lampState = false;

float current = 0;
float power = 0;
float energyKWh = 0;

unsigned long productionUnits = 0;

// ===============================
// BUTTON
// ===============================
bool lastButtonState = HIGH;
bool currentButtonState = HIGH;

unsigned long lastDebounceTime = 0;

const unsigned long debounceDelay = 50;

// ===============================
// TIMER
// ===============================
unsigned long lastUpdate = 0;
unsigned long lastEnergyTime = 0;
unsigned long lastProductionTime = 0;
unsigned long lastPublish = 0;
unsigned long lastMqttAttempt = 0;

const unsigned long productionInterval = 2000;
const unsigned long publishInterval = 3000;

// ===============================
// WIFI CONNECTION
// ===============================
void connectWiFi() {
  Serial.println("Menghubungkan WiFi...");

  WiFi.begin(ssid, wifiPassword);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi Terhubung!");
  Serial.println(WiFi.localIP());
}

// ===============================
// TIME SYNCHRONIZATION
// ===============================
bool syncTime() {
  Serial.println("Sinkronisasi waktu untuk TLS...");

  configTime(0, 0,
    "pool.ntp.org",
    "time.google.com");

  time_t now = time(nullptr);

  unsigned long start = millis();

  while (now < 1700000000 &&
         millis() - start < 20000) {
    delay(500);
    now = time(nullptr);
  }

  if (now < 1700000000) {
    Serial.println("Sinkronisasi waktu gagal!");
    return false;
  }

  Serial.println("Waktu berhasil disinkronkan!");
  return true;
}

// ===============================
// MQTT CONNECTION
// ===============================
void reconnectMQTT() {
  if (WiFi.status() != WL_CONNECTED) return;

  Serial.println("Menghubungkan EMQX...");

  if (client.connect(
      mqttClientId,
      mqttUsername,
      mqttPassword)) {

    Serial.println("EMQX MQTT TERHUBUNG!");

  } else {

    Serial.print("MQTT gagal. State: ");
    Serial.println(client.state());
  }
}

// ===============================
// SETUP
// ===============================
void setup() {
  Serial.begin(115200);

  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(LED_PIN, OUTPUT);

  pinMode(LED_GREEN, OUTPUT);
  pinMode(LED_YELLOW, OUTPUT);
  pinMode(LED_RED, OUTPUT);

  digitalWrite(LED_PIN, LOW);

  digitalWrite(LED_GREEN, LOW);
  digitalWrite(LED_YELLOW, LOW);
  digitalWrite(LED_RED, LOW);
  lastEnergyTime = millis();
  lastProductionTime = millis();

  Serial.println("ECO-RETROFIT IoT");
  Serial.println("Production-Aware Energy Monitoring");

  connectWiFi();

  if (!syncTime()) {
    Serial.println("TLS belum dapat digunakan.");
    return;
  }

  espClient.setCACert(rootCACertificate);

  client.setServer(mqttServer, mqttPort);
  client.setBufferSize(512);

  reconnectMQTT();
}

// ===============================
// MAIN PROGRAM
// ===============================
void loop() {

  unsigned long now = millis();

  // BUTTON CONTROL
  bool reading = digitalRead(BUTTON_PIN);

  if (reading != lastButtonState) {
    lastDebounceTime = now;
  }

  if (now - lastDebounceTime > debounceDelay) {

    if (reading != currentButtonState) {

      currentButtonState = reading;

      if (currentButtonState == LOW) {

        lampState = !lampState;

        digitalWrite(
          LED_PIN,
          lampState ? HIGH : LOW
        );

        if (lampState) {
          lastProductionTime = now;
        }

        Serial.println(
          lampState ? "LAMP ON" : "LAMP OFF"
        );
      }
    }
  }

  lastButtonState = reading;

  // READ POTENTIOMETER
  int sensorValue = analogRead(POWER_PIN);

  current =
    (sensorValue / 4095.0) * MAX_CURRENT;

  if (!lampState) {
    current = 0;
  }

  // CALCULATE POWER
  power = VOLTAGE * current;
  // =================================
// LED INDIKATOR KONDISI MESIN
// =================================

if (!lampState) {

  // Mesin OFF: semua indikator kondisi mati
  digitalWrite(LED_GREEN, LOW);
  digitalWrite(LED_YELLOW, LOW);
  digitalWrite(LED_RED, LOW);

}
else if (power >= 350) {

  // CRITICAL: LED MERAH
  digitalWrite(LED_GREEN, LOW);
  digitalWrite(LED_YELLOW, LOW);
  digitalWrite(LED_RED, HIGH);

}
else if (power >= 200) {

  // WARNING: LED KUNING
  digitalWrite(LED_GREEN, LOW);
  digitalWrite(LED_YELLOW, HIGH);
  digitalWrite(LED_RED, LOW);

}
else {

  // NORMAL: LED HIJAU
  digitalWrite(LED_GREEN, HIGH);
  digitalWrite(LED_YELLOW, LOW);
  digitalWrite(LED_RED, LOW);

}

  // CALCULATE ENERGY
  float elapsedHours =
    (now - lastEnergyTime) / 3600000.0;

  energyKWh +=
    (power * elapsedHours) / 1000.0;

  lastEnergyTime = now;

  // PRODUCTION OUTPUT
  if (lampState &&
      now - lastProductionTime >= productionInterval) {

    productionUnits++;

    lastProductionTime = now;
  }

  // ENERGY INTENSITY
  float energyIntensity = 0;

  if (productionUnits > 0) {
    energyIntensity =
      energyKWh / productionUnits;
  }

  // MQTT CONNECTION
  if (!client.connected()) {

    if (now - lastMqttAttempt >= 5000) {
      lastMqttAttempt = now;
      reconnectMQTT();
    }

  } else {

    client.loop();
  }

  // PUBLISH JSON DATA
  if (client.connected() &&
      now - lastPublish >= publishInterval) {

    lastPublish = now;

    char payload[300];

    snprintf(payload, sizeof(payload),
      "{\"status\":\"%s\","
      "\"voltage\":%.2f,"
      "\"current\":%.3f,"
      "\"power\":%.2f,"
      "\"energy_consumption\":%.8f,"
      "\"production_output\":%lu,"
      "\"energy_intensity\":%.8f}",

      lampState ? "ON" : "OFF",
      VOLTAGE,
      current,
      power,
      energyKWh,
      productionUnits,
      energyIntensity
    );

    bool sent =
      client.publish(mqttTopic, payload);

    if (sent) {
      Serial.println("DATA TERKIRIM KE EMQX:");
      Serial.println(payload);
    } else {
      Serial.println("Pengiriman data gagal!");
    }
  }

  // SERIAL MONITOR
  if (now - lastUpdate >= 1000) {

    lastUpdate = now;

    Serial.println("----------------------");

    Serial.print("Status: ");
    Serial.println(lampState ? "ON" : "OFF");

    Serial.print("Arus: ");
    Serial.println(current);

    Serial.print("Daya: ");
    Serial.println(power);

    Serial.print("Energi: ");
    Serial.println(energyKWh, 8);

    Serial.print("Produksi: ");
    Serial.println(productionUnits);

    Serial.print("Intensitas Energi: ");
    Serial.println(energyIntensity, 8);
  }
}
