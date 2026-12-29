#pragma once

/** @brief Number of draw calls in the last frame. */
struct RenderStatistics {
    int main_draw_calls {0};          ///< Opaque and transparent pass.
    int depth_draw_calls {0};         ///< Depth before the opaque pass, only drawn if something needs it.
    int shadow_draw_calls {0};        ///< All shadow maps together.
    int reflection_draw_calls {0};    ///< Surroundings that objects mirror.
    int view_draw_calls {0};          ///< Images of views, with all their passes except for the shadows.
};
