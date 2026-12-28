#pragma once

#include "resource_state.h"

#include <atomic>
#include <string>

/**
 * @brief Base class of everything that is loaded from a file.
 *
 * A resource knows how to load itself, the ResourceManager decides when. Nobody holds a resource
 * directly, a ResourceHandle keeps it alive and counts how far it has to be loaded.
 *
 * Threads: load_to_ram() runs in the loading thread. While it runs, is_loading() is true and the render
 * thread leaves the resource alone. Everything else runs in the render thread. So no lock is needed and
 * the renderer never waits for a file.
 */
class ResourceData {
    public:
    explicit ResourceData(std::string name);
    virtual ~ResourceData()                           = default;

    ResourceData(const ResourceData&)                 = delete;
    ResourceData&      operator=(const ResourceData&) = delete;

    const std::string& name() const {
        return name_;
    }
    ResourceState state() const {
        return state_;
    }
    bool is_loading() const {
        return loading_;
    }

    /// Used by ResourceHandle. Every require() needs a release() with the same state.
    void require(ResourceState state);
    void release(ResourceState state);
    bool is_required(ResourceState state) const;

    protected:
    /// Reads everything needed from the drive. Runs in the loading thread. Throws if that fails.
    virtual void load_to_ram()     = 0;
    virtual void unload_from_ram() = 0;

    /// False if load_to_ram() has to run (again) to get the RAM data.
    virtual bool has_ram_data() const = 0;

    /// Requests other resources that load_to_gpu() needs. Returns true once they are ready.
    virtual bool prepare_gpu() {
        return true;
    }
    virtual void load_to_gpu()     = 0;
    virtual void unload_from_gpu() = 0;

    /// Called once per frame while the resource is on the GPU. Applies changes made by the application.
    virtual void refresh_gpu() {}

    private:
    friend class ResourceManager;
    friend class LoadingThread;

    std::string                name_;
    std::atomic<ResourceState> state_ {ResourceState::Drive};
    std::atomic<int>           ram_requests_ {0};
    std::atomic<int>           gpu_requests_ {0};
    std::atomic<bool>          loading_ {false};
    bool                       gpu_prepared_ {false};         ///< prepare_gpu() ran, unload_from_gpu() has to undo it.
    bool                       ram_reload_failed_ {false};    ///< On the GPU, but the RAM data could not be read again.
    std::string                load_error_;                   ///< Written by the loading thread before loading_ becomes false.
};
