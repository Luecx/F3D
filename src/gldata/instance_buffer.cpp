#include "instance_buffer.h"

void InstanceBuffer::upload(const std::vector<GpuInstance>& instances) {
    set_data(instances, GL_DYNAMIC_DRAW);
    count_ = static_cast<int>(instances.size());
}
