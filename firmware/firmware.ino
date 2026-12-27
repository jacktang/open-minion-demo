#include "alarm.h"

// TMP36 temperature sensor on GPIO34, alarm LED on GPIO2.
const int SENSOR_PIN = 34;
const int LED_PIN = 2;

bool alarmOn = false;

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  Serial.println("ready");
}

void loop() {
  // TMP36: 500 mV at 0 C, 10 mV per degree, so (mV - 500) is tenths of a degree.
  int deciC = (int)analogReadMilliVolts(SENSOR_PIN) - 500;
  alarmOn = nextAlarm(alarmOn, deciC);
  digitalWrite(LED_PIN, alarmOn ? HIGH : LOW);
  Serial.printf("temp_dC=%d alarm=%d\n", deciC, alarmOn ? 1 : 0);
  delay(500);
}
