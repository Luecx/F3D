#include "resource_data.h"

#include <cassert>
#include <utility>

ResourceData::ResourceData(std::string name)
    : name_(std::move(name)) {}

void ResourceData::require(ResourceState state) {
    assert(state != ResourceState::Failed);
    if (state == ResourceState::Ram) {
        ++ram_requests_;
    } else if (state == ResourceState::Gpu) {
        ++gpu_requests_;
    }
}

void ResourceData::release(ResourceState state) {
    if (state == ResourceState::Ram) {
        --ram_requests_;
    } else if (state == ResourceState::Gpu) {
        --gpu_requests_;
    }
}

bool ResourceData::is_required(ResourceState state) const {
    switch (state) {
        case ResourceState::Ram: return ram_requests_ > 0;
        case ResourceState::Gpu: return gpu_requests_ > 0;
        default: return false;
    }
}
