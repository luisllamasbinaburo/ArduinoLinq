// HelloLinq - the smallest ArduinoLinq sketch.
//
// Shows the basic idea: start from an array with from_array(), chain
// operators with >>, and end with something that produces a result
// (max(), min(), to_vector()...).
//
// Board: ESP8266 or ESP32. Open the Serial Monitor at 115200 baud.

#include <ArduinoLinq.hpp>

// All functions live in the ArduinoLinq namespace.
using namespace ArduinoLinq;

int values[] = {107, 1, 80, 3, 8, 20, 30, 5, 77, 102};

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println();

  // One operator: the largest and the smallest value
  int maxValue = from_array(values) >> max();
  int minValue = from_array(values) >> min();

  Serial.print("Max: ");
  Serial.println(maxValue);
  Serial.print("Min: ");
  Serial.println(minValue);

  // Several operators: keep values greater than 10, sort them
  // and copy the result into a std::vector
  auto bigValues = from_array(values)
                 >> where([](int v) { return v > 10; })
                 >> orderby_ascending([](int v) { return v; })
                 >> to_vector();

  Serial.print("Greater than 10, sorted: ");
  for (int v : bigValues) {
    Serial.print(v);
    Serial.print(' ');
  }
  Serial.println();
}

void loop() {
}
