// Aggregates - reduce a sequence to a single value.
//
//   sum(), min(), max(), avg()   numeric summaries
//   count(), count(predicate)    how many items (that match)
//   any(), all(), contains()     yes/no questions
//   first(), first_or_default()  first item, or a default value if none
//   aggregate()                  your own reduction (seed + accumulator)
//
// Board: ESP8266 or ESP32. Open the Serial Monitor at 115200 baud.

#include <ArduinoLinq.hpp>

using namespace ArduinoLinq;

int readings[] = {12, 7, 25, 3, 18, 30, 9, 21};

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println();

  Serial.print("Sum:   ");
  Serial.println(from_array(readings) >> sum());

  // avg() returns the same type as the items. With ints that means an
  // integer division, so convert to float first to keep the decimals.
  float average = from_array(readings)
                >> select([](int v) { return (float)v; })
                >> avg();
  Serial.print("Avg:   ");
  Serial.println(average);

  Serial.print("Count: ");
  Serial.println(from_array(readings) >> count());

  Serial.print("Even:  ");
  Serial.println(from_array(readings) >> count([](int v) { return v % 2 == 0; }));

  bool anyAbove25  = from_array(readings) >> any([](int v) { return v > 25; });
  bool allPositive = from_array(readings) >> all([](int v) { return v > 0; });
  bool has18       = from_array(readings) >> contains(18);

  Serial.print("Any above 25? ");
  Serial.println(anyAbove25 ? "yes" : "no");
  Serial.print("All positive? ");
  Serial.println(allPositive ? "yes" : "no");
  Serial.print("Contains 18?  ");
  Serial.println(has18 ? "yes" : "no");

  // first() returns the first item. Only use it when you know there is one:
  // on an empty sequence it throws an exception (or resets the board when
  // exceptions are disabled, the ESP8266 default).
  Serial.print("First reading:  ");
  Serial.println(from_array(readings) >> first());

  // first_or_default() never fails: if nothing matches it returns int(),
  // which is 0.
  int firstAbove20 = from_array(readings) >> first_or_default([](int v) { return v > 20; });
  int firstAbove99 = from_array(readings) >> first_or_default([](int v) { return v > 99; });
  Serial.print("First above 20: ");
  Serial.println(firstAbove20);
  Serial.print("First above 99: ");
  Serial.println(firstAbove99);

  // aggregate(seed, accumulator): here, the largest difference
  // between two readings in a row
  int previous = readings[0];
  int maxJump = from_array(readings)
              >> aggregate(0, [&previous](int acc, int v) {
                   int jump = abs(v - previous);
                   previous = v;
                   return jump > acc ? jump : acc;
                 });
  Serial.print("Largest jump between readings: ");
  Serial.println(maxJump);
}

void loop() {
}
