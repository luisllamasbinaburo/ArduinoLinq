# Diagram generator

Small PC program that runs real ArduinoLinq queries and writes the SVG diagrams used in the main README:

| File | What it shows |
|------|---------------|
| `docs/images/pipeline.svg` | Animated: values flowing through `where()` → `orderby_ascending()` → `to_vector()` |
| `docs/images/sensor_filter.svg` | The `SensorFilter` example: plain mean vs. median vs. trimmed mean on noisy samples |

`docs/images/banner.svg` is hand-written and not generated.

## Build and run

Any C++11 compiler works. From the repository root:

```bash
# CMake (Visual Studio, GCC or Clang)
cmake -S tools/diagrams -B build/diagrams
cmake --build build/diagrams --config Release
./build/diagrams/Release/diagrams docs/images   # Visual Studio
./build/diagrams/diagrams docs/images           # GCC / Clang

# or directly with g++
g++ -std=c++11 -I src tools/diagrams/diagrams.cpp -o diagrams && ./diagrams docs/images
```

The program prints the values it computed (mean, median, trimmed mean) so you can check them against the pictures.
