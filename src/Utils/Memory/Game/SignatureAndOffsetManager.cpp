#include "SignatureAndOffsetManager.hpp"

#include <Utils/Memory/Memory.hpp>
#include <algorithm>
#include <atomic>
#include <thread>
#include <vector>

SignatureAndOffsetManager Mgr;

void SignatureAndOffsetManager::addSignature(unsigned int hash, const char* sig, const char* name) {
    sigs[hash] = { sig, name, 0 };
}

void SignatureAndOffsetManager::removeSignature(unsigned int hash) {
    sigs.erase(hash);
}

const char* SignatureAndOffsetManager::getSig(unsigned int hash) const {
    auto it = sigs.find(hash);
    return it != sigs.end() ? it->second.signature.c_str() : nullptr;
}

uintptr_t SignatureAndOffsetManager::getSigAddress(unsigned int hash) const {
    auto it = sigs.find(hash);
    return it != sigs.end() ? it->second.address : 0;
}

void SignatureAndOffsetManager::addOffset(unsigned int hash, int offset) {
    offsets[hash] = offset;
}

int SignatureAndOffsetManager::getOffset(unsigned int hash) const {
    auto it = offsets.find(hash);
    return it != offsets.end() ? it->second : 0; // Default to 0 if not found
}

void SignatureAndOffsetManager::scanAllSignatures() {
    std::vector<SignatureData*> work;
    work.reserve(sigs.size());
    for (auto& [hash, data] : sigs) work.push_back(&data);

    std::atomic<size_t> next{0};
    auto worker = [&work, &next] {
        for (size_t i = next.fetch_add(1); i < work.size(); i = next.fetch_add(1))
            work[i]->address = Memory::findSig(work[i]->signature, work[i]->name);
    };

    const size_t threadCount = std::min<size_t>(std::max(1u, std::thread::hardware_concurrency()), work.size());
    std::vector<std::jthread> threads; // Joined when it goes out of scope
    for (size_t i = 0; i < threadCount; ++i) threads.emplace_back(worker);
}
