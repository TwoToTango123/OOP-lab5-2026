#include "book_tree.h"
#include "book.h"
#include "selection.h"

#include <algorithm>
#include <utility>

struct BookTree::Node {
    std::unique_ptr<Node> right = nullptr;
    std::unique_ptr<Node> left = nullptr;
    std::shared_ptr<Book> book = nullptr;

    Node(const Book& sourse) : book(std::make_shared<Book>(sourse)){};
};

BookTree::BookTree() = default;

BookTree::~BookTree() = default;

BookTree::BookTree(BookTree&& other) : root_(std::move(other.root_)), size_(other.size_) {
    other.size_ = 0;
}

BookTree& BookTree::operator=(BookTree&& other) {
    if (this != &other) {
        root_ = std::move(other.root_);
        size_ = other.size_;
        other.size_ = 0;
    }
    return *this;
}

std::size_t BookTree::size() const{
    return size_;
}

bool BookTree::insertNode(std::unique_ptr<Node>& slot, const Book& book){
    if (slot == nullptr){
        slot = std::make_unique<Node>(book);
        return true;
    } else if (book == *slot->book){
        return false;
    } else if (book < *slot->book){
        return insertNode(slot->left, book);
    } else {
        return insertNode(slot->right, book);
    }
}

bool BookTree::insert(const Book& book) {
    if(insertNode(root_, book)){
        size_++;
        return true;
    }
    return false;
}

std::weak_ptr<Book> BookTree::findNode(const std::unique_ptr<Node>& slot, const Book& key) const {
    if (slot == nullptr){
        return {};
    } else if (key == *slot->book){
        std::weak_ptr<Book> observer = slot->book;
        return observer;
    } else if (key < *slot->book){
        return findNode(slot->left, key);
    } else {
        return findNode(slot->right, key);
    }
}

std::weak_ptr<Book> BookTree::find(const Book& key) const {
    return findNode(root_, key);
} 

std::size_t BookTree::heightOf(const std::unique_ptr<Node>& slot) const {
    if (slot == nullptr) {
        return 0;
    }
    std::size_t left = heightOf(slot->left);
    std::size_t right = heightOf(slot->right);
    return 1 + std::max(left, right);
}

std::size_t BookTree::height() const {
    return heightOf(root_);
}

bool BookTree::removeNode(std::unique_ptr<Node>& slot, const Book& key) {
    if (slot == nullptr) {
        return false;
    }

    if (key < *slot->book) {
        return removeNode(slot->left, key);
    }
    else if (*slot->book < key) { 
        return removeNode(slot->right, key);
    }

    if (!slot->right && !slot->left) {
        slot.reset();
        return true;
    }
    else if (slot->right && slot->left) {
        slot->book = takeMinBook(slot->right);
        return true;
    }
    else if (slot->right && !slot->left) {
        auto child = std::move(slot->right);
        slot = std::move(child);
        return true;
    }
    else {
        auto child = std::move(slot->left);
        slot = std::move(child);
        return true;
    }
}

bool BookTree::remove(const Book& key) {
    if (removeNode(root_, key)){
        size_--;
        return true;
    }
    return false;
}

std::shared_ptr<Book> BookTree::takeMinBook(std::unique_ptr<Node>& slot) {
    if (!slot) {
        return {};
    }
    if (slot->left) {
        return takeMinBook(slot->left);
    }
    else {
        auto target = std::move(slot->book);
        auto child = std::move(slot->right);
        slot = std::move(child);
        return target;
    }
}

void BookTree::collect(const std::unique_ptr<Node>& slot, const Criteria& criteria,
    Selection& result, bool reverse) const {
    if (!slot) {
        return;
    }

    const auto& first = reverse ? slot->right : slot->left;
    const auto& second = reverse ? slot->left : slot->right;

    collect(first, criteria, result, reverse);
    if (criteria.matches(*slot->book)) {
        result.pushBack(slot->book);
    }
    collect(second, criteria, result, reverse);
}

Selection BookTree::select(const Criteria& criteria, bool reverse) const {
    Selection result;
    collect(root_, criteria, result, reverse);
    return result;
}
