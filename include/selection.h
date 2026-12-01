#pragma once

#include "book.h"

#include <memory>
#include <cstddef>

class Selection {
    public:
        Selection() = default;
        Selection(const Selection& other);
        Selection& operator=(const Selection& other);
        Selection(Selection&& other);
        Selection& operator=(Selection&& other);
        ~Selection() = default;
        std::size_t size() const;
        std::size_t capacity() const;
        bool empty() const;
        std::weak_ptr<Book> at(std::size_t index) const;
        void pushBack(const std::weak_ptr<Book>& book);
    private:
        std::unique_ptr<std::weak_ptr<Book>[]> data_;
        std::size_t size_ = 0;
        std::size_t capacity_ = 0;
};