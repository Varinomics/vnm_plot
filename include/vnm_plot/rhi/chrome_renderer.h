#pragma once

// VNM Plot Library - RHI Chrome Renderer
// Qt-free renderer for grid lines, background panes, and preview overlay.

#include <vnm_plot/rhi/frame_context.h>

namespace vnm::plot {

class Primitive_renderer;
class Text_renderer;

// -----------------------------------------------------------------------------
// Chrome Renderer
// -----------------------------------------------------------------------------
// Renders the plot "chrome": backgrounds, separators, grid lines, and preview.
class Chrome_renderer
{
public:
    Chrome_renderer() = default;

    // Batches background rects, calculates grid parameters, and draws grid.
    void render_grid_and_backgrounds(
        const frame_context_t& ctx,
        Primitive_renderer&    prims,
        const Text_renderer*   prepared_text = nullptr);

    // Draws a single horizontal gridline at value 0, regardless of grid_visibility.
    void render_zero_line(const frame_context_t& ctx, Primitive_renderer& prims);

    // Draws preview handles and dimming overlay.
    void render_preview_overlay(const frame_context_t& ctx, Primitive_renderer& prims);
};

} // namespace vnm::plot
