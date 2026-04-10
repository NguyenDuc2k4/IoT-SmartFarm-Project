#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include "DHT.h"

const char* ssid = "Wokwi-GUEST";
const char* password = "";

const char* mqtt_server = "78a39126979447edaecd0f17ab91a409.s1.eu.hivemq.cloud"; 
const int   mqtt_port = 8883; 
const char* mqtt_user = "lenguyenduc"; 
const char* mqtt_pass = "Ngduc2k4"; 

#define DHTPIN 15
#define DHTTYPE DHT22
#define POTPIN 34
#define PUMPPIN 2

DHT dht(DHTPIN, DHTTYPE);
WiFiClientSecure espClient;
PubSubClient client(espClient);

unsigned long lastMsg = 0;

void setup_wifi() {
  delay(10);
  Serial.println();
  Serial.print("Connecting to ");
  Serial.println(ssid);

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password, 6);

  int counter = 0;
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
    counter++;
    if(counter > 20) { 
      Serial.println("\nRetrying WiFi...");
      WiFi.begin(ssid, password, 6);
      counter = 0;
    }
  }
  Serial.println("\nWiFi connected");
  
  espClient.setInsecure(); 
}

void callback(char* topic, byte* payload, unsigned int length) {
  Serial.print("Message arrived [");
  Serial.print(topic);
  Serial.print("]: ");
  
  String messageTemp;
  for (int i = 0; i < length; i++) {
    Serial.print((char)payload[i]);
    messageTemp += (char)payload[i];
  }
  Serial.println();

  if (String(topic) == "farm/pump/control") {
    if (messageTemp == "ON") {
      digitalWrite(PUMPPIN, HIGH);
      Serial.println("-> BẬT Máy Bơm");
    } else if (messageTemp == "OFF") {
      digitalWrite(PUMPPIN, LOW);
      Serial.println("-> TẮT Máy Bơm");
    }
  }
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection...");
    String clientId = "ESP32Client-" + String(random(0xffff), HEX);
    
    if (client.connect(clientId.c_str(), mqtt_user, mqtt_pass)) {
      Serial.println("connected");
      client.subscribe("farm/pump/control");
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" try again in 5 seconds");
      delay(5000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(PUMPPIN, OUTPUT);
  digitalWrite(PUMPPIN, LOW);
  
  dht.begin();
  setup_wifi();
  
  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(callback);
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  unsigned long now = millis();
  if (now - lastMsg > 2000) { 
    lastMsg = now;

    float h_base = dht.readHumidity();
    float t_base = dht.readTemperature();
    
    int potValue = analogRead(POTPIN);
    int soil_base = map(potValue, 0, 4095, 0, 100);

    if (isnan(h_base) || isnan(t_base)) {
      Serial.println("Failed to read from DHT sensor!");
      return;
    }

    float t = t_base + random(-10, 11) / 10.0; 
    float h = h_base + random(-20, 21) / 10.0; 
    int soilMoisture = soil_base + random(-3, 4);

    if (soilMoisture < 0) soilMoisture = 0;
    if (soilMoisture > 100) soilMoisture = 100;
    if (h < 0.0) h = 0.0;
    if (h > 100.0) h = 100.0;

    char msg[128];
    snprintf(msg, sizeof(msg), "{\"temp\":%.1f, \"hum\":%.1f, \"soil\":%d}", t, h, soilMoisture);
    
    Serial.print("Publish message: ");
    Serial.println(msg);
    client.publish("farm/sensors", msg);
  }
}