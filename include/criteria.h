#pragma once

#include "book.h"

class Criteria {
    public:
        virtual ~Criteria() = default;
        virtual bool matches(const Book& book) const = 0;
};

class YearAndPagesCriteria : public Criteria {
    public:
        YearAndPagesCriteria(int lo, int hi, int minPages);
        bool matches(const Book& book) const override;
    private:
        int lo_;
        int hi_;
        int minPages_;
};

class AllBooksCriteria : public Criteria {
    public:
        AllBooksCriteria() = default;
        bool matches(const Book& book) const override;
        
};