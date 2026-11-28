#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace vnm::plot::detail {

// Coordinates of an actual main-view LINE vertex. offset addresses its padded native stroke buffer.
struct crossing_vertex_t
{
    double time, value, x, y;
    std::size_t offset;
    bool starts_span;
};

struct line_tint_clip_t
{
    int x, top, width, height;
    int binding;
    std::size_t offset, segments;
};

struct crossing_clips_t
{
    std::vector<line_tint_clip_t> fast, slow;
};

inline crossing_clips_t line_crossing_clips(
    const std::vector<crossing_vertex_t>& fast,
    const std::vector<crossing_vertex_t>& slow,
    double max_gap, double radius_px, int width, int height)
{
    struct pair_t { const crossing_vertex_t* fast; const crossing_vertex_t* slow; };
    struct hit_t { double x, y; int binding; };
    std::vector<pair_t> run;
    std::vector<hit_t> hits;
    crossing_clips_t out;

    const auto finish_run = [&]() {
        int last_side = 0;
        for (std::size_t i = 0; i < run.size(); ++i) {
            const auto& p = run[i];
            const double difference = p.fast->value - p.slow->value;
            const int side = (difference > 0) - (difference < 0);
            if (!side) {
                continue;
            }
            if (last_side && last_side != side) {
                const auto& prev = run[i - 1];
                const double left = prev.fast->y - prev.slow->y;
                const double right = p.fast->y - p.slow->y;
                // Endpoints use the shader's pixel snap. If both strokes round onto each other,
                // retain the original intersection on their coincident segment.
                const double previous = prev.fast->value - prev.slow->value;
                const double fraction = left != right ? left / (left - right) : previous / (previous - difference);
                hits.push_back({std::lerp(prev.fast->x, p.fast->x, fraction),
                                std::lerp(prev.fast->y, p.fast->y, fraction), side > 0 ? 1 : 2});
            }
            last_side = side;
        }
        for (std::size_t i = 0; i < hits.size(); ++i) {
            const auto& hit = hits[i];
            double radius = radius_px;
            if (i > 0) { radius = std::min(radius, (hit.x - hits[i - 1].x) * 0.3); }
            if (i + 1 < hits.size()) { radius = std::min(radius, (hits[i + 1].x - hit.x) * 0.3); }
            if (radius < 1.0 || hit.x + radius <= 0 || hit.x - radius >= width ||
                hit.y + radius <= 0 || hit.y - radius >= height) {
                continue;
            }
            const int x0 = int(std::floor(std::max(0.0, hit.x - radius)));
            const int x1 = int(std::ceil(std::min(double(width), hit.x + radius)));
            const int y0 = int(std::floor(std::max(0.0, hit.y - radius)));
            const int y1 = int(std::ceil(std::min(double(height), hit.y + radius)));
            auto first = std::lower_bound(run.begin(), run.end(), x0,
                [](const pair_t& p, int x) { return p.fast->x < x; });
            if (first != run.begin()) { --first; }
            auto last = std::upper_bound(first, run.end(), x1,
                [](int x, const pair_t& p) { return x < p.fast->x; });
            if (last == run.end()) { --last; }
            if (first >= last) { continue; }
            const std::size_t count = static_cast<std::size_t>(last - first);
            out.fast.push_back({x0, y0, x1 - x0, y1 - y0, hit.binding, first->fast->offset, count});
            out.slow.push_back({x0, y0, x1 - x0, y1 - y0, hit.binding, first->slow->offset, count});
        }
        run.clear();
        hits.clear();
    };

    std::size_t a = 0, b = 0;
    while (a < fast.size() && b < slow.size()) {
        const auto& f = fast[a];
        const auto& s = slow[b];
        if (f.time != s.time) {
            finish_run();
            if (f.time < s.time) { ++a; }
            else                 { ++b; }
            continue;
        }
        if (f.starts_span || s.starts_span || (!run.empty() &&
            (f.time <= run.back().fast->time || f.time - run.back().fast->time > max_gap))) {
            finish_run();
        }
        run.push_back({&f, &s});
        ++a;
        ++b;
    }
    finish_run();
    return out;
}

} // namespace vnm::plot::detail
