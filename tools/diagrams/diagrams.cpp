// Generates the SVG diagrams in docs/images from real ArduinoLinq queries.
//
// Every number drawn in the diagrams is computed by the library itself, so the
// pictures cannot drift away from what the code really does.
//
// Usage: diagrams <output directory>   (see README.md in this folder)

#include "ArduinoLinq.hpp"

#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

using namespace ArduinoLinq;

static const char* FONT = "'Segoe UI', Roboto, Helvetica, Arial, sans-serif";
static const char* MONO = "Consolas, 'Courier New', monospace";

static bool save(const std::string& path, const std::string& text) {
    std::ofstream out(path, std::ios::binary);
    out << text;
    std::printf("wrote %s (%u bytes)\n", path.c_str(), (unsigned)text.size());
    return (bool)out;
}

// -----------------------------------------------------------------------------
// pipeline.svg - animated: values flow through where() -> orderby() -> to_vector()
// -----------------------------------------------------------------------------

struct Item {
    int value;
    int index;  // position in the source array
};

static std::string pipelineSvg() {
    int values[] = {107, 1, 80, 3, 8, 20, 30, 5, 77, 102};
    const int count = sizeof(values) / sizeof(values[0]);
    auto isBig = [](int v) { return v > 10; };

    // The real query, keeping the source index of each item so we can animate it
    std::vector<Item> source;
    for (int i = 0; i < count; i++) source.push_back({values[i], i});

    auto sorted = from(source)
                >> where([&](const Item& it) { return isBig(it.value); })
                >> orderby_ascending([](const Item& it) { return it.value; })
                >> to_vector();

    // The same query on plain ints, as the README shows it
    auto result = from_array(values)
                >> where([](int v) { return v > 10; })
                >> orderby_ascending([](int v) { return v; })
                >> to_vector();

    const int W = 1100, H = 470;
    const int tileW = 62, tileH = 44, gap = 10;
    const int x0 = 340;                       // first tile column
    const int rowY[4] = {70, 170, 270, 370};  // tile top of each row
    const double period = 10.0;               // seconds per loop

    std::ostringstream s;
    s << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"" << W << "\" height=\"" << H
      << "\" viewBox=\"0 0 " << W << " " << H << "\" font-family=\"" << FONT << "\">\n";
    s << "<style>\n"
      << ".tile rect{stroke-width:2}\n"
      << ".keep rect{fill:#f5f3ff;stroke:#8b5cf6}.keep text{fill:#4c1d95}\n"
      << ".drop rect{fill:#f5f3ff;stroke:#8b5cf6}.drop text{fill:#4c1d95}\n"
      << ".dropcolor{animation:dropc " << period << "s linear infinite}\n"
      << "@keyframes dropc{0%,20%{fill:#f5f3ff;stroke:#8b5cf6}24%,100%{fill:#fee2e2;stroke:#ef4444}}\n";

    // One keyframe animation per tile
    for (int i = 0; i < count; i++) {
        int rank = -1;
        for (size_t r = 0; r < sorted.size(); r++)
            if (sorted[r].index == i) rank = (int)r;

        int ax = x0 + i * (tileW + gap);
        int ay = rowY[0];
        if (rank < 0) {
            s << "@keyframes t" << i << "{"
              << "0%,8%{transform:translate(" << ax << "px," << ay << "px);opacity:1}"
              << "18%,26%{transform:translate(" << ax << "px," << rowY[1] << "px);opacity:1}"
              << "34%,100%{transform:translate(" << ax << "px," << rowY[1] << "px);opacity:0}"
              << "}\n";
        } else {
            int bx = x0 + rank * (tileW + gap);
            s << "@keyframes t" << i << "{"
              << "0%,8%{transform:translate(" << ax << "px," << ay << "px);opacity:1}"
              << "18%,30%{transform:translate(" << ax << "px," << rowY[1] << "px);opacity:1}"
              << "44%,54%{transform:translate(" << bx << "px," << rowY[2] << "px);opacity:1}"
              << "66%,90%{transform:translate(" << bx << "px," << rowY[3] << "px);opacity:1}"
              << "97%{transform:translate(" << bx << "px," << rowY[3] << "px);opacity:0}"
              << "98%{transform:translate(" << ax << "px," << ay << "px);opacity:0}"
              << "100%{transform:translate(" << ax << "px," << ay << "px);opacity:1}"
              << "}\n";
        }
        s << "#t" << i << "{animation:t" << i << " " << period << "s ease-in-out infinite}\n";
    }
    s << "</style>\n";

    s << "<rect width=\"" << W << "\" height=\"" << H << "\" rx=\"16\" fill=\"#ffffff\" stroke=\"#e2e8f0\"/>\n";

    // Row labels (the query, one operator per line)
    const char* code[4] = {"from_array(values)", "&gt;&gt; where(v &gt; 10)", "&gt;&gt; orderby_ascending(v)",
                           "&gt;&gt; to_vector()"};
    const char* note[4] = {"10 values", "keeps the items that match", "sorts by a key", "materializes the result"};
    const char* color[4] = {"#2563eb", "#7c3aed", "#7c3aed", "#a16207"};
    for (int r = 0; r < 4; r++) {
        int cy = rowY[r] + tileH / 2;
        s << "<text x=\"40\" y=\"" << cy + 1 << "\" font-family=\"" << MONO << "\" font-size=\"19\" fill=\""
          << color[r] << "\" font-weight=\"700\">" << code[r] << "</text>\n";
        s << "<text x=\"40\" y=\"" << cy + 24 << "\" font-size=\"14\" fill=\"#64748b\">" << note[r] << "</text>\n";
        // ghost slots
        int slots = (r < 2) ? count : (int)sorted.size();
        for (int i = 0; i < slots; i++)
            s << "<rect x=\"" << x0 + i * (tileW + gap) << "\" y=\"" << rowY[r] << "\" width=\"" << tileW
              << "\" height=\"" << tileH << "\" rx=\"8\" fill=\"#f8fafc\" stroke=\"#e2e8f0\" stroke-dasharray=\"4 4\"/>\n";
    }
    // braces of the std::vector result
    int vx0 = x0 - 26, vx1 = x0 + (int)sorted.size() * (tileW + gap) - gap + 10;
    s << "<text x=\"" << vx0 << "\" y=\"" << rowY[3] + 33 << "\" font-family=\"" << MONO
      << "\" font-size=\"32\" fill=\"#a16207\">{</text>\n";
    s << "<text x=\"" << vx1 << "\" y=\"" << rowY[3] + 33 << "\" font-family=\"" << MONO
      << "\" font-size=\"32\" fill=\"#a16207\">}</text>\n";

    // Moving tiles (positioned by the CSS transform only)
    for (int i = 0; i < count; i++) {
        bool keep = isBig(values[i]);
        s << "<g id=\"t" << i << "\" class=\"tile " << (keep ? "keep" : "drop") << "\" transform=\"translate("
          << x0 + i * (tileW + gap) << "," << rowY[0] << ")\">"
          << "<rect width=\"" << tileW << "\" height=\"" << tileH << "\" rx=\"8\"" << (keep ? "" : " class=\"dropcolor\"")
          << "/>"
          << "<text x=\"" << tileW / 2 << "\" y=\"29\" text-anchor=\"middle\" font-family=\"" << MONO
          << "\" font-size=\"19\" font-weight=\"700\">" << values[i] << "</text></g>\n";
    }

    // Caption with the real result
    std::ostringstream res;
    for (size_t i = 0; i < result.size(); i++) res << (i ? ", " : "") << result[i];
    s << "<text x=\"" << W - 40 << "\" y=\"" << H - 22 << "\" text-anchor=\"end\" font-size=\"14\" fill=\"#64748b\">"
      << "result: { " << res.str() << " }   ·   " << result.size() << " of " << count << " values</text>\n";
    s << "</svg>\n";
    return s.str();
}

