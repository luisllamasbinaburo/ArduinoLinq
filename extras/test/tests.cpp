// PC unit tests for ArduinoLinq.
//
// The library is plain C++11, so it compiles on a desktop without any Arduino mock.
// Build with CMake (see CMakeLists.txt) or directly:
//   g++ -std=c++11 -Wall -Wextra -I src extras/test/tests.cpp -o tests && ./tests

#include "ArduinoLinq.hpp"

#include <cstdio>
#include <string>
#include <utility>
#include <vector>

using namespace ArduinoLinq;

static int failures = 0;
static int checks = 0;

#define CHECK(cond)                                                     \
    do {                                                                \
        ++checks;                                                       \
        if (!(cond)) {                                                  \
            ++failures;                                                 \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        }                                                               \
    } while (0)

template <typename T>
static bool equals(const std::vector<T>& actual, std::initializer_list<T> expected) {
    return actual == std::vector<T>(expected);
}

struct Sensor {
    const char* name;
    const char* room;
    float temperature;
};

static void testSources() {
    int values[] = {3, 1, 2};
    CHECK(equals(from_array(values) >> to_vector(), {3, 1, 2}));

    std::vector<int> vec = {4, 5, 6};
    CHECK(equals(from(vec) >> to_vector(), {4, 5, 6}));
    CHECK(equals(from_copy(std::vector<int>{7, 8}) >> to_vector(), {7, 8}));
    CHECK(equals(from_iterators(vec.begin() + 1, vec.end()) >> to_vector(), {5, 6}));

    CHECK(equals(range(1, 5) >> to_vector(), {1, 2, 3, 4, 5}));
    CHECK((range(1, 0) >> count()) == 0);
    CHECK(equals(repeat(7, 3) >> to_vector(), {7, 7, 7}));
    CHECK((empty<int>() >> count()) == 0);
    CHECK(equals(singleton(42) >> to_vector(), {42}));
}

static void testFilterAndTransform() {
    int values[] = {107, 1, 80, 3, 8, 20, 30, 5, 77, 102};

    CHECK(equals(from_array(values)
                 >> where([](int v) { return v > 10; })
                 >> orderby_ascending([](int v) { return v; })
                 >> to_vector(),
                 {20, 30, 77, 80, 102, 107}));

    CHECK(equals(from_array(values) >> reverse() >> to_vector(),
                 {102, 77, 5, 30, 20, 8, 3, 80, 1, 107}));

    CHECK(equals(range(1, 4) >> select([](int i) { return i * i; }) >> to_vector(), {1, 4, 9, 16}));

    CHECK(equals(range(0, 10) >> skip(4) >> take(3) >> to_vector(), {4, 5, 6}));
    CHECK(equals(range(0, 10) >> take_while([](int i) { return i < 3; }) >> to_vector(), {0, 1, 2}));
    CHECK(equals(range(0, 10) >> skip_while([](int i) { return i < 7; }) >> to_vector(), {7, 8, 9}));

    CHECK(equals(range(0, 31)
                 >> select([](int i) { return 1L << i; })
                 >> take_while([](long p) { return p < 1000; })
                 >> to_vector(),
                 {1L, 2L, 4L, 8L, 16L, 32L, 64L, 128L, 256L, 512L}));

    std::vector<std::vector<int>> nested = {{1, 2}, {}, {3}};
    CHECK(equals(from(nested) >> select_many([](const std::vector<int>& v) { return from(v); }) >> to_vector(),
                 {1, 2, 3}));
}

static void testOrdering() {
    Sensor sensors[] = {
        {"window", "living", 18.5f}, {"sofa", "living", 22.1f},  {"oven", "kitchen", 31.7f},
        {"fridge", "kitchen", 4.2f}, {"desk", "office", 24.9f}, {"server", "office", 35.3f},
    };

    auto hot = from_array(sensors)
             >> where([](const Sensor& s) { return s.temperature > 20; })
             >> orderby_descending([](const Sensor& s) { return s.temperature; })
             >> select([](const Sensor& s) { return std::string(s.name); })
             >> to_vector();
    CHECK(equals(hot, {std::string("server"), std::string("oven"), std::string("desk"), std::string("sofa")}));

    auto coldest = from_array(sensors)
                 >> orderby_ascending([](const Sensor& s) { return s.temperature; })
                 >> take(2)
                 >> select([](const Sensor& s) { return std::string(s.name); })
                 >> to_vector();
    CHECK(equals(coldest, {std::string("fridge"), std::string("window")}));

    // orderby + thenby: by room, then by temperature descending
    auto sorted = from_array(sensors)
                >> orderby_ascending([](const Sensor& s) { return std::string(s.room); })
                >> thenby_descending([](const Sensor& s) { return s.temperature; })
                >> select([](const Sensor& s) { return std::string(s.name); })
                >> to_vector();
    CHECK(equals(sorted, {std::string("oven"), std::string("fridge"), std::string("sofa"),
                          std::string("window"), std::string("server"), std::string("desk")}));

    // Grouping with to_lookup
    auto byRoom = from_array(sensors) >> to_lookup([](const Sensor& s) { return std::string(s.room); });
    CHECK(byRoom.size_of_keys() == 3);
    CHECK((byRoom["kitchen"] >> count()) == 2);
    float living = byRoom["living"] >> select([](const Sensor& s) { return s.temperature; }) >> avg();
    CHECK(living > 20.29f && living < 20.31f);
    CHECK((byRoom["garage"] >> count()) == 0);

    auto byName = from_array(sensors) >> to_map([](const Sensor& s) { return std::string(s.name); });
    CHECK(byName.size() == 6);
    CHECK(byName["desk"].temperature > 24.8f);
}

