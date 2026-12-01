#include "book.h"

#include <string>
#include <utility>

Book::Book(int year, std::string title, std::string author, int pages)
    : year_(year), title_(title), author_(author), pages_(pages) {
    live_count_++;
}

Book::Book(const Book& other)
    : year_(other.year_), title_(other.title_), author_(other.author_), pages_(other.pages_){
    live_count_++;
}

Book::Book(Book&& other) 
    : year_(other.year_), title_(std::move(other.title_)), author_(std::move(other.author_)), pages_(other.pages_){
    live_count_++;
}
Book::~Book(){
    live_count_--;
}

std::string Book::title() const {
    return title_;
}

std::string Book::author() const {
    return author_;
}

int Book::year() const {
    return year_;
}

int Book::pages() const {
    return pages_;
}

bool Book::operator<(const Book& other) const {
    if (year_ < other.year()){
        return true;
    }
    return false;
}

bool Book::operator==(const Book& other) const {
    if (!(*this < other) && !(other < *this)){
        return true;
    }
    return false;
}

int Book::live_count_ = 0;

int Book::live_count(){
    return live_count_;
}