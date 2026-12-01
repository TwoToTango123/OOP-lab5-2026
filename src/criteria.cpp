#include "criteria.h"

YearAndPagesCriteria::YearAndPagesCriteria(int lo, int hi, int minPages)
    : lo_(lo), hi_(hi), minPages_(minPages){}

bool YearAndPagesCriteria::matches(const Book& book) const {
    if (book.year() >= lo_ && book.year() < hi_ && book.pages() >= minPages_){
        return true;
    }
    return false;
}

bool AllBooksCriteria::matches(const Book&) const {
    return true;
}