#include "BackgroundTasks.hpp"

#include <atomic>
#include <condition_variable>
#include <deque>
#include <exception>
#include <mutex>
#include <thread>
#include <vector>

#include <Utils/Logger/Logger.hpp>

namespace {
    class Workers {
    public:
        std::atomic<bool> stopping = false;

        void add(std::function<void()> job) {
            const std::lock_guard lock(mutex);
            if (stopping) return;

            jobs.push_back(std::move(job));
            if (jobs.size() > idle && threads.size() < maxThreads) threads.emplace_back([this] { work(); });
            wakeUp.notify_one();
        }

        void stop() {
            std::vector<std::thread> running;
            {
                const std::lock_guard lock(mutex);
                stopping = true;
                jobs.clear();
                running.swap(threads);
            }
            wakeUp.notify_all();
            for (std::thread& thread : running) thread.join();
        }

    private:
        static constexpr size_t maxThreads = 4;

        std::mutex mutex;
        std::condition_variable wakeUp;
        std::deque<std::function<void()>> jobs;
        std::vector<std::thread> threads;
        size_t idle = 0;

        void work() {
            std::unique_lock lock(mutex);
            while (true) {
                ++idle;
                wakeUp.wait(lock, [this] { return stopping || !jobs.empty(); });
                --idle;
                if (stopping) return;

                std::function<void()> job = std::move(jobs.front());
                jobs.pop_front();

                lock.unlock();
                perform(job);
                job = nullptr; // What the job holds may take time to destroy: not while the queue is locked
                lock.lock();
            }
        }

        static void perform(const std::function<void()>& job) {
            try {
                job();
            } catch (const std::exception& e) {
                LOG_ERROR("A background task failed: {}", e.what());
            } catch (...) {
                LOG_ERROR("A background task failed");
            }
        }
    };

    // Never destroyed, on purpose: when the game closes, Windows has already killed the threads, and destroying a
    // std::thread that nobody waited for is an error.
    Workers& workers = *new Workers;
}

void BackgroundTasks::run(std::function<void()> job) { workers.add(std::move(job)); }
bool BackgroundTasks::isStopping() { return workers.stopping; }
void BackgroundTasks::stop() { workers.stop(); }
