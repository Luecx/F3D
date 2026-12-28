#pragma once

#include "image_buffer.h"
#include "resource_data.h"

#include <memory>

/** @brief Image file in RAM. Source of textures, never on the GPU itself. */
class ImageData : public ResourceData {
    public:
    explicit ImageData(const std::string& file)
        : ResourceData(file) {}

    /// The pixels or nullptr while they are not in RAM.
    const ImageBuffer* image() const {
        return is_loading() ? nullptr : image_.get();
    }

    protected:
    void load_to_ram() override {
        image_ = std::make_unique<ImageBuffer>(name());
    }
    void unload_from_ram() override {
        image_.reset();
    }
    bool has_ram_data() const override {
        return image_ != nullptr;
    }
    void load_to_gpu() override;
    void unload_from_gpu() override {}

    private:
    std::unique_ptr<ImageBuffer> image_;
};
