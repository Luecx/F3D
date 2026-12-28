#pragma once

#include "../gldata/texture_data.h"
#include "color_space.h"
#include "image_data.h"
#include "resource_data.h"
#include "resource_handle.h"

#include <cstdint>
#include <memory>
#include <string>

class ResourceManager;

/** @brief Texture on the GPU, created from an image. */
class TextureResource : public ResourceData {
    public:
    TextureResource(ResourceManager& manager, const std::string& file, ColorSpace color_space);

    ColorSpace color_space() const {
        return color_space_;
    }

    /// Bindless handle for shaders, 0 while the texture is not on the GPU.
    std::uint64_t gpu_handle() const {
        return texture_ ? texture_->handle() : 0;
    }

    protected:
    void load_to_ram() override;
    void unload_from_ram() override {
        image_.reset();
    }
    bool has_ram_data() const override {
        return static_cast<bool>(image_);
    }
    bool prepare_gpu() override;
    void load_to_gpu() override;
    void unload_from_gpu() override {
        texture_.reset();
    }

    private:
    ResourceManager&             manager_;
    ColorSpace                   color_space_;
    ResourceHandle<ImageData>    image_;
    std::unique_ptr<TextureData> texture_;
};
