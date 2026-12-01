// FilterAndSort - query an array of structs.
//
// Each sensor has a name, a room and a temperature. We use:
//   where()               keep only the items that match a condition
//   orderby_descending()  sort by a key, largest first
//   select()              transform each item (here: take its name)
//   take()                keep only the first N items
//   to_lookup()           group items by a key
//
// Board: ESP8266 or ESP32. Open the Serial Monitor at 115200 baud.

#include <ArduinoLinq.hpp>

using namespace ArduinoLinq;

struct Sensor {
  const char* name;
  const char* room;
  float temperature;
};

Sensor sensors[] = {
  {"window",  "living",  18.5},
  {"sofa",    "living",  22.1},
  {"oven",    "kitchen", 31.7},
  {"fridge",  "kitchen",  4.2},
  {"desk",    "office",  24.9},
  {"server",  "office",  35.3},
};

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println();

  // 1. Names of the sensors above 20 degrees, hottest first
  auto hot = from_array(sensors)
           >> where([](const Sensor& s) { return s.temperature > 20; })
           >> orderby_descending([](const Sensor& s) { return s.temperature; })
           >> select([](const Sensor& s) { return s.name; })
           >> to_vector();

  Serial.print("Above 20 C (hottest first): ");
  for (const char* name : hot) {
    Serial.print(name);
    Serial.print(' ');
  }
  Serial.println();

  // 2. The two coldest sensors
  Serial.print("Two coldest: ");
  from_array(sensors)
    >> orderby_ascending([](const Sensor& s) { return s.temperature; })
    >> take(2)
    >> for_each([](const Sensor& s) {
         Serial.print(s.name);
         Serial.print(" (");
         Serial.print(s.temperature);
         Serial.print(" C) ");
       });
  Serial.println();

  // 3. Group by room and print the average temperature of each one.
  //    The key is converted to std::string so rooms are compared by text.
  auto byRoom = from_array(sensors)
              >> to_lookup([](const Sensor& s) { return std::string(s.room); });

  const char* rooms[] = {"living", "kitchen", "office"};
  for (const char* room : rooms) {
    float average = byRoom[room]
                  >> select([](const Sensor& s) { return s.temperature; })
                  >> avg();
    Serial.print(room);
    Serial.print(": ");
    Serial.print(average);
    Serial.println(" C");
  }
}

void loop() {
}
