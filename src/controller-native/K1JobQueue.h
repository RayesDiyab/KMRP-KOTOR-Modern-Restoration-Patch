#pragma once
// KMRP Reverb's measuring thread (K1RoomReverb.cpp): jobs run one at a time, in the order queued,
// on one thread made with the first job and never ended (detached: Windows stops it when the game
// quits). Apart from the module so that Test-JobQueue.py runs the same code, with a thread start
// of its own (one that fails, one it can count). Moved here unchanged from K1RoomReverb.cpp
// (2026-12-07): Worker is Run, Queue is Queue.
//
// The jobs have a lock of their own: the game's thread queues with K1RoomReverb.cpp's g_lock held,
// and a job takes g_lock only after this lock is let go, so neither waits on the other in turn.
#include <condition_variable>
#include <deque>
#include <functional>
#include <mutex>
#include <thread>

namespace kmrp_reverb {

class JobQueue {
public:
    // Makes the thread that runs RUN(QUEUE); true once it is made. It may also throw (std::thread
    // throws std::system_error when Windows refuses a thread).
    using Start = bool (*)(void (*run)(JobQueue*), JobQueue* queue);
    static bool Detached(void (*run)(JobQueue*), JobQueue* queue)
    {
        std::thread(run, queue).detach();
        return true;
    }

    explicit JobQueue(Start start = &Detached) : start_(start) {}

    void Queue(std::function<void()> job)
    {
        {
            std::lock_guard<std::mutex> lock(lock_);
            jobs_.push_back(std::move(job));
            // Counted as started only once it is: a thread that cannot be made leaves the job queued
            // and the next Queue tries again, and nothing is thrown into the game's call
            // (docs/audio-audit-1.6.1.md, RV-4). Until then the room keeps the game's own reverb.
            if (!working_) {
                try {
                    working_ = start_(&Worker, this);
                } catch (...) {
                }
            }
        }
        wake_.notify_one();
    }

    // The jobs waiting, and whether the thread was made (for the tests and the log).
    std::size_t Waiting()
    {
        std::lock_guard<std::mutex> lock(lock_);
        return jobs_.size();
    }
    bool Working()
    {
        std::lock_guard<std::mutex> lock(lock_);
        return working_;
    }

private:
    static void Worker(JobQueue* q) { q->Run(); }
    void Run()
    {
        for (;;) {
            std::function<void()> job;
            {
                std::unique_lock<std::mutex> lock(lock_);
                wake_.wait(lock, [this] { return !jobs_.empty(); });
                job = std::move(jobs_.front());
                jobs_.pop_front();
            }
            try { job(); } catch (...) {}
        }
    }

    std::mutex lock_;
    std::condition_variable wake_;
    std::deque<std::function<void()>> jobs_;
    bool working_ = false;
    Start start_;
};

}  // namespace kmrp_reverb
