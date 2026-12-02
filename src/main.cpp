/*
 * Session 4 â€” run YOUR trained model on the board.
 * --------------------------------------------------------------------------
 * PREREQUISITE (do this first, or it will NOT compile â€” that's expected):
 *   1. In Edge Impulse: Deployment -> "Arduino library" -> EON + int8 -> Build.
 *   2. Unzip the downloaded .zip into the lib/ folder of this project.
 *   3. Change the #include below to match the header the zip created
 *      (look in lib/<your-project>/  -> it ends in _inferencing.h).
 *
 * This is the honest shape of on-device ML:
 *   read the sensor -> fill a window -> run the model -> act on the result.
 * No web server, no network â€” just the sensor and the model.
 */
#include <Arduino.h>
#include <Adafruit_MPU6050.h>
#include <Wire.h>

// ðŸ‘‡ CHANGE THIS to your Edge Impulse project's header:
#include <rafsan-project-1_inferencing.h>

Adafruit_MPU6050 mpu;

float buffer[EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE];   // the window â€” allocated once
int   i = 0;                                        // fill position

void act_on(ei_impulse_result_t &result) {
  // Pick the highest-confidence class.
  int   best = 0;
  float best_val = 0.0f;
  for (int k = 0; k < EI_CLASSIFIER_LABEL_COUNT; k++) {
    if (result.classification[k].value > best_val) {
      best_val = result.classification[k].value;
      best = k;
    }
  }
  // Your threshold is a DECISION, not a default. Pick it for the error that
  // hurts your project more (a missed event vs a false trigger).
  if (best_val > 0.60f) {
    Serial.printf(">> %s (%.0f%%)\n", result.classification[best].label, best_val * 100);
    // TODO: your action here â€” light the RGB LED, move a servo, send a message.
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Wire.begin(8, 9);
  if (!mpu.begin()) { Serial.println("MPU not found"); while (true) delay(1000); }
  mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
}

void loop() {
  sensors_event_t a, g, t;
  mpu.getEvent(&a, &g, &t);
  buffer[i++] = a.acceleration.x;
  buffer[i++] = a.acceleration.y;
  buffer[i++] = a.acceleration.z;

  if (i >= EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE) {
    signal_t signal;
    numpy::signal_from_buffer(buffer, EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE, &signal);

        ei_impulse_result_t result;

    unsigned long startMs = millis();
    EI_IMPULSE_ERROR error = run_classifier(&signal, &result, false);
    unsigned long inferenceMs = millis() - startMs;

    if (error == EI_IMPULSE_OK) {
      Serial.printf("Inference time: %lu ms | DSP: %lu ms | NN: %lu ms\n",
                    inferenceMs,
                    (unsigned long)result.timing.dsp,
                    (unsigned long)result.timing.classification);
      act_on(result);
    } else {
      Serial.printf("Classification failed: %d\n", (int)error);
    }

    i = 0;
  }

  delay(20);   // 50 Hz â€” the rate you trained at! (drop this and the model sees garbage)
}
