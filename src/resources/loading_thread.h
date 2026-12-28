#pragma once

#include "resource_data.h"

#include <condition_variable>
#include <deque>
#include <memory>
#include <mutex>
#include <thread>

/**
 * @brief Reads files in the background, one resource after the other.
 *
 * Never calls OpenGL. The queue is only locked to add or take an entry, never while a file is read.
 */
class LoadingThread {
    public:
    LoadingThread();
    ~LoadingThread();

    LoadingThread(const LoadingThread&)            = delete;
    LoadingThread& operator=(const LoadingThread&) = delete;

    /// Queues ResourceData::load_to_ram(). The resource counts as loading until it is done.
    void enqueue(std::shared_ptr<ResourceData> resource);

    /// Waits for the current file and drops the rest of the queue.
    void stop();

    private:
    void                                      run();

    std::mutex                                mutex_;
    std::condition_variable                   wake_up_;
    std::deque<std::shared_ptr<ResourceData>> queue_;
    bool                                      stopped_ {false};
    std::thread                               thread_;    ///< Last member: starts after the others exist.
};
