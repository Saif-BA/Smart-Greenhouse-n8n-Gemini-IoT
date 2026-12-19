#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>

// --- Configuration Wi-Fi (Wokwi) ---
const char* WIFI_SSID = "Wokwi-GUEST";
const char* WIFI_PASS = "";

// --- Configuration MQTT ---
// Replace "smart_greenhouse" with a unique prefix if sharing a public broker
const char* MQTT_BROKER   = "broker.hivemq.com";
const int   MQTT_PORT     = 1883;
const char* TOPIC_CAPTEUR = "smart_greenhouse/capteurs";
const char* TOPIC_RELAIS  = "smart_greenhouse/relais";

// --- Broches ESP32 ---
#define DHT_PIN   4
#define DHT_TYPE  DHT22
const int RELAY_PIN = 26;
const int LED_PIN   = 2; // LED intégrée de l'ESP32 en miroir du relais

const unsigned long PUBLISH_INTERVAL_MS = 60000; // 1 min pour préserver les quotas API
unsigned long lastPublish = 0;
bool firstPublish = true;

WiFiClient espClient;
PubSubClient mqtt(espClient);
DHT dht(DHT_PIN, DHT_TYPE);

void setRelay(bool active) {
  digitalWrite(RELAY_PIN, active ? HIGH : LOW);
  digitalWrite(LED_PIN, active ? HIGH : LOW);
  Serial.println(active ? ">>> Relais: ON" : ">>> Relais: OFF");
}

void onMqttMessage(char* topic, byte* payload, unsigned int length) {
  String msg;
  for (unsigned int i = 0; i < length; i++) {
    msg += (char)payload[i];
  }
  msg.trim();
  msg.toUpperCase();

  Serial.print("Message recu [");
  Serial.print(topic);
  Serial.print("] : ");
  Serial.println(msg);

  if (String(topic) == TOPIC_RELAIS) {
    if (msg == "ON" || msg == "1" || msg == "TRUE") {
      setRelay(true);
    } else if (msg == "OFF" || msg == "0" || msg == "FALSE") {
      setRelay(false);
    }
  }
}

void connectWifi() {
  Serial.print("Connexion Wi-Fi");
  WiFi.begin(WIFI_SSID, WIFI_PASS, 6);
  while (WiFi.status() != WL_CONNECTED) {
    delay(300);
    Serial.print(".");
  }
  Serial.println(" OK!");
}

void ensureMqttConnected() {
  while (!mqtt.connected()) {
    String clientId = "esp32-serre-" + String((uint32_t)esp_random(), HEX);
    Serial.print("Connexion MQTT...");
    if (mqtt.connect(clientId.c_str())) {
      Serial.println(" OK!");
      mqtt.subscribe(TOPIC_RELAIS);
      Serial.print("Abonne a: ");
      Serial.println(TOPIC_RELAIS);
    } else {
      Serial.print(" echec rc=");
      Serial.print(mqtt.state());
      Serial.println(" -> nouvel essai dans 2s");
      delay(2000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);
  setRelay(false);

  dht.begin();
  delay(2000);

  connectWifi();
  mqtt.setServer(MQTT_BROKER, MQTT_PORT);
  mqtt.setKeepAlive(60);
  mqtt.setCallback(onMqttMessage);
}

void loop() {
  if (!mqtt.connected()) {
    ensureMqttConnected();
  }
  mqtt.loop(); // Permet de reagir instantanement aux commandes MQTT

  unsigned long now = millis();
  if (firstPublish || (now - lastPublish >= PUBLISH_INTERVAL_MS)) {
    firstPublish = false;
    lastPublish = now;

    float temperature = dht.readTemperature();
    float humidite    = dht.readHumidity();

    if (isnan(temperature) || isnan(humidite)) {
      Serial.println("Erreur lecture DHT22 (NaN)");
      return;
    }

    char json[128];
    snprintf(json, sizeof(json), "{\"temperature\":%.1f,\"humidite\":%.1f}",
             temperature, humidite);

    mqtt.publish(TOPIC_CAPTEUR, json);
    Serial.print("Publie [");
    Serial.print(TOPIC_CAPTEUR);
    Serial.print("] : ");
    Serial.println(json);
  }
}
