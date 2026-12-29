#pragma once

#include <atomic>
#include <climits>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <Utils/Utils.hpp>

#define DEPRECATE_SIG(name) \
    []{ \
        constexpr unsigned int hash = Utils::hash(name); \
        Mgr.removeSignature(hash); \
    }()

#define ADD_SIG(name, sig) \
    []{ \
        constexpr unsigned int hash = Utils::hash(name); \
        Mgr.addSignature(hash, sig, name); \
    }()

#define GET_SIG(name) \
    []{ \
        constexpr unsigned int hash = Utils::hash(name); \
        return Mgr.getSig(hash); \
    }()

#define GET_SIG_ADDRESS(name) \
    []{ \
        constexpr unsigned int hash = Utils::hash(name); \
        static std::atomic<uintptr_t> cached{SignatureAndOffsetManager::uncachedAddress}; \
        return Mgr.getSigAddress(hash, cached); \
    }()

#define ADD_OFFSET(name, offset) \
    []{ \
        constexpr unsigned int hash = Utils::hash(name); \
        Mgr.addOffset(hash, offset); \
    }()

#define GET_OFFSET(name) \
    []{ \
        constexpr unsigned int hash = Utils::hash(name); \
        static std::atomic<int> cached{SignatureAndOffsetManager::uncachedOffset}; \
        return Mgr.getOffset(hash, cached); \
    }()

/// Signatures and offsets of the running game version. Anything unknown for that version reads as 0.
class SignatureAndOffsetManager {
public:
    static constexpr uintptr_t uncachedAddress = UINTPTR_MAX;
    static constexpr int uncachedOffset = INT_MIN;

    void addSignature(unsigned int hash, const char* sig, const char* name);
    void removeSignature(unsigned int hash);
    [[nodiscard]] const char* getSig(unsigned int hash) const;
    [[nodiscard]] uintptr_t getSigAddress(unsigned int hash) const;

    void addOffset(unsigned int hash, int offset);
    [[nodiscard]] int getOffset(unsigned int hash) const;

    /// Same lookups, remembered at the place of the call once the tables are complete. Offsets are read many times per
    /// frame, so they must not go through the hash table each time.
    [[nodiscard]] uintptr_t getSigAddress(unsigned int hash, std::atomic<uintptr_t>& cached) const {
        const uintptr_t known = cached.load(std::memory_order_relaxed);
        if (known != uncachedAddress) [[likely]] return known;

        const uintptr_t address = getSigAddress(hash);
        if (complete.load(std::memory_order_acquire)) cached.store(address, std::memory_order_relaxed);
        return address;
    }

    [[nodiscard]] int getOffset(unsigned int hash, std::atomic<int>& cached) const {
        const int known = cached.load(std::memory_order_relaxed);
        if (known != uncachedOffset) [[likely]] return known;

        const int offset = getOffset(hash);
        if (complete.load(std::memory_order_acquire)) cached.store(offset, std::memory_order_relaxed);
        return offset;
    }

    void scanAllSignatures();

    /// Call once nothing will be added or removed any more.
    void markComplete() { complete.store(true, std::memory_order_release); }

private:
    struct SignatureData {
        std::string signature;
        std::string name;
        uintptr_t address;
    };
    std::unordered_map<unsigned int, SignatureData> sigs{};
    std::unordered_map<unsigned int, int> offsets{};
    std::atomic<bool> complete{false};
};

extern SignatureAndOffsetManager Mgr;
