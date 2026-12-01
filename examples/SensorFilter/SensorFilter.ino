// SensorFilter - clean up noisy analog readings.
//
// Every second we take 21 samples from an analog pin and compute:
//   - the median: sort the samples and take the middle one
//   - a trimmed mean: drop the 5 lowest and 5 highest samples, average the rest
//
// Both are robust against spikes, which a plain average is not.
//
// Wiring: a potentiometer (or any analog sensor) on the analog pin.
//   ESP8266: A0 (0-1 V on bare modules, 0-3.3 V on NodeMCU / Wemos D1 mini)
//   ESP32:   GPIO34 (any ADC1 pin works)
// Open the Serial Plotter at 115200 baud to compare the three lines.

#include <ArduinoLinq.hpp>

using namespace ArduinoLinq;

#if defined(ESP32)
const int SENSOR_PIN = 34;
#else
const int SENSOR_PIN = A0;
#endif

const int SAMPLE_COUNT = 21;
const int TRIM = 5;
int samples[SAMPLE_COUNT];

void setup() {
  Serial.begin(115200);
}

void loop() {
  for (int i = 0; i < SAMPLE_COUNT; i++) {
    samples[i] = analogRead(SENSOR_PIN);
    delay(5);
  }

  // Plain average (affected by spikes)
  float mean = from_array(samples)
             >> select([](int v) { return (float)v; })
             >> avg();

  // Median: sort and take the element in the middle
  int median = from_array(samples)
             >> orderby_ascending([](int v) { return v; })
             >> element_at_or_default(SAMPLE_COUNT / 2);

  // Trimmed mean: sort, skip the TRIM lowest, keep the middle ones
  // (dropping the TRIM highest) and average them
  float trimmed = from_array(samples)
                >> orderby_ascending([](int v) { return v; })
                >> skip(TRIM)
                >> take(SAMPLE_COUNT - 2 * TRIM)
                >> select([](int v) { return (float)v; })
                >> avg();

  // "label:value" pairs are understood by the Serial Plotter
  Serial.print("mean:");
  Serial.print(mean);
  Serial.print(" median:");
  Serial.print(median);
  Serial.print(" trimmed:");
  Serial.println(trimmed);

  delay(1000);
}
