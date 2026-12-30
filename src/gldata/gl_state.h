#pragma once

/** @brief The fixed-function state the renderers switch between passes. */
class GLState {
    public:
    static void set_depth_test(bool enabled);
    static void set_depth_write(bool enabled);

    /// Without it, only the depth is drawn.
    static void set_color_write(bool enabled);

    /// Whether something at the same depth as the existing pixel is drawn, too. The sky lies at the largest depth.
    static void set_equal_depth_visible(bool visible);

    /// Culls back faces. Disabled for double-sided models.
    static void set_face_culling(bool enabled);

    /// Blending of the transparent pass: accumulation adds up, revealage multiplies.
    static void enable_oit_blending();
    static void disable_blending();

    /// Adds the new color to the existing one.
    static void enable_additive_blending();

    /// Mixes the new color with the existing one by its alpha.
    static void enable_alpha_blending();

    /// Adds the new color and hides the existing one by the alpha of the new one. Alpha 0 only adds light.
    static void enable_premultiplied_blending();

    /// Draws only the edges of all triangles.
    static void set_wireframe(bool enabled);
};
