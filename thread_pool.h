#ifndef THREAD_POOL_H
#define THREAD_POOL_H

#include <condition_variable>
#include <cstdint>
#include <functional>
#include <mutex>
#include <queue>
#include <thread>
#include <utility>
#include <vector>

class ThreadPool {
public:
    // Create the pool with a fixed number of worker threads
    explicit ThreadPool(size_t numThreads, size_t maxPending = SIZE_MAX)
        : maxPending(maxPending), stop(false) {
        for (size_t i = 0; i < numThreads; i++) {
            workers.emplace_back([this]() { workerLoop(); });
        }
    }

    // Add a new task (a function with no arguments/return) to the queue
    bool enqueue(std::function<void()> task) {
        {
            std::lock_guard<std::mutex> lock(queueMutex);
            if (stop || tasks.size() >= maxPending)
                return false;
            tasks.push(std::move(task));
        }
        // Wake up one waiting worker thread
        condition.notify_one();
        return true;
    }

    // Cleanly shut down all worker threads
    ~ThreadPool() {
        {
            std::lock_guard<std::mutex> lock(queueMutex);
            stop = true;
        }
        // Wake up ALL workers so they can notice `stop` and exit
        condition.notify_all();

        for (std::thread &worker : workers) {
            worker.join(); // wait for each thread to actually finish
        }
    }

private:
    std::vector<std::thread> workers;        // the fixed pool of worker threads
    std::queue<std::function<void()>> tasks; // pending work items

    std::mutex queueMutex;             // protects access to `tasks`
    std::condition_variable condition; // lets workers sleep until there's work
    const size_t maxPending;
    bool stop; // signals workers to exit

    // What each worker thread runs, forever, until told to stop
    void workerLoop() {
        while (true) {
            std::function<void()> task;

            {
                std::unique_lock<std::mutex> lock(queueMutex);

                // Sleep until there's either a task available or we're told to stop
                condition.wait(lock, [this]() { return stop || !tasks.empty(); });

                // If we're stopping AND there's no work left, exit the loop
                if (stop && tasks.empty()) {
                    return;
                }

                // Take the next task off the queue
                task = std::move(tasks.front());
                tasks.pop();
            } // lock released here automatically

            // Run the task OUTSIDE the lock, so other workers can keep pulling tasks
            task();
        }
    }
};

#endif
