// Copyright (c) 2026 Okay Engine contributors
// SPDX-License-Identifier: MIT
//
// memory_pool.hpp - Okay Engine

#pragma once

#include "concurrency.hpp"

#include <okay/util/concurrency.hpp>

#include <array>
#include <concepts>
#include <memory>
#include <mutex>
#include <vector>

namespace okay {

template <typename T>
concept IsAllocator = requires(T t, size_t size, void* ptr) {
    { t.allocate(size) } -> std::same_as<void*>;
    { t.free(ptr) };
};

struct HeapAllocator {
    void* allocate(size_t size) {
        return ::operator new(size);
    }

    void free(void* ptr) {
        ::operator delete(ptr);
    }
};

template <size_t BlobSize>
struct LinearStaticAllocator {
    void* allocate(size_t size) {
        if (_head + size > BlobSize) {
            return nullptr;
        }
        void* mem = reinterpret_cast<void*>(&_blob[_head]);
        _head += size;
        return mem;
    };

    void free(void* ptr) {
        // lol you can't free a specific pointer
    }

   private:
    std::array<uint8_t, BlobSize> _blob;
    std::size_t _head{0};
};

template <typename AllocatorT = HeapAllocator, bool ThreadSafe = false>
    requires(IsAllocator<AllocatorT>)
class MemoryPool {
    struct Handle {
        std::size_t id;
        std::size_t generation;

        void* operator*() noexcept {
            return get();
        }

        void*& operator->() noexcept {
            return get();
        }

        void* get() noexcept {
            if (!_owner || !_owner->valid()) {
                return nullptr;  // TODO: return virtual page memory/dummy memory of proper size
            }
            return _owner->getHandleMemory(this);
        }

       private:
        MemoryPool* _owner;
    };

    struct Stats {
        std::size_t numAllocs{0};
        std::size_t numFrees{0};
        std::size_t smallestAlloc{0};
        std::size_t largestAlloc{0};
    };

    // no move
    MemoryPool(MemoryPool&& other) = delete;
    MemoryPool(std::size_t size) : _size(size) {
        _blob = _allocator.allocate(size);
        if (!_blob) {
            // do something
        }
    };

    ~MemoryPool() {
        _allocator.free(_blob);
    }

    [[nodiscard]] Handle allocate(std::size_t size, const char* allocationName = "") {
        std::lock_guard<ConditionalMutex> guard(_stateLock);
        _stats.numAllocs++;
        _stats.smallestAlloc = std::min(size, _stats.smallestAlloc);
        _stats.largestAlloc = std::max(size, _stats.largestAlloc);
    }

    bool valid(Handle handle) const {
        return false;
    }

    void* getHandleMemory(Handle handle) {

    };

    void free(const Handle& handle) {
        std::lock_guard<ConditionalMutex> guard(_stateLock);
        _stats.numFrees++;
    }

    Stats stats() const {
        return _stats;
    }

   private:
    struct MemoryBlobMeta {
        std::size_t start;
        std::size_t size;
        std::size_t generation;
        std::size_t nextIndex;
        const char* allocationName = "";
    };

    using ConditionalMutex = std::conditional_t<ThreadSafe, std::mutex, NullMutex>;
    ConditionalMutex _stateLock;
    Stats _stats;
    std::vector<MemoryBlobMeta> _blobMeta;
    AllocatorT _allocator;

    size_t _size{0};
    void* _blob;
};

};  // namespace okay
