# Changelog

All notable changes to this project are documented here.
The library is published in the Arduino Library Manager as **CppLinq**.

## [1.1.0] - 2026-12-01

### Fixed
- `select_many()` stopped at the first inner sequence that was empty instead of skipping it.
- `from_copy()` kept iterators into the temporary it was built from, so reading it was undefined behaviour.
  The range now always iterates over its own copy.
- `lookup[key]` (from `to_lookup()`) returned the group of the next key when `key` did not exist.
  It now returns an empty sequence.
- `first()` and `first(pred)` did not compile when exceptions are disabled (the ESP8266 default).
  Without exception support they now call `abort()`, which is what an uncaught exception does.
  You can override this behaviour by defining `CPPLINQ_THROW(ex)` before including the header.
- The `Example` sketch did not compile, because it was missing `using namespace ArduinoLinq;`.
- Removed the `-Wunused-parameter` warnings and a stray `#` in the header.
- `CPPLINQ_NOEXCEPT` is now `noexcept` instead of the deprecated `throw ()`, so the header builds cleanly in C++17 and C++20.

### Changed
- `architectures` is now `esp8266,esp32`. The library needs the C++ standard library, which the AVR toolchain does not ship.
- LICENSE is now the Microsoft Public License (MS-PL), the license of the original cpplinq code.
- Updated the `library.properties` description and category, and filled in `keywords.txt` with every operator.

### Added
- New examples: `HelloLinq`, `FilterAndSort`, `Aggregates`, `SensorFilter` and `Generators`. They replace `Example`.
- `library.json` for PlatformIO.
- PC unit tests in `extras/test`, built with CMake or g++.
- GitHub Actions CI that runs the tests in C++11, C++17 and C++20, compiles every example for ESP8266 and ESP32, and runs Arduino Lint.
- README with diagrams, plus `tools/diagrams`, which generates them from real queries.

## [1.0.0] - 2019-08-06

- First release: cpplinq wrapped in the `ArduinoLinq` namespace.
