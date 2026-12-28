#include "loading_thread.h"

#include <exception>
#include <utility>

LoadingThread::LoadingThread()
    : thread_(&LoadingThread::run, this) {}

LoadingThread::~LoadingThread() {
    stop();
}

void LoadingThread::enqueue(std::shared_ptr<ResourceData> resource) {
    resource->loading_ = true;
    {
        const std::lock_guard<std::mutex> lock(mutex_);
        queue_.push_back(std::move(resource));
    }
    wake_up_.notify_one();
}

void LoadingThread::stop() {
    {
        const std::lock_guard<std::mutex> lock(mutex_);
        stopped_ = true;
        for (const auto& resource : queue_) {
            resource->loading_ = false;
        }
        queue_.clear();
    }
    wake_up_.notify_one();
    if (thread_.joinable()) {
        thread_.join();
    }
}

void LoadingThread::run() {
    while (true) {
        std::shared_ptr<ResourceData> resource;
        {
            std::unique_lock<std::mutex> lock(mutex_);
            wake_up_.wait(lock, [this] { return stopped_ || !queue_.empty(); });
            if (stopped_) {
                return;
            }
            resource = std::move(queue_.front());
            queue_.pop_front();
        }

        try {
            resource->load_to_ram();
        } catch (const std::exception& error) {
            resource->load_error_ = error.what();
        }
        // Hands the resource back to the render thread, which sees everything written above.
        resource->loading_ = false;
    }
}
