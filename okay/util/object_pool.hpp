// Copyright (c) 2026 Okay Engine contributors
// SPDX-License-Identifier: MIT
//
// object_pool.hpp - Okay Engine

#pragma once

#include <okay/core/engine/engine.hpp>
#include <okay/util/logger.hpp>
#include <okay/util/option.hpp>

#include <cstdint>
#include <functional>
#include <iterator>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace okay {

template <typename T>
class ObjectPool final {
   public:
    template <bool IsConst>
    class IteratorBase {
       private:
        using PoolType = std::conditional_t<IsConst, const ObjectPool<T>, ObjectPool<T>>;

       public:
        using iterator_category = std::forward_iterator_tag;
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using pointer = std::conditional_t<IsConst, const T*, T*>;
        using reference = std::conditional_t<IsConst, const T&, T&>;

        IteratorBase() = default;

        IteratorBase(PoolType* pool, std::uint32_t index) : _pool(pool), _index(index) {
            skipDead();
        }

        reference operator*() const {
            return _pool->_slots[_index].ref();
        }
        pointer operator->() const {
            return &_pool->_slots[_index].ref();
        }
        IteratorBase& operator++() {
            ++_index;
            skipDead();
            return *this;
        }
        IteratorBase operator++(int) {
            IteratorBase temp = *this;
            ++(*this);
            return temp;
        }
        bool operator==(const IteratorBase& other) const {
            return _pool == other._pool && _index == other._index;
        }
        bool operator!=(const IteratorBase& other) const {
            return !(*this == other);
        }

       private:
        void skipDead() {
            while (_pool != nullptr && _index < _pool->_slots.size() &&
                   !_pool->_slots[_index].alive()) {
                ++_index;
            }
        }

        PoolType* _pool{nullptr};
        std::uint32_t _index{0};
    };

    using Iterator = IteratorBase<false>;
    using ConstIterator = IteratorBase<true>;

    struct ObjectPoolHandle {
        std::uint32_t index{invalidIndex()};
        std::uint32_t generation{0};
        ObjectPool<T>* owner{nullptr};

        static constexpr std::uint32_t invalidIndex() {
            return 0xFFFFFFFFu;
        }
        static ObjectPoolHandle invalidHandle() {
            return {};
        }

        bool operator==(const ObjectPoolHandle& other) const {
            return index == other.index && generation == other.generation && owner == other.owner;
        }

        bool operator!=(const ObjectPoolHandle& other) const {
            return !(*this == other);
        }

        // operator overloads for std::map
        bool operator<(const ObjectPoolHandle& other) const {
            if (owner != other.owner)
                return std::less<ObjectPool<T>*>{}(owner, other.owner);
            if (index != other.index)
                return index < other.index;
            return generation < other.generation;
        }
        bool operator>(const ObjectPoolHandle& other) const {
            return other < *this;
        }
        bool operator<=(const ObjectPoolHandle& other) const {
            return !(other < *this);
        }
        bool operator>=(const ObjectPoolHandle& other) const {
            return !(*this < other);
        }

        bool isValid() const {
            return owner != nullptr && owner->valid(*this);
        }

        const T* get() const {
            if (!isValid())
                throw std::runtime_error("Dereferenced an invalid object handle!");
            return &std::as_const(*owner).get(*this);
        }
        T* get() {
            if (!isValid())
                throw std::runtime_error("Dereferenced an invalid object handle!");
            return &owner->get(*this);
        }
        const T& operator*() const {
            return *get();
        }
        T& operator*() {
            return *get();
        }
        const T* operator->() const {
            return get();
        }
        T* operator->() {
            return get();
        }
    };

    static constexpr std::uint32_t invalidIndex() {
        return ObjectPoolHandle::invalidIndex();
    }
    static ObjectPoolHandle invalidHandle() {
        return ObjectPoolHandle::invalidHandle();
    }

    ObjectPool() = default;
    ~ObjectPool() {
        clear();
    }

    ObjectPool(const ObjectPool&) = delete;
    ObjectPool& operator=(const ObjectPool&) = delete;

    ObjectPool(ObjectPool&&) = delete;
    ObjectPool& operator=(ObjectPool&&) = delete;

    template <typename... Args>
    ObjectPoolHandle emplace(Args&&... args) {
        static_assert(
            std::is_nothrow_move_constructible_v<Slot> || std::is_copy_constructible_v<Slot>,
            "ObjectPool requires safely relocatable slots");

        const std::uint32_t idx = allocateSlot();
        Slot& s = _slots[idx];

        try {
            s.object.emplace(std::forward<Args>(args)...);
        } catch (...) {
            s.freeNext = _freeHead;
            _freeHead = idx;
            throw;
        }

        ++_aliveCount;

        return ObjectPoolHandle{idx, s.generation, this};
    }

