# ArduinoLinq

LINQ-style queries for ESP8266 and ESP32: filter, sort, transform and summarize arrays in one readable expression.

![ArduinoLinq](docs/images/banner.svg)

[![CI](https://github.com/luisllamasbinaburo/ArduinoLinq/actions/workflows/ci.yml/badge.svg)](https://github.com/luisllamasbinaburo/ArduinoLinq/actions/workflows/ci.yml)
[![Arduino Library Manager](https://www.ardu-badge.com/badge/CppLinq.svg)](https://www.ardu-badge.com/CppLinq)
![Platforms](https://img.shields.io/badge/platforms-ESP8266%20%7C%20ESP32-blue)
[![License: MS-PL](https://img.shields.io/badge/license-MS--PL-green)](LICENSE)

ArduinoLinq is an Arduino port of [cpplinq](https://github.com/mrange/cpplinq), a header-only C++11 library that brings the query operators of .NET LINQ to C++. You describe *what* you want from your data (the items above a threshold, sorted, the first three) and the library writes the loops for you.

```cpp
auto top3 = from_array(readings)
          >> where([](int v) { return v > 100; })
          >> orderby_descending([](int v) { return v; })
          >> take(3)
          >> to_vector();
```

> In the Arduino Library Manager this library is called **CppLinq**. The header is `ArduinoLinq.hpp`.

## Why

Typical sketch code for "keep the values greater than 10 and sort them":

<table>
<tr><th>Classic loops</th><th>ArduinoLinq</th></tr>
<tr><td>

```cpp
int result[10];
int n = 0;
for (int i = 0; i < 10; i++) {
  if (values[i] > 10) {
    result[n++] = values[i];
  }
}
// insertion sort
for (int i = 1; i < n; i++) {
  int key = result[i];
  int j = i - 1;
  while (j >= 0 && result[j] > key) {
    result[j + 1] = result[j];
    j--;
  }
  result[j + 1] = key;
}
```

</td><td>

```cpp
auto result = from_array(values)
            >> where([](int v) { return v > 10; })
            >> orderby_ascending([](int v) { return v; })
            >> to_vector();
```

</td></tr>
</table>

Both do the same work. The second one says what it does in four lines, has no index to get wrong, and is easy to change: add `>> take(3)` and you have the three smallest values.

## Features

- **50+ operators**: `where`, `select`, `orderby`, `thenby`, `take`, `skip`, `distinct`, `concat`, `zip_with`, `sum`, `avg`, `min`, `max`, `count`, `any`, `all`, `first_or_default`, `aggregate`, `to_lookup`...
- **Works on what you already have**: C arrays, `std::vector`, `std::list`, any container with iterators, and arrays of your own structs.
- **Lazy evaluation**: operators are chained into a single pass. Nothing runs until the last operator asks for the items, and most operators need no extra memory.
- **Header-only and templated**: you only pay for the operators you use. A query costs a few KB of flash, not the whole library.
- **Tested**: PC unit tests and CI that compiles every example for ESP8266 and ESP32.

## Contents

- [Quick start](#quick-start)
- [Installation](#installation)
- [How it works](#how-it-works)
- [Supported boards](#supported-boards)
- [Examples](#examples)
- [API reference](#api-reference)
- [Tips and limitations](#tips-and-limitations)
- [Tests](#tests)
- [License](#license)

## Quick start

You need an ESP8266 or ESP32 board (a NodeMCU, Wemos D1 mini or ESP32 DevKit is enough) and nothing else.

1. Install **CppLinq** from the Library Manager.
2. Upload this sketch and open the Serial Monitor at 115200 baud:

```cpp
#include <ArduinoLinq.hpp>

using namespace ArduinoLinq;

int values[] = {107, 1, 80, 3, 8, 20, 30, 5, 77, 102};

void setup() {
  Serial.begin(115200);
  delay(500);

  int maxValue = from_array(values) >> max();
  Serial.print("Max: ");
  Serial.println(maxValue);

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
```

Output:

```
Max: 107
Greater than 10, sorted: 20 30 77 80 102 107
```

## Installation

**Arduino IDE / Library Manager**: *Sketch → Include Library → Manage Libraries*, search for **CppLinq** and install it.

**ZIP**: download this repository as a ZIP, then *Sketch → Include Library → Add .ZIP Library*.

**PlatformIO**: add it to `platformio.ini`:

```ini
lib_deps =
    https://github.com/luisllamasbinaburo/ArduinoLinq.git
```

## How it works

A query has three parts, joined with `>>`:

1. **A source** that produces items: `from_array(myArray)`, `from(myVector)`, `range(1, 10)`...
2. **Zero or more operators** that filter, transform or reorder them: `where(...)`, `select(...)`, `orderby(...)`...
3. **A final operator** that produces the result: `to_vector()`, `sum()`, `max()`, `count()`, `for_each(...)`...

![Values flowing through where, orderby_ascending and to_vector](docs/images/pipeline.svg)

Most operators take a lambda: `[](int v) { return v > 10; }` is a small unnamed function that receives an item and returns `true` to keep it. To use a variable from your sketch inside it, capture it: `[&](int v) { return v > threshold; }`.

The query is **lazy**. `from_array(values) >> where(...)` does not loop over anything yet: it builds a small object that knows how to get the next item. The final operator pulls the items one by one through the whole chain. A query like `where >> select >> sum` therefore makes a single pass over the array and allocates nothing. Only operators that need to see every item first (`orderby`, `reverse`, `distinct`, the set operators and the `to_*` operators) store items in a buffer on the heap.

Queries work just as well on arrays of structs. The diagram below comes from the [`SensorFilter`](examples/SensorFilter/SensorFilter.ino) example: sorting noisy samples and dropping the extremes gives a value that ignores spikes, while the plain average does not.

![Plain mean versus median and trimmed mean on noisy samples](docs/images/sensor_filter.svg)

```cpp
float trimmed = from_array(samples)
              >> orderby_ascending([](int v) { return v; })
              >> skip(5)
              >> take(11)
              >> select([](int v) { return (float)v; })
              >> avg();
```

## Supported boards

The library needs a C++11 compiler **and the C++ standard library** (`<vector>`, `<map>`, `<algorithm>`...).

| Board | Status |
|-------|--------|
| ESP32 (all variants with the Arduino-ESP32 core) | ✅ Compiled in CI |
| ESP8266 (NodeMCU, Wemos D1 mini, ESP-01...) | ✅ Compiled in CI |
| Arduino Uno, Nano, Mega and other AVR boards | ❌ The AVR toolchain has no C++ standard library |

Other cores that ship the standard library (RP2040, STM32, SAMD...) will probably work, but they are not tested.

## Examples

All examples are in [`examples/`](examples) and print to the Serial Monitor at 115200 baud.

| Example | What it shows | Hardware |
|---------|---------------|----------|
| [HelloLinq](examples/HelloLinq/HelloLinq.ino) | The smallest query: `max`, `min`, `where`, `orderby`, `to_vector` | Board only |
| [FilterAndSort](examples/FilterAndSort/FilterAndSort.ino) | Arrays of structs: filter, sort, `select` a field, `take`, group with `to_lookup` | Board only |
| [Aggregates](examples/Aggregates/Aggregates.ino) | `sum`, `avg`, `count`, `any`, `all`, `contains`, `first_or_default`, `aggregate` | Board only |
| [Generators](examples/Generators/Generators.ino) | Sequences without arrays: `range`, `repeat`, `skip`, `take_while`, `distinct`, `concat`, `zip_with` | Board only |
| [SensorFilter](examples/SensorFilter/SensorFilter.ino) | Median and trimmed mean of noisy analog readings, shown in the Serial Plotter | Potentiometer or analog sensor |

## API reference

Everything lives in the `ArduinoLinq` namespace. Add `using namespace ArduinoLinq;` after the include, or write `ArduinoLinq::where(...)`. In the tables, `pred` is a function or lambda that takes an item, and `range` is any query.

### Sources

| Function | Produces |
|----------|----------|
| `from_array(array)` | The items of a C array, e.g. `int values[10]` |
| `from(container)` | The items of a `std::vector`, `std::list`... (by reference: the container must outlive the query) |
| `from_copy(container)` | Like `from`, but the query keeps its own copy |
| `from_iterators(begin, end)` | The items between two iterators |
| `range(int start, int count)` | `start, start+1, ...`, `count` numbers |
| `repeat(value, int count)` | `value`, `count` times |
| `empty<T>()` | An empty sequence of `T` |
| `singleton(value)` | A sequence with one item |
| `generate(pred)` | Calls `pred()` until it returns an empty `to_opt<T>()`. Each `to_opt(value)` it returns is one item |

### Filtering and transforming

| Operator | Does |
|----------|------|
| `where(pred)` | Keeps the items for which `pred(item)` is `true` |
| `select(pred)` | Replaces each item with `pred(item)` (the type may change) |
| `select_many(pred)` | `pred(item)` returns a query; all of them are joined into one sequence |
| `take(n)` / `skip(n)` | First `n` items / everything except the first `n` |
| `take_while(pred)` / `skip_while(pred)` | Takes / skips items while `pred(item)` is `true` |
| `distinct()` | Removes duplicates (keeps the first time each value appears) |
| `concat(range)` | This sequence followed by `range` |
| `union_with(range)` | Items in either sequence, without duplicates |
| `intersect_with(range)` | Items present in both sequences |
| `except(range)` | Items not present in `range` |
| `zip_with(range)` | `std::pair` of the items at the same position in both sequences |
| `pairwise()` | `std::pair` of each item and the next one: `(1,2) (2,3) (3,4)` |
| `ref()` | Items as `std::reference_wrapper`, to avoid copying large structs |

### Ordering

| Operator | Does |
|----------|------|
| `orderby(pred, bool ascending = true)` | Sorts by the key `pred(item)` |
| `orderby_ascending(pred)` / `orderby_descending(pred)` | Same, with a fixed direction |
| `thenby(pred, bool ascending = true)` | Second sort key, used when the first one ties. Goes after `orderby` |
| `thenby_ascending(pred)` / `thenby_descending(pred)` | Same, with a fixed direction |
| `reverse()` | Reverses the order |

### Aggregates and element access

| Operator | Returns |
|----------|---------|
| `count()` / `count(pred)` | Number of items (that match) |
| `sum()` / `sum(pred)` | Sum of the items / of `pred(item)` |
| `avg()` / `avg(pred)` | Average, in the **item type** (integer division for `int`) |
| `min()` / `min(pred)`, `max()` / `max(pred)` | Smallest / largest value |
| `aggregate(seed, acc)` | Folds the sequence: `acc(acc(seed, item0), item1)...` |
| `aggregate(seed, acc, result)` | Same, then applies `result` to the final value |
| `any()` / `any(pred)` | `true` if there is at least one item (that matches) |
| `all(pred)` | `true` if every item matches |
| `contains(value)` / `contains(value, pred)` | `true` if `value` is in the sequence (`pred` compares two items) |
| `sequence_equal(range)` / `sequence_equal(range, pred)` | `true` if both sequences have the same items in the same order |
| `first()` / `first(pred)` | First item (that matches). **Throws `sequence_empty_exception` if there is none** (see [Tips](#tips-and-limitations)) |
| `first_or_default()` / `first_or_default(pred)` | First item (that matches), or `T()` (0 for numbers) if there is none |
| `last_or_default()` / `last_or_default(pred)` | Last item (that matches), or `T()` |
| `element_at_or_default(index)` | The item at `index`, or `T()` if the sequence is shorter |

### Results and actions

| Operator | Returns |
|----------|---------|
| `to_vector()` | `std::vector<T>` with the items |
| `to_list()` | `std::list<T>` with the items |
| `to_map(keyPred)` | `std::map<Key, T>`, keyed by `keyPred(item)` |
| `to_lookup(keyPred)` | A lookup that groups the items by key. `lookup[key]` is a query over that group (empty if the key does not exist) |
| `for_each(pred)` | Calls `pred(item)` for each item |
| `concatenate(separator)` | `std::string` with all items (which must be strings) joined by `separator` |

## Tips and limitations

- **Memory.** Templates only generate code for what you use. On ESP8266, `HelloLinq` adds about 2.5 KB of flash to an empty sketch and `FilterAndSort` about 10 KB. RAM is only used by the operators that buffer items (`orderby`, `reverse`, `distinct`, set operators, `to_*`), and it is freed when the query ends.
- **Avoid the heap in fast loops.** On boards with little RAM, building a `std::vector` thousands of times per second fragments the heap. Prefer final operators that return a single value (`sum`, `count`, `max`, `first_or_default`, `for_each`) inside `loop()`.
- **`avg()` keeps the item type.** The average of `int`s is an `int`. Add `>> select([](int v) { return (float)v; })` before `avg()` to keep the decimals.
- **Empty sequences.** `sum()` and `avg()` return 0, `max()` returns the lowest possible value of the type and `min()` the highest. `first()` throws `sequence_empty_exception`. On ESP8266, where exceptions are disabled by default, it calls `abort()` instead and the board resets. Use `first_or_default()` unless you are sure there is a match.
- **`min` and `max` names.** After `using namespace ArduinoLinq;`, `max()` with no arguments is the query operator, and `max(a, b)` is still the normal Arduino function.
- **Printing strings.** `Serial.print` does not accept `std::string`: use `myString.c_str()`.

## Tests

The library is plain C++, so the tests in [`extras/test`](extras/test) run on a PC without any Arduino mock:

```bash
g++ -std=c++11 -Wall -Wextra -I src extras/test/tests.cpp -o tests && ./tests
```

or with CMake (Visual Studio, GCC or Clang):

```bash
cmake -S extras/test -B build/test
cmake --build build/test --config Release
ctest --test-dir build/test -C Release
```

The diagrams in `docs/images` are generated by a small program that runs real queries. See [`tools/diagrams`](tools/diagrams).

## License

ArduinoLinq is based on [cpplinq](https://github.com/mrange/cpplinq) by Mårten Rånge, and both are distributed under the [Microsoft Public License (MS-PL)](LICENSE).

Arduino port by [Luis Llamas](https://www.luisllamas.es). See [CHANGELOG.md](CHANGELOG.md) for the history.
