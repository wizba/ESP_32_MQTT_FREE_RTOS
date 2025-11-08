#include <Arduino.h>

void MyTask(void *pvParameters) {
  while(1) {
    Serial.println("Task running!");
    vTaskDelay(pdMS_TO_TICKS(1000)); // 1 second delay
  }
}
void setup() {
  Serial.begin(115200);
  
  xTaskCreatePinnedToCore(
    MyTask,      // Task function
    "MyTask",    // Task name
    2048,        // Stack size
    NULL,        // Parameters
    1,           // Priority
    NULL,        // Task handle
    0            // Core (0 or 1)
  );
}

void loop() {
}