    void destroy(ObjectPoolHandle h) {
        if (!valid(h))
            return;

        Slot& s = _slots[h.index];

        s.object.reset();

        ++s.generation;
        s.freeNext = _freeHead;
        _freeHead = h.index;

        --_aliveCount;
    }

    void clear() {
        // destroy all live objects
        for (std::uint32_t i = 0; i < _slots.size(); ++i) {
            Slot& s = _slots[i];
            if (!s.alive())
                continue;
            s.object = Option<T>::none();
            s.generation += 1;
        }

        // rebuild free list
        _freeHead = invalidIndex();
        for (std::uint32_t i = static_cast<std::uint32_t>(_slots.size()); i-- > 0;) {
            _slots[i].freeNext = _freeHead;
            _freeHead = i;
        }

        _aliveCount = 0;
    }

    bool valid(ObjectPoolHandle h) const {
        if (h.owner != this || h.index == invalidIndex())
            return false;
        if (h.index >= _slots.size())
            return false;
        const Slot& s = _slots[h.index];
        return s.alive() && s.generation == h.generation;
    }

    std::size_t size() const {
        return _aliveCount;
    }
    std::size_t capacity() const {
        return _slots.size();
    }

    T& get(ObjectPoolHandle h) {
        if (!valid(h)) {
            Engine.logger.error("invalid handle");
            throw std::out_of_range("Invalid object pool access");
        }

        return _slots[h.index].ref();
    }

    const T& get(ObjectPoolHandle h) const {
        if (!valid(h)) {
            Engine.logger.error("invalid handle");
            throw std::out_of_range("Invalid object pool access");
        }

        return _slots[h.index].ref();
    }

    T* tryGet(ObjectPoolHandle h) {
        if (!valid(h)) {
            Engine.logger.error("invalid handle");
            return nullptr;
        }

        return &_slots[h.index].ref();
    }

    const T* tryGet(ObjectPoolHandle h) const {
        if (!valid(h)) {
            Engine.logger.error("invalid handle");
            return nullptr;
        }

        return &_slots[h.index].ref();
    }

    bool aliveAt(std::uint32_t index) const {
        if (index >= _slots.size())
            return false;
        return _slots[index].alive();
    }

    T& atIndex(std::uint32_t index) {
        if (index >= _slots.size()) {
            Engine.logger.error("invalid index");
            throw std::out_of_range("Invalid object pool access");
        }

        if (!aliveAt(index)) {
            Engine.logger.error("invalid index");
            throw std::out_of_range("Invalid object pool access");
        }

        return _slots[index].ref();
    }

    const T& atIndex(std::uint32_t index) const {
        if (index >= _slots.size()) {
            Engine.logger.error("invalid index");
            throw std::out_of_range("Invalid object pool access");
        }

        if (!aliveAt(index)) {
            Engine.logger.error("invalid index");
            throw std::out_of_range("Invalid object pool access");
        }

        return _slots[index].ref();
    }

    std::uint32_t generationAt(std::uint32_t index) const {
        if (index >= _slots.size()) {
            Engine.logger.error("invalid index");
            return 0;
        }

        return _slots[index].generation;
    }

    ObjectPoolHandle handleAt(std::uint32_t index) {
        if (!aliveAt(index)) {
            Engine.logger.error("invalid index");
            return ObjectPoolHandle::invalidHandle();
        }

        return ObjectPoolHandle{index, _slots[index].generation, this};
    };

    Iterator begin() {
        return Iterator(this, 0);
    }

    Iterator end() {
        return Iterator(this, static_cast<std::uint32_t>(_slots.size()));
    }

    ConstIterator begin() const {
        return ConstIterator(this, 0);
    }

    ConstIterator end() const {
        return ConstIterator(this, static_cast<std::uint32_t>(_slots.size()));
    }

   private:
    struct Slot {
        std::uint32_t generation{1};
        std::uint32_t freeNext{invalidIndex()};

        Option<T> object;

        bool alive() const {
            return object.isSome();
        }

        T& ref() {
            return object.value();
        }

        const T& ref() const {
            return object.value();
        }
    };

    std::vector<Slot> _slots;
    std::uint32_t _freeHead{invalidIndex()};
    std::size_t _aliveCount{0};

    std::uint32_t allocateSlot() {
        if (_freeHead != invalidIndex()) {
            const std::uint32_t idx = _freeHead;
            Slot& s = _slots[idx];
            _freeHead = s.freeNext;
            s.freeNext = invalidIndex();
            // The option remains empty until emplace constructs
            return idx;
        }

        _slots.emplace_back();
        return static_cast<std::uint32_t>(_slots.size() - 1);
    }
};

}  // namespace okay
