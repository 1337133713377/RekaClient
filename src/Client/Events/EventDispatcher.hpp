#pragma once

#include <algorithm>
#include <atomic>
#include <exception>
#include <mutex>
#include <shared_mutex>
#include <string>
#include <typeinfo>
#include <utility>
#include <vector>

#include <Utils/SehGuard.hpp>

/// Listeners with a lower order run first. Listeners with the same order run in subscription order.
enum struct EventOrder {
    IMMEDIATE,
    HIGH,
    NORMAL,
    LOW,
    LAST
};

/// Owns an event while it travels through its listeners.
template <typename EventT>
class EventHolder {
public:
    template <typename... Args>
    explicit EventHolder(std::in_place_t, Args&&... args) : event(std::forward<Args>(args)...) {}

    [[nodiscard]] EventT* get() { return &event; }
    [[nodiscard]] EventT& ref() { return event; }
    EventT* operator->() { return &event; }

private:
    EventT event;
};

template <typename EventT, typename... Args>
[[nodiscard]] EventHolder<EventT> makeEvent(Args&&... args) {
    return EventHolder<EventT>(std::in_place, std::forward<Args>(args)...);
}

namespace EventDetail {
    /// Number of memory faults a listener may raise before it is cut off for the session.
    inline constexpr int maxFaults = 3;

    /// Number of dispatches, of any event type, currently running on this thread.
    inline thread_local int activeDispatches = 0;

    /// Number of threads that are using the modules right now. EventPause waits for them.
    inline std::atomic<int> busyThreads{0};

    struct Busy {
        Busy() { ++busyThreads; }
        ~Busy() { --busyThreads; }
        Busy(const Busy&) = delete;
        Busy& operator=(const Busy&) = delete;
    };

    /// Logs the failure. When the listener has been cut off, also tells the user which module it belonged to.
    void reportFailure(void* instance, const char* eventName, const std::string& reason, bool cutOff);
}

/// Listeners of one event type.
///
/// Listeners run on the game's own threads, so this class is built around three rules:
///  - nothing is locked while nobody listens;
///  - subscribing or unsubscribing from inside a callback never blocks, the change is applied a little later;
///  - a listener that raises a memory fault does not take the game down with it.
template <typename EventT>
class EventChannel {
public:
    static EventChannel& instance() {
        static EventChannel channel;
        return channel;
    }

    template <auto handler, typename ClassT>
    void listen(ClassT* listener, EventOrder order) {
        submit({Entry(listener, &invoke<handler, ClassT>, order), true});
    }

    /// Once this returns, the handler is not running any more, unless it is called from inside a callback.
    template <auto handler, typename ClassT>
    void deafen(ClassT* listener) {
        submit({Entry(listener, &invoke<handler, ClassT>, EventOrder::NORMAL), false});
    }

    [[nodiscard]] bool hasListeners() const noexcept {
        return count.load(std::memory_order_acquire) != 0;
    }

    void dispatch(EventT& event) {
        if (!hasListeners()) return;

        if (depth > 0) {
            // Nested dispatch: this thread already holds the lock, taking it again could deadlock.
            notifyAll(event);
            return;
        }

        {
            std::shared_lock lock(mutex);
            notifyAll(event);
        }

        if (hasPending.load(std::memory_order_acquire)) applyPending();
    }

private:
    using Invoker = void (*)(void* listener, EventT& event);

    struct Entry {
        void* listener;
        Invoker invoker;
        EventOrder order;
        mutable std::atomic<int> faults{0};

        Entry(void* listener, Invoker invoker, EventOrder order)
            : listener(listener), invoker(invoker), order(order) {}

        Entry(const Entry& other)
            : listener(other.listener), invoker(other.invoker), order(other.order), faults(other.faults.load()) {}

        Entry& operator=(const Entry& other) {
            listener = other.listener;
            invoker = other.invoker;
            order = other.order;
            faults = other.faults.load();
            return *this;
        }

        [[nodiscard]] bool isSame(const Entry& other) const {
            return listener == other.listener && invoker == other.invoker;
        }
    };

    struct Change {
        Entry entry;
        bool add;
    };

    struct Call {
        const Entry& entry;
        EventT& event;
        std::string error;
    };

    template <auto handler, typename ClassT>
    static void invoke(void* listener, EventT& event) {
        (static_cast<ClassT*>(listener)->*handler)(event);
    }

    static void invokeCatching(void* context) {
        auto& call = *static_cast<Call*>(context);
        try {
            call.entry.invoker(call.entry.listener, call.event);
        } catch (const std::exception& e) {
            call.error = e.what();
            if (call.error.empty()) call.error = "exception without a message";
        } catch (...) {
            call.error = "unknown exception";
        }
    }

    void notifyAll(EventT& event) {
        ++depth;
        ++EventDetail::activeDispatches;

        for (const Entry& entry : entries) {
            if (entry.faults.load(std::memory_order_relaxed) >= EventDetail::maxFaults) continue;

            Call call{entry, event, {}};
            if (!SehGuard::run(&invokeCatching, &call)) {
                const bool cutOff = entry.faults.fetch_add(1) + 1 >= EventDetail::maxFaults;
                EventDetail::reportFailure(entry.listener, typeid(EventT).name(), SehGuard::lastFault(), cutOff);
            } else if (!call.error.empty() && loggedErrors.fetch_add(1) < maxLoggedErrors) {
                EventDetail::reportFailure(entry.listener, typeid(EventT).name(), call.error, false);
            }
        }

        --EventDetail::activeDispatches;
        --depth;
    }

    void submit(Change change) {
        if (EventDetail::activeDispatches == 0) {
            std::unique_lock lock(mutex);
            apply(change);
            return;
        }

        // Called from inside a callback. Waiting for the lock here could deadlock with another dispatch,
        // so whoever is dispatching this event applies the change when it is done.
        {
            std::lock_guard lock(pendingMutex);
            pending.push_back(std::move(change));
            hasPending.store(true, std::memory_order_release);
        }

        if (depth == 0 && mutex.try_lock()) {
            std::unique_lock lock(mutex, std::adopt_lock);
            applyPendingLocked();
        }
    }

    void applyPending() {
        std::unique_lock lock(mutex);
        applyPendingLocked();
    }

    void applyPendingLocked() {
        std::vector<Change> changes;
        {
            std::lock_guard lock(pendingMutex);
            changes.swap(pending);
            hasPending.store(false, std::memory_order_release);
        }
        for (const Change& change : changes) apply(change);
    }

    void apply(const Change& change) {
        if (change.add) {
            const bool known = std::ranges::any_of(entries, [&](const Entry& e) { return e.isSame(change.entry); });
            if (!known) {
                const auto position = std::ranges::upper_bound(entries, change.entry.order, {}, &Entry::order);
                entries.insert(position, change.entry);
            }
        } else {
            std::erase_if(entries, [&](const Entry& e) { return e.isSame(change.entry); });
        }
        count.store(entries.size(), std::memory_order_release);
    }

    static constexpr int maxLoggedErrors = 20;
    static inline thread_local int depth = 0;

    std::shared_mutex mutex;
    std::vector<Entry> entries;
    std::atomic<size_t> count{0};

    std::mutex pendingMutex;
    std::vector<Change> pending;
    std::atomic<bool> hasPending{false};

    std::atomic<int> loggedErrors{0};
};
