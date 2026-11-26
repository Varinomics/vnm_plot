#include "test_macros.h"

#include <vnm_plot/core/value_grid.h>

#include <cmath>
#include <initializer_list>
#include <iostream>
#include <iterator>
#include <limits>

namespace plot = vnm::plot;

namespace {

bool nearly_equal(float actual, float expected)
{
    return std::abs(actual - expected) < 1e-5f;
}

bool test_numeric_layers_and_display_scale()
{
    // Six pixels per world unit. The decimal steps are 50, 10, 5, 1 and 0.5.
    constexpr struct
    {
        float spacing, phase, alpha, thickness;
    } expected[] = {
        {300.0f, 43.5f, 0.75f,     1.2f},
        { 60.0f, 43.5f, 0.75f,     1.2f},
        { 30.0f, 13.5f, 0.368644f, 0.894915f},
        {  6.0f,  1.5f, 0.063559f, 0.650847f},
        {  3.0f,  1.5f, 0.025424f, 0.620339f},
    };

    for (float dpr : {1.0f, 1.5f}) {
        const auto levels = plot::build_value_grid_layers(-7.25, 92.75, 600.0 * dpr, 10.0 * dpr);
        TEST_ASSERT(levels.count == (int)std::size(expected), "numeric layer count at DPR " << dpr);
        for (int i = 0; i < levels.count; ++i) {
            TEST_ASSERT(nearly_equal(levels.spacing_px[i], expected[i].spacing * dpr), "spacing at layer " << i);
            TEST_ASSERT(nearly_equal(levels.start_px[i],   expected[i].phase   * dpr), "phase at layer " << i);
            TEST_ASSERT(nearly_equal(levels.alpha[i],        expected[i].alpha),       "alpha at layer " << i);
            TEST_ASSERT(nearly_equal(levels.thickness_px[i], expected[i].thickness),   "thickness at layer " << i);
        }
    }
    return true;
}

bool test_zoom_reveals_finer_subdivisions()
{
    // Halving the world span doubles pixel density and makes the 0.1-unit level visible.
    const auto levels = plot::build_value_grid_layers(-7.25, 42.75, 600.0, 10.0);
    constexpr float expected[] = {120.0f, 60.0f, 12.0f, 6.0f, 1.2f};
    TEST_ASSERT(levels.count == (int)std::size(expected), "zoomed numeric layer count");
    for (int i = 0; i < levels.count; ++i) {
        TEST_ASSERT(nearly_equal(levels.spacing_px[i], expected[i]), "zoomed spacing at layer " << i);
    }
    TEST_ASSERT(nearly_equal(levels.alpha[1], 0.75f),     "five-unit lines should reach full opacity");
    TEST_ASSERT(nearly_equal(levels.alpha[4], 0.002542f), "tenth-unit lines should enter at low opacity");
    return true;
}

bool test_phase_at_large_world_origins()
{
    constexpr double integer_origin    = 10000000000000000.0;
    constexpr double fractional_origin =  1000000000000000.5;
    const auto integer    = plot::build_value_grid_layers(integer_origin,    integer_origin + 100.0,    600.0, 10.0);
    const auto fractional = plot::build_value_grid_layers(fractional_origin, fractional_origin + 100.0, 600.0, 10.0);
    TEST_ASSERT(integer.count == 5 && fractional.count == 5, "translated intervals should keep their layers");
    TEST_ASSERT(integer.spacing_px[2]    == 30.0f && integer.start_px[2]    == 0.0f,
        "the five-unit line should begin at the integer origin");
    TEST_ASSERT(fractional.spacing_px[4] ==  3.0f && fractional.start_px[4] == 0.0f,
        "the half-unit line should begin at the fractional origin");
    return true;
}

bool test_nested_decimal_lines_at_translated_minimum()
{
    constexpr double origin = 100000000.0;
    constexpr double span   = 0x1p-17;
    // This integer lies on every fractional decimal line. One representable
    // step below it is exactly two target pixels away (2^-26 * 1024 / 2^-17).
    for (const double offset : {0.0, -0x1p-26}) {
        const double min_value = origin + offset;
        const auto levels = plot::build_value_grid_layers(min_value, min_value + span, 1024.0, 10.0);
        TEST_ASSERT(levels.count == 7, "expected all seven decimal subdivisions");
        for (int i = 0; i < levels.count; ++i) {
            // A finer layer can place another line before the common origin.
            const bool correct = offset == 0.0 ? levels.start_px[i] == 0.0f
                : nearly_equal(levels.start_px[i], std::fmod(2.0f, levels.spacing_px[i]));
            TEST_ASSERT(correct,
                "phase at offset " << offset << " and layer " << i << " was " << levels.start_px[i]);
        }
    }
    // For n >= 21, 2^-20 * 10^n is an integer divisible by five, even
    // when the scaling factor (starting at 10^23) exceeds double precision.
    constexpr double small = 0x1p-20;
    const auto fine = plot::build_value_grid_layers(small, small + 0x1p-70, 1024.0, 10.0);
    TEST_ASSERT(fine.count == 7, "expected subdivisions down to 1e-24");
    for (int i = 0; i < fine.count; ++i) {
        TEST_ASSERT(fine.start_px[i] == 0.0f, "exact dyadic origin moved at layer " << i);
    }
    return true;
}

bool test_unusable_grid_inputs()
{
    constexpr double inf = std::numeric_limits<double>::infinity();
    constexpr double max = std::numeric_limits<double>::max();
    constexpr double nan = std::numeric_limits<double>::quiet_NaN();
    constexpr double min = std::numeric_limits<double>::min();
    constexpr struct
    {
        double lo, hi, extent, font;
    } cases[] = {
        { 1.0, 1.0, 600.0, 10.0}, { 1.0, 0.0, 600.0, 10.0}, { nan, 1.0, 600.0, 10.0},
        {-max, max, 600.0, 10.0}, { 0.0, min, 600.0, 10.0}, { 0.0, 1.0,   max, 10.0},
        { 0.0, 1.0,   0.0, 10.0}, { 0.0, 1.0, 600.0,  0.0}, { 0.0, 1.0, 600.0,  inf},
    };
    for (const auto& sample : cases) {
        const auto levels = plot::build_value_grid_layers(sample.lo, sample.hi, sample.extent, sample.font);
        TEST_ASSERT(levels.count == 0, "unexpected grid for [" << sample.lo << ", " << sample.hi
            << "], extent " << sample.extent << ", font " << sample.font);
    }
    return true;
}

} // namespace

int main()
{
    int passed = 0;
    int failed = 0;
    RUN_TEST(test_numeric_layers_and_display_scale);
    RUN_TEST(test_zoom_reveals_finer_subdivisions);
    RUN_TEST(test_phase_at_large_world_origins);
    RUN_TEST(test_nested_decimal_lines_at_translated_minimum);
    RUN_TEST(test_unusable_grid_inputs);
    std::cout << "\nValue grid tests: " << passed << " passed, " << failed << " failed\n";
    return failed > 0 ? 1 : 0;
}
