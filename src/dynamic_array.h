// dynamic_array.h — шаблон динамического массива с ручным управлением памятью (new[] / delete[])
#pragma once
#include <cstddef>
#include <stdexcept>
#include <string>
#include <utility>

namespace salon {

template <typename T>
class DynamicArray {
public:
    DynamicArray() : data_(nullptr), size_(0), capacity_(0) {}
    explicit DynamicArray(std::size_t capacity) : data_(nullptr), size_(0), capacity_(0) { reserve(capacity); }

    // конструктор копирования: глубокая копия элементов
    DynamicArray(const DynamicArray& other) : data_(nullptr), size_(0), capacity_(0) {
        reserve(other.size_);
        for (std::size_t i = 0; i < other.size_; ++i) data_[i] = other.data_[i];
        size_ = other.size_;
    }

    // конструктор перемещения: забирает память у временного объекта
    DynamicArray(DynamicArray&& other) noexcept
        : data_(other.data_), size_(other.size_), capacity_(other.capacity_) {
        other.data_ = nullptr;
        other.size_ = other.capacity_ = 0;
    }

    // оператор присваивания (копированием и перемещением) через обмен содержимым
    DynamicArray& operator=(DynamicArray other) noexcept {
        swap(other);
        return *this;
    }

    ~DynamicArray() { delete[] data_; }

    void push_back(const T& value) {
        if (size_ == capacity_) reserve(capacity_ == 0 ? 4 : capacity_ * 2);
        data_[size_++] = value;
    }

    void removeAt(std::size_t index) {
        checkIndex(index);
        for (std::size_t i = index + 1; i < size_; ++i) data_[i - 1] = std::move(data_[i]);
        --size_;
    }

    void clear() { size_ = 0; }

    // перегрузка оператора индексирования: для изменяемого и константного массива
    T& operator[](std::size_t index) {
        checkIndex(index);
        return data_[index];
    }
    const T& operator[](std::size_t index) const {
        checkIndex(index);
        return data_[index];
    }

    std::size_t size() const { return size_; }
    std::size_t capacity() const { return capacity_; }
    bool empty() const { return size_ == 0; }

    // итераторы-указатели позволяют использовать цикл for по диапазону и алгоритмы STL
    T* begin() { return data_; }
    T* end() { return data_ + size_; }
    const T* begin() const { return data_; }
    const T* end() const { return data_ + size_; }

    void swap(DynamicArray& other) noexcept {
        std::swap(data_, other.data_);
        std::swap(size_, other.size_);
        std::swap(capacity_, other.capacity_);
    }

private:
    void reserve(std::size_t newCapacity) {
        if (newCapacity <= capacity_) return;
        T* fresh = new T[newCapacity];                       // динамическое выделение памяти
        for (std::size_t i = 0; i < size_; ++i) fresh[i] = std::move(data_[i]);
        delete[] data_;                                      // освобождение старого блока
        data_ = fresh;
        capacity_ = newCapacity;
    }

    void checkIndex(std::size_t index) const {
        if (index >= size_) {
            throw std::out_of_range("DynamicArray: индекс " + std::to_string(index) + " вне диапазона");
        }
    }

    T* data_;
    std::size_t size_;
    std::size_t capacity_;
};

}  // namespace salon
