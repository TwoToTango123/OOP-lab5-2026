#include "selection.h"

#include <utility>
#include <memory>

Selection::Selection(const Selection& other) : size_(other.size_), capacity_(other.capacity_) {
    if (capacity_ > 0) {
        auto newData = std::make_unique<std::weak_ptr<Book>[]>(capacity_);
        for (std::size_t i = 0; i < size_; i++) {
            newData[i] = other.data_[i];
        }
        data_ = std::move(newData);
    }
}

Selection& Selection::operator=(const Selection& other) {
    if (this != &other) {
        Selection copy(other);
        data_ = std::move(copy.data_);
        size_ = copy.size_;
        capacity_ = copy.capacity_;
    }
    return *this;
}

Selection::Selection(Selection&& other)
    : data_(std::move(other.data_)), size_(other.size_), capacity_(other.capacity_) {
    other.size_ = 0;
    other.capacity_ = 0;
}

Selection& Selection::operator=(Selection&& other) {
    if (this != &other) {
        data_ = std::move(other.data_);
        size_ = other.size_;
        capacity_ = other.capacity_;
        other.size_ = 0;
        other.capacity_ = 0;
    }
    return *this;
}

std::size_t Selection::size() const {
    return size_;
}

std::size_t Selection::capacity() const {
    return capacity_;
}

bool Selection::empty() const {
    if (size() > 0) {
        return false;
    }
    return true;
}

std::weak_ptr<Book> Selection::at(std::size_t index) const {
    if (index >= size_) {
        return {};
    }
    return data_[index];
} 

void Selection::pushBack(const std::weak_ptr<Book>& book) {
    if (size_ == capacity_) {
        const std::size_t newCapacity = capacity_ == 0 ? 1 : capacity_ * 2;
        auto newData = std::make_unique<std::weak_ptr<Book>[]>(newCapacity);
        for (std::size_t i = 0; i < size_; i++) {
            newData[i] = data_[i];
        }
        data_ = std::move(newData);
        capacity_ = newCapacity; 
    }
    data_[size_] = book;
    size_++;
}
