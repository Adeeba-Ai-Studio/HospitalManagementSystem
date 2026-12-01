#ifndef DSA_H
#define DSA_H

#include <stdexcept>
#include <utility>

/**
 * @file DSA.h
 * @brief Custom Dynamic Array implementation using raw pointers and manual heap memory.
 *
 * Demonstrates:
 *  - Dynamic memory allocation (new[] / delete[])
 *  - Rule of Five (destructor, copy constructor, copy assignment, move constructor, move assignment)
 *  - Amortized O(1) pushBack with capacity doubling
 *  - O(1) indexed random access (required by Binary Search)
 */
template <typename T>
class DynamicArray {
private:
    T* data_;
    int size_;
    int capacity_;

    void ensureCapacity(int minCapacity) {
        if (capacity_ >= minCapacity) return;
        int newCap = (capacity_ == 0) ? 8 : capacity_ * 2;
        while (newCap < minCapacity) newCap *= 2;

        T* newData = new T[newCap];
        for (int i = 0; i < size_; ++i) {
            newData[i] = std::move(data_[i]);
        }
        delete[] data_;
        data_ = newData;
        capacity_ = newCap;
    }

public:
    DynamicArray() : data_(nullptr), size_(0), capacity_(0) {}

    explicit DynamicArray(int initialCapacity)
        : data_(initialCapacity > 0 ? new T[initialCapacity] : nullptr),
          size_(0),
          capacity_(initialCapacity > 0 ? initialCapacity : 0) {}

    ~DynamicArray() {
        delete[] data_;
        data_ = nullptr;
        size_ = 0;
        capacity_ = 0;
    }

    DynamicArray(const DynamicArray& other)
        : data_(other.capacity_ > 0 ? new T[other.capacity_] : nullptr),
          size_(other.size_),
          capacity_(other.capacity_) {
        for (int i = 0; i < size_; ++i) {
            data_[i] = other.data_[i];
        }
    }

    DynamicArray& operator=(const DynamicArray& other) {
        if (this == &other) return *this;
        T* newData = other.capacity_ > 0 ? new T[other.capacity_] : nullptr;
        for (int i = 0; i < other.size_; ++i) {
            newData[i] = other.data_[i];
        }
        delete[] data_;
        data_ = newData;
        size_ = other.size_;
        capacity_ = other.capacity_;
        return *this;
    }

    DynamicArray(DynamicArray&& other) noexcept
        : data_(other.data_), size_(other.size_), capacity_(other.capacity_) {
        other.data_ = nullptr;
        other.size_ = 0;
        other.capacity_ = 0;
    }

    DynamicArray& operator=(DynamicArray&& other) noexcept {
        if (this == &other) return *this;
        delete[] data_;
        data_ = other.data_;
        size_ = other.size_;
        capacity_ = other.capacity_;
        other.data_ = nullptr;
        other.size_ = 0;
        other.capacity_ = 0;
        return *this;
    }

    void pushBack(const T& item) {
        ensureCapacity(size_ + 1);
        data_[size_++] = item;
    }

    void removeAt(int index) {
        if (index < 0 || index >= size_) {
            throw std::out_of_range("DynamicArray::removeAt index out of range");
        }
        for (int i = index; i < size_ - 1; ++i) {
            data_[i] = std::move(data_[i + 1]);
        }
        --size_;
    }

    void clear() {
        size_ = 0;
    }

    int size() const { return size_; }
    int capacity() const { return capacity_; }
    bool empty() const { return size_ == 0; }

    T& operator[](int index) {
        if (index < 0 || index >= size_) {
            throw std::out_of_range("DynamicArray index out of range");
        }
        return data_[index];
    }

    const T& operator[](int index) const {
        if (index < 0 || index >= size_) {
            throw std::out_of_range("DynamicArray index out of range");
        }
        return data_[index];
    }
};

#endif // DSA_H
