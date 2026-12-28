#pragma once

#include "resource_state.h"

#include <memory>
#include <utility>

/**
 * @brief Shared access to a resource.
 *
 * As long as a handle exists, the resource stays loaded to the requested state:
 * Gpu to draw it, Ram to read its data, Drive to only keep a reference to it.
 */
template<typename T>
class ResourceHandle {
    public:
    ResourceHandle() = default;

    explicit ResourceHandle(std::shared_ptr<T> resource, ResourceState required = ResourceState::Gpu)
        : resource_(std::move(resource))
        , required_(required) {
        if (resource_) {
            resource_->require(required_);
        }
    }

    ~ResourceHandle() {
        reset();
    }

    ResourceHandle(const ResourceHandle& other)
        : ResourceHandle(other.resource_, other.required_) {}
    ResourceHandle(ResourceHandle&& other) noexcept
        : resource_(std::move(other.resource_))
        , required_(other.required_) {
        other.resource_.reset();
    }

    ResourceHandle& operator=(ResourceHandle other) noexcept {
        std::swap(resource_, other.resource_);
        std::swap(required_, other.required_);
        return *this;
    }

    void reset() {
        if (resource_) {
            resource_->release(required_);
            resource_.reset();
        }
    }

    /// A second handle to the same resource that requires a different state.
    ResourceHandle with_state(ResourceState required) const {
        return ResourceHandle(resource_, required);
    }

    T* get() const {
        return resource_.get();
    }
    T* operator->() const {
        return resource_.get();
    }
    T& operator*() const {
        return *resource_;
    }
    explicit operator bool() const {
        return resource_ != nullptr;
    }

    bool operator==(const ResourceHandle& other) const {
        return resource_ == other.resource_;
    }
    bool operator!=(const ResourceHandle& other) const {
        return resource_ != other.resource_;
    }

    private:
    std::shared_ptr<T> resource_;
    ResourceState      required_ {ResourceState::Gpu};
};
