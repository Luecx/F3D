#pragma once

#include "../gldata/ssbo_data.h"

#include <cstdint>
#include <vector>

/**
 * @brief Buffer with all materials of one type.
 *
 * An index stays valid until it is removed, freed indices are reused.
 * @tparam GpuMaterial The GPU struct of the material type.
 */
template<typename GpuMaterial>
class MaterialBuffer {
    public:
    std::uint32_t add(const GpuMaterial& material) {
        if (!free_indices_.empty()) {
            const std::uint32_t index = free_indices_.back();
            free_indices_.pop_back();
            set(index, material);
            return index;
        }
        materials_.push_back(material);
        dirty_ = true;
        return static_cast<std::uint32_t>(materials_.size() - 1);
    }

    void set(std::uint32_t index, const GpuMaterial& material) {
        materials_[index] = material;
        dirty_            = true;
    }

    void remove(std::uint32_t index) {
        set(index, GpuMaterial {});    // clears the texture handles
        free_indices_.push_back(index);
    }

    /// Uploads pending changes. Returns false if there were none.
    bool upload() {
        if (!dirty_) {
            return false;
        }
        buffer_.set_data(materials_, GL_DYNAMIC_DRAW);
        dirty_ = false;
        return true;
    }

    void bind(GLuint binding_point) const {
        buffer_.bind(binding_point);
    }

    private:
    std::vector<GpuMaterial>   materials_;
    std::vector<std::uint32_t> free_indices_;
    SSBOData                   buffer_;
    bool                       dirty_ {false};
};
