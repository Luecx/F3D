#pragma once

#include "../../gldata/texture_data.h"
#include "../../shield/shield_hits.h"
#include "../common/scene_shader.h"

#include <array>

/** @brief Draws shields. Needs the scene to find out what cuts them and to bend what is behind them. */
class ShieldShader : public SceneShader {
    public:
    /// @param for_reflection Leaves out everything that needs the scene.
    bool init(const std::filesystem::path& shader_directory, bool for_reflection = false);

    /// Not for reflections.
    void load_scene(const TextureData& color, const TextureData& depth) const;

    /// Loads the hits on the item.
    void load_item(const RenderItem& item) const override;

    protected:
    void get_all_uniform_locations() override;

    private:
    bool                                  for_reflection_ {false};
    int                                   scene_color_ {-1};
    int                                   scene_depth_ {-1};
    int                                   hit_count_ {-1};
    std::array<int, ShieldHits::MAX_HITS> hits_ {};
    std::array<int, ShieldHits::MAX_HITS> hit_strengths_ {};
};
