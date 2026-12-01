#pragma once

#include "criteria.h"
#include "selection.h"

#include <memory>
#include <cstddef>

class Book;

class BookTree {
    public:
        BookTree();
        ~BookTree();
        BookTree(BookTree&& other);
        BookTree& operator=(BookTree&& other);
        std::size_t size() const;
        bool insert(const Book& book);
        std::weak_ptr<Book> find(const Book& key) const;
        std::size_t height() const;
        bool remove(const Book& key);
        Selection select(const Criteria& criteria, bool reverse = false) const;
    private:
        struct Node;
        bool insertNode(std::unique_ptr<Node>& slot, const Book& book);
        std::weak_ptr<Book> findNode(const std::unique_ptr<Node>& slot, const Book& key) const;
        std::unique_ptr<Node> root_;
        std::size_t size_ = 0;
        std::size_t heightOf(const std::unique_ptr<Node>& slot) const;
        bool removeNode(std::unique_ptr<Node>& slot, const Book& key);
        std::shared_ptr<Book> takeMinBook(std::unique_ptr<Node>& slot);
        void collect(const std::unique_ptr<Node>& slot, const Criteria& criteria,
            Selection& result, bool reverse) const;
};