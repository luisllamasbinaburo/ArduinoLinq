// Generators - create sequences without an array, and combine them.
//
//   range(start, count)     start, start+1, ... (count numbers)
//   repeat(value, count)    the same value count times
//   take(), skip()          slice a sequence
//   take_while()            keep items while a condition holds
//   distinct()              remove duplicates
//   concat()                one sequence after another
//   zip_with()              pair the items of two sequences
//   reverse()               reverse the order
//
// Nothing is computed until the last operator (to_vector(), for_each(),
// sum()...) asks for the items. This is called lazy evaluation.
//
// Board: ESP8266 or ESP32. Open the Serial Monitor at 115200 baud.

#include <ArduinoLinq.hpp>

using namespace ArduinoLinq;

// Small helpers to print a vector of int or long
void printAll(const char* title, const std::vector<int>& items) {
  Serial.print(title);
  for (int item : items) {
    Serial.print(item);
    Serial.print(' ');
  }
  Serial.println();
}

void printAll(const char* title, const std::vector<long>& items) {
  Serial.print(title);
  for (long item : items) {
    Serial.print(item);
    Serial.print(' ');
  }
  Serial.println();
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println();

  // Squares of 1..10
  printAll("Squares:        ", range(1, 10)
                               >> select([](int i) { return i * i; })
                               >> to_vector());

  // Sum of 1..100
  Serial.print("Sum 1..100:     ");
  Serial.println(range(1, 100) >> sum());

  // Five 7s
  printAll("Repeat:         ", repeat(7, 5) >> to_vector());

  // Items 4, 5 and 6 of 0..9
  printAll("Skip 4, take 3: ", range(0, 10) >> skip(4) >> take(3) >> to_vector());

  // Powers of 2 while they are below 1000
  printAll("Powers of 2:    ", range(0, 31)
                               >> select([](int i) { return 1L << i; })
                               >> take_while([](long p) { return p < 1000; })
                               >> to_vector());

  // Remove duplicates (keeps the first time each value appears)
  int withDuplicates[] = {3, 1, 3, 2, 1, 5, 2};
  printAll("Distinct:       ", from_array(withDuplicates) >> distinct() >> to_vector());

  // One sequence after another, then reversed
  printAll("Concat+reverse: ", range(1, 3)
                               >> concat(range(10, 3))
                               >> reverse()
                               >> to_vector());

  // Pair two sequences item by item. zip_with() gives std::pair items,
  // which we multiply with select() and then add up.
  int prices[] = {120, 75, 300};
  int units[]  = {2, 4, 1};
  int total = from_array(prices)
            >> zip_with(from_array(units))
            >> select([](std::pair<int, int> p) { return p.first * p.second; })
            >> sum();
  Serial.print("Order total:    ");
  Serial.println(total);
}

void loop() {
}
