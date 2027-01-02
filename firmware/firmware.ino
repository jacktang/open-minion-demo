#include "alarm.h"
#include "temperature.h"

// TMP36 temperature sensor on GPIO34, alarm LED on GPIO2, warning LED on GPIO4.
const int SENSOR_PIN = 34;
const int LED_PIN = 2;
const int WARNING_LED_PIN = 4;

TemperatureMonitor temperatureMonitor;

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  pinMode(WARNING_LED_PIN, OUTPUT);
  digitalWrite(WARNING_LED_PIN, LOW);
  Serial.println("ready");
}

void loop() {
  int milliVolts = (int)analogReadMilliVolts(SENSOR_PIN);
  int deciC = temperatureMonitor.update(deciCFromMilliVolts(milliVolts));
  Level level = temperatureMonitor.level();
  bool alarm = level == Level::kAlarm;
  digitalWrite(LED_PIN, alarm ? HIGH : LOW);
  digitalWrite(WARNING_LED_PIN, level == Level::kWarning ? HIGH : LOW);
  Serial.printf("temp_dC=%d alarm=%d level=%s\n", deciC, alarm ? 1 : 0, levelName(level));
  delay(500);
}
