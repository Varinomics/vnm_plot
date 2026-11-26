#pragma once

#include <vnm_plot/core/types.h>

namespace vnm::plot {

/**
 * Build coarse-to-fine decimal grid layers for an ascending numeric interval.
 * Each pixel phase is measured from min_value toward max_value. pixel_span and
 * font_px use render-target pixels; the reference font height controls density.
 * Unusable intervals or pixel scales produce no layers.
 */
grid_layer_params_t build_value_grid_layers(
    double min_value, double max_value, double pixel_span, double font_px);

} // namespace vnm::plot