static void testAggregates() {
    int readings[] = {12, 7, 25, 3, 18, 30, 9, 21};

    CHECK((from_array(readings) >> sum()) == 125);
    CHECK((from_array(readings) >> max()) == 30);
    CHECK((from_array(readings) >> min()) == 3);
    CHECK((from_array(readings) >> avg()) == 15);  // integer division
    float average = from_array(readings) >> select([](int v) { return (float)v; }) >> avg();
    CHECK(average == 15.625f);

    CHECK((from_array(readings) >> count()) == 8);
    CHECK((from_array(readings) >> count([](int v) { return v % 2 == 0; })) == 3);
    CHECK((from_array(readings) >> any([](int v) { return v > 25; })) == true);
    CHECK((from_array(readings) >> all([](int v) { return v > 0; })) == true);
    CHECK((from_array(readings) >> contains(18)) == true);
    CHECK((from_array(readings) >> contains(19)) == false);

    CHECK((from_array(readings) >> first()) == 12);
    CHECK((from_array(readings) >> first([](int v) { return v > 20; })) == 25);
    CHECK((from_array(readings) >> first_or_default([](int v) { return v > 99; })) == 0);
    CHECK((from_array(readings) >> last_or_default()) == 21);
    CHECK((from_array(readings) >> element_at_or_default(2)) == 25);
    CHECK((from_array(readings) >> element_at_or_default(100)) == 0);

    int previous = readings[0];
    int maxJump = from_array(readings) >> aggregate(0, [&previous](int acc, int v) {
                      int jump = v > previous ? v - previous : previous - v;
                      previous = v;
                      return jump > acc ? jump : acc;
                  });
    CHECK(maxJump == 22);

    CHECK((range(1, 100) >> sum()) == 5050);
    CHECK((range(1, 5) >> max([](int i) { return -i; })) == -1);

    // Empty sequences: sum/avg give 0, max/min give the type limits
    CHECK((empty<int>() >> sum()) == 0);
    CHECK((empty<int>() >> avg()) == 0);
    CHECK((empty<int>() >> any()) == false);
}

static void testSetsAndPairs() {
    int withDuplicates[] = {3, 1, 3, 2, 1, 5, 2};
    CHECK(equals(from_array(withDuplicates) >> distinct() >> to_vector(), {3, 1, 2, 5}));

    CHECK(equals(range(1, 3) >> concat(range(10, 3)) >> reverse() >> to_vector(), {12, 11, 10, 3, 2, 1}));
    CHECK(equals(range(1, 4) >> union_with(range(3, 4)) >> to_vector(), {1, 2, 3, 4, 5, 6}));
    CHECK(equals(range(1, 5) >> intersect_with(range(3, 5)) >> to_vector(), {3, 4, 5}));
    CHECK(equals(range(1, 5) >> except(range(3, 5)) >> to_vector(), {1, 2}));

    int prices[] = {120, 75, 300};
    int units[] = {2, 4, 1};
    int total = from_array(prices)
              >> zip_with(from_array(units))
              >> select([](std::pair<int, int> p) { return p.first * p.second; })
              >> sum();
    CHECK(total == 840);

    auto pairs = range(1, 4) >> pairwise() >> to_vector();
    CHECK(pairs.size() == 3);
    CHECK(pairs[0] == std::make_pair(1, 2));
    CHECK(pairs[2] == std::make_pair(3, 4));

    CHECK((range(1, 3) >> sequence_equal(range(1, 3))) == true);
    CHECK((range(1, 3) >> sequence_equal(range(1, 4))) == false);

    const char* words[] = {"a", "b", "c"};
    CHECK((from_array(words) >> select([](const char* w) { return std::string(w); }) >> concatenate(", "))
          == "a, b, c");

    int visited = 0;
    range(1, 4) >> for_each([&visited](int i) { visited += i; });
    CHECK(visited == 10);
}

static void testExceptions() {
    bool thrown = false;
    try {
        (void)(empty<int>() >> first());
    } catch (const sequence_empty_exception&) {
        thrown = true;
    }
    CHECK(thrown);
}

int main() {
    testSources();
    testFilterAndTransform();
    testOrdering();
    testAggregates();
    testSetsAndPairs();
    testExceptions();

    std::printf("%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
