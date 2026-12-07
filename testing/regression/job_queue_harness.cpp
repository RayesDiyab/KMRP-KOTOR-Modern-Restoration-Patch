// KMRP Reverb's measuring thread (src/controller-native/K1JobQueue.h, the code the module
// compiles): jobs in order and one at a time, one thread however many queue at once, a thread
// Windows refuses (the job kept, nothing thrown, the next queue tries again), a job that throws,
// no wake-up lost, and no deadlock with a lock the game's thread holds while it queues (the
// module's g_lock). Test-JobQueue.py builds and runs this; no game.
#include "../../src/controller-native/K1JobQueue.h"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>
#include <system_error>
#include <vector>

using kmrp_reverb::JobQueue;
using namespace std::chrono_literals;

static int failures = 0;
static void Check(bool ok, const char* what)
{
    if (!ok) {
        std::printf("FAIL %s\n", what);
        ++failures;
    }
}

// Waits up to LIMIT for DONE; false on timeout (a lost wake-up or a deadlock). It yields rather
// than sleeps: a 1 ms sleep lasts a whole timer tick (15.6 ms on a default Windows machine), which
// made sections 4 and 5 take most of a minute on a CI machine.
template <class F> static bool Within(std::chrono::milliseconds limit, F done)
{
    const auto end = std::chrono::steady_clock::now() + limit;
    while (!done()) {
        if (std::chrono::steady_clock::now() > end) return false;
        std::this_thread::yield();
    }
    return true;
}

static std::atomic<int> g_starts{0};
static bool CountedStart(void (*run)(JobQueue*), JobQueue* q)
{
    ++g_starts;
    return JobQueue::Detached(run, q);
}
static std::atomic<int> g_refusals{0};
static bool RefusingStart(void (*run)(JobQueue*), JobQueue* q)
{
    // As std::thread does when Windows cannot make a thread: three refusals, then one.
    if (g_refusals++ < 3) throw std::system_error(std::make_error_code(std::errc::resource_unavailable_try_again));
    return JobQueue::Detached(run, q);
}
static bool FalseStart(void (*)(JobQueue*), JobQueue*) { return false; }

int main()
{
    // 1. In order, one at a time, one thread for 8 threads queueing 1,000 jobs each.
    {
        JobQueue& q = *new JobQueue(&CountedStart);   // never freed: its thread outlives this block
        std::atomic<int> running{0}, most{0}, ran{0};
        std::vector<int> order;
        std::mutex orderLock;
        std::vector<std::thread> producers;
        for (int t = 0; t < 8; ++t)
            producers.emplace_back([&, t] {
                for (int i = 0; i < 1000; ++i)
                    q.Queue([&, t, i] {
                        const int now = ++running;
                        int seen = most.load();
                        while (now > seen && !most.compare_exchange_weak(seen, now)) {}
                        { std::lock_guard<std::mutex> lock(orderLock); order.push_back(t * 1000 + i); }
                        --running;
                        ++ran;
                    });
            });
        for (auto& p : producers) p.join();
        Check(Within(10s, [&] { return ran.load() == 8000; }), "8,000 jobs from 8 threads all run");
        Check(most.load() == 1, "one job at a time");
        Check(g_starts.load() == 1, "one thread made");
        // Each producer's jobs in the order it queued them.
        std::vector<int> last(8, -1);
        bool ordered = true;
        for (int v : order) { ordered = ordered && v % 1000 > last[v / 1000]; last[v / 1000] = v % 1000; }
        Check(ordered, "each thread's jobs in the order queued");
        Check(q.Waiting() == 0, "nothing left waiting");
    }

    // 2. Windows refuses the thread: nothing thrown into the caller, the job kept, each later
    // queue tries again; once a thread is made every job waiting runs, the first one first.
    {
        JobQueue& q = *new JobQueue(&RefusingStart);
        std::vector<int> order;
        std::mutex orderLock;
        bool threw = false;
        for (int i = 0; i < 5; ++i) {
            try {
                q.Queue([&, i] { std::lock_guard<std::mutex> lock(orderLock); order.push_back(i); });
            } catch (...) {
                threw = true;
            }
            if (i < 3) Check(!q.Working() && q.Waiting() == static_cast<std::size_t>(i + 1), "refused: the job kept, not started");
        }
        Check(!threw, "refused: nothing thrown into the caller");
        Check(Within(5s, [&] { std::lock_guard<std::mutex> lock(orderLock); return order.size() == 5; }), "refused, then made: every job runs");
        bool inOrder = true;
        for (std::size_t i = 0; i < order.size(); ++i) inOrder = inOrder && order[i] == static_cast<int>(i);
        Check(inOrder, "refused, then made: in order");
        Check(g_refusals.load() == 4, "tried once per queue until made, then never again");
    }
    // A start that says no (without throwing) is the same.
    {
        JobQueue& q = *new JobQueue(&FalseStart);
        q.Queue([] {});
        q.Queue([] {});
        Check(!q.Working() && q.Waiting() == 2, "a start that says no: both jobs kept");
    }

    // 3. A job that throws leaves the thread working for the next.
    {
        JobQueue& q = *new JobQueue;
        std::atomic<int> after{0};
        q.Queue([] { throw std::runtime_error("a measurement failed"); });
        q.Queue([] { throw 42; });
        q.Queue([&] { ++after; });
        Check(Within(5s, [&] { return after.load() == 1; }), "after jobs that throw, the next runs");
    }

    // 4. No wake-up lost: 2,000 times, a job queued while the thread waits runs at once.
    {
        JobQueue& q = *new JobQueue;
        std::atomic<int> done{0};
        bool all = true;
        for (int i = 0; i < 2000 && all; ++i) {
            q.Queue([&] { ++done; });
            all = Within(2s, [&] { return done.load() == i + 1; });
        }
        Check(all, "every job queued to a waiting thread runs");
    }

    // 5. The module's order of locks: the game's thread holds g_lock while it queues, and the job
    // takes g_lock. 500 rounds with the job wanting g_lock while it is held, then let go.
    // The rounds run on a thread of their own, so a deadlock fails the test rather than hanging it.
    {
        JobQueue& q = *new JobQueue;
        static std::mutex gLock;
        static std::atomic<int> done{0};
        static std::atomic<bool> finished{false}, all{true};
        std::thread game([&q] {
            for (int i = 0; i < 500 && all; ++i) {
                {
                    std::lock_guard<std::mutex> lock(gLock);
                    q.Queue([] { std::lock_guard<std::mutex> inner(gLock); ++done; });
                    q.Queue([] { std::lock_guard<std::mutex> inner(gLock); ++done; });
                    std::this_thread::sleep_for(std::chrono::microseconds(50));
                }
                all = Within(2s, [i] { return done.load() == 2 * (i + 1); });
            }
            finished = true;
        });
        // 60 s: the 500 rounds' 50 us sleeps alone can take 8 s at a 15.6 ms tick.
        if (!Within(60s, [] { return finished.load(); })) {
            std::printf("FAIL no deadlock with a lock held while queueing (stuck)\n");
            std::fflush(stdout);
            std::_Exit(1);   // the stuck threads cannot be joined
        }
        game.join();
        Check(all, "no deadlock with a lock held while queueing");
    }

    // The queues' threads are left waiting, as the module's is, and end with the process.
    std::printf("job queue: %s\n", failures ? "FAILED" : "all passed");
    std::fflush(stdout);
    return failures ? 1 : 0;
}
