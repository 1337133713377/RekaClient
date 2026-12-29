#pragma once

#include <chrono>
#include <thread>

// Core event system includes
#include <SDK/SDK.hpp>
#include <Client/Module/ModuleState.hpp>
#include <Utils/GameSupport.hpp>

#include "EventDispatcher.hpp"

class EventManager {
public:
    /// Dispatches an event to all registered listeners; no-ops if the client isn't initialized.
    template <typename EventType>
    void trigger(EventHolder<EventType>& event) {
        if (!hasListeners<EventType>() || !canDispatch()) return;

        // Say it first, check again after: this way an EventPause either sees this thread or stops it
        const EventDetail::Busy busy;
        if (ModuleState::initialized) EventChannel<EventType>::instance().dispatch(event.ref());
    }

    /// Lets hot paths skip building an event nobody is interested in.
    template <typename EventType>
    [[nodiscard]] bool hasListeners() const {
        return EventChannel<EventType>::instance().hasListeners();
    }

private:
    [[nodiscard]] static bool canDispatch() {
        if (!ModuleState::initialized) return false;
        // At the Basic level there is no client instance at all; modules loaded there do not need one.
        return SDK::clientInstance != nullptr || GameSupport::level() == SupportLevel::Basic;
    }
};

extern EventManager eventMgr;

/// While one exists, no event reaches any listener: the modules and their settings can be replaced safely.
/// Never create one from a listener, it would wait for itself.
class EventPause {
public:
    EventPause() : resume(ModuleState::initialized.exchange(false)) {
        while (EventDetail::busyThreads != 0) std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    ~EventPause() {
        if (resume) ModuleState::initialized = true;
    }

    /// The events stay stopped, even after the end of the pause.
    void keep() { resume = false; }

    EventPause(const EventPause&) = delete;
    EventPause& operator=(const EventPause&) = delete;

private:
    bool resume;
};

/// Subscribes a module's handler to an event type at NORMAL priority.
#define Listen(mod, type, listener) EventChannel<type>::instance().listen<listener>(mod, EventOrder::NORMAL);
/// Subscribes a module's handler to an event type at a specific priority.
#define ListenOrdered(mod, type, listener, priority) EventChannel<type>::instance().listen<listener>(mod, priority);
/// Unsubscribes a module's handler from an event type.
#define Deafen(mod, type, listener) EventChannel<type>::instance().deafen<listener>(mod);
