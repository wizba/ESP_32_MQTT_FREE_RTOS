#include <Arduino.h>
#include <WiFiMulti.h>
#include <PubSubClient.h>
#include "config.h"

WiFiClient wifiClient;
WiFiMulti wifiMulti;
PubSubClient mqttClient(wifiClient);

// Connection status flags
bool wifiConnected = false;
bool mqttConnected = false;

// MQTT_TOPICS
const char *TOPIC_STATUS = "device/status";
const char *TOPIC_INFO = "device/info";

// Device info structure
struct DeviceInfo
{
  String mac;
  String ip;
  String ssid;
  int rssi;
  String clientId;
  String status;

  String toJson()
  {
    char buffer[256];
    snprintf(buffer, sizeof(buffer),
             "{\"mac\":\"%s\",\"ip\":\"%s\",\"ssid\":\"%s\",\"rssi\":%d,\"clientId\":\"%s\",\"status\":\"%s\"}",
             mac.c_str(), ip.c_str(), ssid.c_str(), rssi, clientId.c_str(), status.c_str());
    return String(buffer);
  }
};

// ============================================
// TASK 1: WiFi Connection Management (Core 0)
// ============================================
void wifiTask(void *pvParameters)
{
  Serial.println("[WiFi] Task started");

  while (1)
  {
    if (wifiMulti.run() != WL_CONNECTED)
    {
      wifiConnected = false;

      Serial.println("[WiFi] Disconnected. Connecting to best network...");

      // Try to connect to the strongest network
      int attempts = 0;

      while (wifiMulti.run() != WL_CONNECTED && attempts < 20)
      {
        Serial.print(".");
        vTaskDelay(pdMS_TO_TICKS(500));
        attempts++;
      }

      Serial.println();

      if (WiFi.status() == WL_CONNECTED)
      {
        wifiConnected = true;
        Serial.println("[WiFi] Connected!");
        Serial.print("[WiFi] SSID: ");
        Serial.println(WiFi.SSID());
        Serial.print("[WiFi] IP: ");
        Serial.println(WiFi.localIP());
        Serial.print("[WiFi] Signal: ");
        Serial.print(WiFi.RSSI());
        Serial.println(" dBm");
      }
      else
      {
        Serial.println("[WiFi] Connection failed. Retrying...");
        vTaskDelay(pdMS_TO_TICKS(3000));
      }
    }
    else
    {
      wifiConnected = true;
    }
    vTaskDelay(pdMS_TO_TICKS(5000)); // Check every 5 seconds
  }
}

void mqttTask(void *pvParameters)
{
  Serial.println("[MQTT] Task started");

  // Create unique client ID from MAC address
  uint8_t mac[6];
  WiFi.macAddress(mac);
  char uniqueClientId[30];
  snprintf(uniqueClientId, sizeof(uniqueClientId), "ESP32-%02X%02X%02X",
           mac[3], mac[4], mac[5]);

  Serial.print("[MQTT] Client ID: ");
  Serial.println(uniqueClientId);
  Serial.print("[MQTT] Broker: ");
  Serial.print(MQTT_BROKER);
  Serial.print(":");
  Serial.println(MQTT_PORT);

  mqttClient.setServer(MQTT_BROKER, MQTT_PORT);
  mqttClient.setKeepAlive(60);     // Send keep-alive every 60 seconds
  mqttClient.setSocketTimeout(30); // Socket timeout 30 seconds

  while (1)
  {
    // Guard: WiFi must be connected
    if (!wifiConnected)
    {
      mqttConnected = false;
      vTaskDelay(pdMS_TO_TICKS(100));
      continue;
    }

    // If already connected, just maintain connection
    if (mqttClient.connected())
    {
      mqttConnected = true;
      mqttClient.loop(); // Handle MQTT keep-alive
      vTaskDelay(pdMS_TO_TICKS(100));
      continue;
    }

    // Not connected - attempt to connect
    mqttConnected = false;
    Serial.println("[MQTT] Disconnected. Connecting...");

    // Connect with unique client ID
    bool connected = (strlen(MQTT_USERNAME) > 0)
                         ? mqttClient.connect(uniqueClientId, MQTT_USERNAME, MQTT_PASSWORD)
                         : mqttClient.connect(uniqueClientId);

    if (connected)
    {
      mqttConnected = true;
      Serial.println("[MQTT] Connected!");

      // Publish status
      mqttClient.publish(TOPIC_STATUS, "online", true);

      // Create and populate device info struct
      DeviceInfo deviceInfo;
      deviceInfo.mac = WiFi.macAddress();
      deviceInfo.ip = WiFi.localIP().toString();
      deviceInfo.ssid = WiFi.SSID();
      deviceInfo.rssi = WiFi.RSSI();
      deviceInfo.clientId = uniqueClientId;
      deviceInfo.status = "online";

      // Convert to JSON and publish
      String json = deviceInfo.toJson();
      mqttClient.publish(TOPIC_INFO, json.c_str(), true);

      Serial.println("[MQTT] Device info published:");
      Serial.println(json);
    }
    else
    {
      Serial.print("[MQTT] Connection failed. RC=");
      Serial.println(mqttClient.state());
      vTaskDelay(pdMS_TO_TICKS(5000)); // Wait before retry
      continue;
    }

    vTaskDelay(pdMS_TO_TICKS(100));
  }
}

void MyTask(void *pvParameters)
{
  while (1)
  {
    Serial.println("Task running!");
    vTaskDelay(pdMS_TO_TICKS(1000)); // 1 second delay
  }
}

void setup()
{
  // Initialize serial
  Serial.begin(115200);
  delay(1000);

  Serial.println("\n=================================");
  Serial.println("ESP32 FreeRTOS + WiFi + MQTT");
  Serial.println("Potentiometer & LDR Example");
  Serial.println("=================================\n");

  wifiMulti.addAP(WIFI_SSID, WIFI_PASSWORD);

  Serial.println("Creating tasks...\n");

  // WiFi task on Core 0 (networking core)
  xTaskCreatePinnedToCore(
      wifiTask,
      "WiFi",
      4096, // Stack size
      NULL,
      2,    // Priority (higher = more important)
      NULL, // task handle - used to control the task
      0     // Core 0
  );

  // Mqtt task on core
  xTaskCreatePinnedToCore(
      mqttTask,
      "MQTT",
      4096,
      NULL,
      2,
      NULL,
      0);
}

void loop()
{
}
