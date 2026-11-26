#include <vnm_plot/core/value_grid.h>
#include "grid_helpers.h"
#include <vnm_plot/core/algo.h>
#include <vnm_plot/core/constants.h>

#include <algorithm>
#include <charconv>
#include <cmath>
#include <limits>

namespace vnm::plot {

double detail::get_decade_shift(double step, int index, double min_value)
{
    if (!(step > 0.0) || !std::isfinite(step) || !std::isfinite(min_value)) {
        return 0.0;
    }
    // Each step is 1 or 5 times a power of ten.
    const int coefficient = (index & 1) ? 5 : 1;
    const int exponent    = (index - k_unit_decade_index - (index & 1)) / 2;
    if (exponent >= 0 && exponent + (index & 1) <= 22) {
        return get_shift(step, min_value);
    }
    if (exponent < 0 && exponent >= -22) {
        // These powers of ten are exactly representable in a double.
        const double scale     = std::pow(10.0, -exponent);
        const double fraction  = std::fmod(-min_value, 1.0);
        const double remainder = scaled_grid_remainder(fraction, scale, coefficient);
        return (remainder < 0.0 ? remainder + coefficient : remainder) / scale;
    }

    // At larger exponents the power of ten itself is rounded. Read the
    // decimal remainder at the step's place directly from the coordinate.
    constexpr int k_digits = std::numeric_limits<double>::max_digits10;
    char decimal[std::numeric_limits<double>::max_exponent10 + 2 * k_digits + 8];
    const double magnitude = std::abs(exponent < 0 ? std::fmod(min_value, 1.0) : min_value);
    const int precision = std::max(0, -exponent) + k_digits;
    const char* end = std::to_chars(decimal, decimal + sizeof(decimal), magnitude,
        std::chars_format::fixed, precision).ptr;
    const char* point = end - precision - 1;
    if (exponent >= point - decimal) {
        return magnitude == 0.0 || min_value <= 0.0 ? magnitude : step - magnitude;
    }
    // Higher digits are multiples of ten and both possible coefficients divide ten.
    const char* unit  = exponent < 0 ? point - exponent : point - exponent - 1;
    double remainder  = 0.0;
    for (const char* digit = end - 1; digit > unit; --digit) {
        if (digit != point) {
            remainder = (remainder + (*digit - '0')) / 10.0;
        }
    }
    remainder += (*unit - '0') % coefficient;
    if (min_value > 0.0 && remainder != 0.0) {
        remainder = coefficient - remainder;
    }
    return (remainder / coefficient) * step;
}

grid_layer_params_t build_value_grid_layers(
    double min_value, double max_value, double pixel_span, double font_px)
{
    grid_layer_params_t levels;
    const double range = max_value - min_value;
    constexpr double k_max_pixel_span = std::numeric_limits<float>::max();
    if (!(range > 0.0) || !std::isfinite(range) ||
        !(pixel_span > 0.0 && pixel_span <= k_max_pixel_span) ||
        !(font_px > 0.0) || !std::isfinite(font_px))
    {
        return levels;
    }

    const double px_per_unit = pixel_span / range;
    if (!(px_per_unit > 0.0) || !std::isfinite(px_per_unit)) {
        return levels;
    }

    double step;
    int index;
    detail::select_decade_step(range, step, index);
    const double cell_span_min = font_px * detail::k_cell_span_min_factor;
    const double fade_den = std::max(
        1e-6, font_px * (detail::k_cell_span_max_factor - detail::k_cell_span_min_factor));

    while (levels.count < grid_layer_params_t::k_max_levels) {
        const double spacing = step * px_per_unit;
        if (spacing < cell_span_min || spacing < std::numeric_limits<float>::denorm_min()) {
            break;
        }
        if (spacing <= k_max_pixel_span) {
            const float spacing_px = (float)spacing;
            const float phase_px   = (float)(detail::get_decade_shift(step, index, min_value) * px_per_unit);
            detail::append_grid_level(levels, spacing_px, phase_px < spacing_px ? phase_px : 0.0f,
                cell_span_min, fade_den);
        }
        step /= detail::decade_step_factor(--index);
    }
    return levels;
}

} // namespace vnm::plot
