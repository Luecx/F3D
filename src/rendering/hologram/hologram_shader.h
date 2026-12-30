#pragma once

#include "../common/scene_shader.h"

/** @brief Draws models as holograms. */
class HologramShader : public SceneShader {
    public:
    bool init(const std::filesystem::path& shader_directory);

    /// Chooses the stripes that the next models are drawn with: -1 and 1 for those that slipped to a side, 0 for all others.
    void load_slip(int slip) const;

    /// Loads the height of the model.
    void load_item(const RenderItem& item) const override;

    protected:
    void get_all_uniform_locations() override;

    private:
    int slip_ {-1};
    int model_height_ {-1};
};
