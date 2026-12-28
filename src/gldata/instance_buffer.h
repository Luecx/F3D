#pragma once

#include "gpu_instance.h"
#include "ssbo_data.h"

#include <vector>

/** @brief The visible instances of one entity on the GPU. */
class InstanceBuffer : public SSBOData {
    public:
    static constexpr GLuint BINDING = 0;

    void                    upload(const std::vector<GpuInstance>& instances);

    using SSBOData::bind;
    void bind() const override {
        SSBOData::bind(BINDING);
    }

    int count() const {
        return count_;
    }

    private:
    int count_ {0};
};
