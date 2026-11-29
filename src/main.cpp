// My chosen axis is Z, with a threshold of +4.0 m/s².
// My observed Z readings were approximately +8.0 upward, -3.3 sideways and -12.4 downward, in m/s².
// I was surprised that the upward and downward readings were not symmetrical, but the LED still switched correctly.
#include <Arduino.h>
#include <Adafruit_MPU6050.h>
#include <Wire.h>

constexpr uint8_t LED_PIN = 40;
constexpr uint8_t POT_PIN = 4;
constexpr uint8_t SDA_PIN = 8;
constexpr uint8_t SCL_PIN = 9;
constexpr float Z_THRESHOLD = 4.0f;  // m/s^2; retained after physical tilt and knob tests
constexpr unsigned long REPORT_INTERVAL_MS = 250;

Adafruit_MPU6050 mpu;
unsigned long lastReportMs = 0;

void setup() {
  Serial.begin(115200);
  delay(300);
  pinMode(LED_PIN, OUTPUT);
  analogWrite(LED_PIN, 0);
  Wire.begin(SDA_PIN, SCL_PIN);

  if (!mpu.begin()) {
    Serial.println("MPU-6050 not found; LED held off. Check wiring or run the I2C scanner.");
    while (true) delay(1000);
  }
  mpu.setAccelerometerRange(MPU6050_RANGE_8_G);

  Serial.println("Session 2: tilt switches, knob dims. Acceleration units: m/s^2.");
  Serial.println("Rule: Z > +4.0 enables brightness control; otherwise PWM duty is zero.");
  lastReportMs = millis();
}

void loop() {
  sensors_event_t a, g, t;
  mpu.getEvent(&a, &g, &t);

  int raw = analogRead(POT_PIN);  // 0 .. 4095
  bool enabled = a.acceleration.z > Z_THRESHOLD;
  int duty = enabled ? raw / 16 : 0;
  if (duty > 255) duty = 255;
  analogWrite(LED_PIN, duty);

  unsigned long now = millis();
  if (now - lastReportMs >= REPORT_INTERVAL_MS) {
    lastReportMs += REPORT_INTERVAL_MS;
    Serial.printf("X=%+.2f Y=%+.2f Z=%+.2f m/s^2 raw=%4d duty=%3d LED=%s\n",
                  a.acceleration.x, a.acceleration.y, a.acceleration.z,
                  raw, duty, enabled ? "ENABLED" : "DISABLED");
  }

  delay(20);
}
