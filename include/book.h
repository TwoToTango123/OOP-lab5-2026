#pragma once

#include <string>

class Book {
    public:
        int year() const;
        std::string title() const;
        std::string author() const;
        int pages() const;

        Book(int year, std::string title = "", std::string author = "", int pages = 0);
        Book(const Book& other);
        Book(Book&& other);
        ~Book();
        bool operator<(const Book& other) const;
        bool operator==(const Book& other) const;
        
        static int live_count();
    private:
        int year_;
        std::string title_;
        std::string author_;
        int pages_;
        static int live_count_;
};