// -----------------------------------------------------------------------------
// sensor_filter.svg - median and trimmed mean of noisy samples (SensorFilter example)
// -----------------------------------------------------------------------------

static std::string sensorFilterSvg() {
    // 21 readings around 500 with three spikes, like a noisy ADC
    int samples[] = {498, 503, 495, 1010, 501, 497, 506, 492, 499, 504, 60,
                     500, 496, 502, 507, 494, 980, 501, 498, 503, 497};
    const int N = sizeof(samples) / sizeof(samples[0]);
    const int TRIM = 5;

    float mean = from_array(samples) >> select([](int v) { return (float)v; }) >> avg();
    auto sorted = from_array(samples) >> orderby_ascending([](int v) { return v; }) >> to_vector();
    int median = from_array(samples) >> orderby_ascending([](int v) { return v; }) >> element_at_or_default(N / 2);
    float trimmed = from_array(samples)
                  >> orderby_ascending([](int v) { return v; })
                  >> skip(TRIM)
                  >> take(N - 2 * TRIM)
                  >> select([](int v) { return (float)v; })
                  >> avg();

    const int W = 1100, H = 420;
    const int px0 = 70, pw = 470, py0 = 90, ph = 250;  // left plot
    const int qx0 = 590;                               // right plot
    const double vmax = 1100.0;
    auto Y = [&](double v) { return py0 + ph - v / vmax * ph; };
    const double bw = (double)pw / N;

    std::ostringstream s;
    s.setf(std::ios::fixed);
    s.precision(1);
    s << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"" << W << "\" height=\"" << H << "\" viewBox=\"0 0 " << W
      << " " << H << "\" font-family=\"" << FONT << "\">\n";
    s << "<rect width=\"" << W << "\" height=\"" << H << "\" rx=\"16\" fill=\"#ffffff\" stroke=\"#e2e8f0\"/>\n";

    s << "<text x=\"" << px0 << "\" y=\"48\" font-size=\"15\" font-weight=\"700\" letter-spacing=\"1.5\" fill=\"#2563eb\">1 · RAW SAMPLES</text>\n";
    s << "<text x=\"" << px0 << "\" y=\"70\" font-size=\"14\" fill=\"#64748b\">" << N << " readings, 3 spikes</text>\n";
    s << "<text x=\"" << qx0 << "\" y=\"48\" font-size=\"15\" font-weight=\"700\" letter-spacing=\"1.5\" fill=\"#7c3aed\">2 · orderby_ascending() &gt;&gt; skip(" << TRIM
      << ") &gt;&gt; take(" << N - 2 * TRIM << ")</text>\n";
    s << "<text x=\"" << qx0 << "\" y=\"70\" font-size=\"14\" fill=\"#64748b\">sorted; the " << TRIM
      << " lowest and " << TRIM << " highest are dropped</text>\n";

    for (int side = 0; side < 2; side++) {
        int ox = side == 0 ? px0 : qx0;
        s << "<line x1=\"" << ox << "\" y1=\"" << py0 + ph << "\" x2=\"" << ox + pw << "\" y2=\"" << py0 + ph
          << "\" stroke=\"#cbd5e1\"/>\n";
        for (int i = 0; i < N; i++) {
            int v = side == 0 ? samples[i] : sorted[i];
            bool spike = v < 300 || v > 700;
            bool dropped = side == 1 && (i < TRIM || i >= N - TRIM);
            bool mid = side == 1 && i == N / 2;
            const char* fill = side == 0 ? (spike ? "#ef4444" : "#60a5fa")
                                         : (dropped ? "#e2e8f0" : (mid ? "#16a34a" : "#a78bfa"));
            s << "<rect x=\"" << ox + i * bw + 2 << "\" y=\"" << Y(v) << "\" width=\"" << bw - 4 << "\" height=\""
              << py0 + ph - Y(v) << "\" rx=\"3\" fill=\"" << fill << "\"/>\n";
        }
    }

    // Dashed line: the plain mean, pulled up by the spikes
    s << "<line x1=\"" << px0 << "\" y1=\"" << Y(mean) << "\" x2=\"" << px0 + pw << "\" y2=\"" << Y(mean)
      << "\" stroke=\"#ef4444\" stroke-width=\"2\" stroke-dasharray=\"6 4\"/>\n";
    char buf[64];

    // Legend with the computed values
    int ly = H - 34;
    s << "<g font-size=\"15\">\n";
    s << "<rect x=\"" << px0 << "\" y=\"" << ly - 12 << "\" width=\"14\" height=\"14\" rx=\"3\" fill=\"#ef4444\"/>";
    std::snprintf(buf, sizeof(buf), "avg() of everything (dashed): %.1f", mean);
    s << "<text x=\"" << px0 + 22 << "\" y=\"" << ly << "\" fill=\"#334155\">" << buf << "</text>\n";
    s << "<rect x=\"" << qx0 << "\" y=\"" << ly - 12 << "\" width=\"14\" height=\"14\" rx=\"3\" fill=\"#16a34a\"/>";
    s << "<text x=\"" << qx0 + 22 << "\" y=\"" << ly << "\" fill=\"#334155\">median: " << median << "</text>\n";
    s << "<rect x=\"" << qx0 + 190 << "\" y=\"" << ly - 12 << "\" width=\"14\" height=\"14\" rx=\"3\" fill=\"#a78bfa\"/>";
    std::snprintf(buf, sizeof(buf), "trimmed mean: %.1f", trimmed);
    s << "<text x=\"" << qx0 + 212 << "\" y=\"" << ly << "\" fill=\"#334155\">" << buf << "</text>\n";
    s << "</g>\n</svg>\n";

    std::printf("sensor filter: mean %.2f  median %d  trimmed %.2f\n", mean, median, trimmed);
    return s.str();
}

int main(int argc, char** argv) {
    std::string dir = argc > 1 ? argv[1] : ".";
    bool ok = save(dir + "/pipeline.svg", pipelineSvg());
    ok = save(dir + "/sensor_filter.svg", sensorFilterSvg()) && ok;
    return ok ? 0 : 1;
}
