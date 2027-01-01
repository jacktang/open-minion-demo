#include "alarm.h"
#include "temperature.h"

// TMP36 temperature sensor on GPIO34, alarm LED on GPIO2.
const int SENSOR_PIN = 34;
const int LED_PIN = 2;

Alarm temperatureAlarm;

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  Serial.println("ready");
}

void loop() {
  int deciC = temperatureAlarm.update(deciCFromMilliVolts((int)analogReadMilliVolts(SENSOR_PIN)));
  digitalWrite(LED_PIN, temperatureAlarm.on() ? HIGH : LOW);
  Serial.printf("temp_dC=%d alarm=%d\n", deciC, temperatureAlarm.on() ? 1 : 0);
  delay(500);
}
