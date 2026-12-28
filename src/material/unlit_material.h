#pragma once

#include "color_component.h"
#include "material.h"

/** @brief Material that shows its color without light and shadow. Always opaque. */
class UnlitMaterial : public Material {
    public:
    UnlitMaterial() = default;

    MaterialType type() const override {
        return MaterialType::Unlit;
    }
    bool is_transparent() const override {
        return false;
    }
    std::vector<ResourceHandle<TextureResource>> textures() const override;

    void                                         set_color(const ColorComponent& color);
    const ColorComponent&                        color() const {
        return color_;
    }

    private:
    ColorComponent color_;
};
