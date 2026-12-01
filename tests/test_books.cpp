#include "book.h"
#include "book_tree.h"
#include "criteria.h"
#include "selection.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <initializer_list>
#include <type_traits>
#include <utility>

static BookTree treeWithYears(std::initializer_list<int> years) {
    BookTree tree;
    for (int year : years) {
        EXPECT_TRUE(tree.insert(Book(year)));
    }
    return tree;
}

static void expectYears(const Selection& selection, std::initializer_list<int> years) {
    ASSERT_EQ(selection.size(), years.size());
    std::size_t index = 0;
    for (int year : years) {
        const auto book = selection.at(index).lock();
        ASSERT_TRUE(book) << "index " << index;
        EXPECT_EQ(book->year(), year);
        ++index;
    }
}

class CountingCriteria : public Criteria {
public:
    bool matches(const Book& book) const override {
        ++calls;
        return book.year() % 2 == 0;
    }

    mutable std::size_t calls = 0;
};

TEST(BookTest, ComparesOnlyTheYear) {
    const Book first(2005, "Atlas", "Orlov", 320);
    const Book sameYear(2005, "Novel", "Kim", 170);
    const Book later(2006, "Notes", "Orlov", 220);
    const Book key(2005);

    EXPECT_TRUE(first == sameYear);
    EXPECT_TRUE(first == key);
    EXPECT_FALSE(first < sameYear);
    EXPECT_FALSE(sameYear < first);
    EXPECT_TRUE(first < later);
    EXPECT_FALSE(first == later);
    EXPECT_TRUE(key.title().empty());
    EXPECT_TRUE(key.author().empty());
    EXPECT_EQ(key.pages(), 0);
}

TEST(BookTest, CountsOrdinaryCopyAndMoveConstruction) {
    ASSERT_EQ(Book::live_count(), 0);
    {
        Book original(2005, "Atlas", "Orlov", 320);
        EXPECT_EQ(Book::live_count(), 1);
        const Book copy(original);
        EXPECT_EQ(Book::live_count(), 2);

        const Book moved(std::move(original));
        EXPECT_EQ(Book::live_count(), 3);
        EXPECT_EQ(copy.title(), "Atlas");
        EXPECT_EQ(moved.title(), "Atlas");
        EXPECT_EQ(moved.author(), "Orlov");
        EXPECT_EQ(moved.year(), 2005);
        EXPECT_EQ(moved.pages(), 320);
    }
    EXPECT_EQ(Book::live_count(), 0);
}

TEST(BookTreeTest, RejectsDuplicateYearsAndKeepsTheOriginal) {
    BookTree tree;
    EXPECT_EQ(tree.size(), 0u);
    ASSERT_TRUE(tree.insert(Book(2005, "Original", "Orlov", 320)));
    EXPECT_EQ(tree.size(), 1u);
    ASSERT_TRUE(tree.insert(Book(1999)));
    ASSERT_TRUE(tree.insert(Book(2010)));
    EXPECT_FALSE(tree.insert(Book(2005, "Duplicate", "Kim", 420)));
    EXPECT_EQ(tree.size(), 3u);
    expectYears(tree.select(AllBooksCriteria{}), {1999, 2005, 2010});

    const auto stored = tree.find(Book(2005)).lock();
    ASSERT_TRUE(stored);
    EXPECT_EQ(stored->title(), "Original");
}

TEST(BookTreeTest, FindsTheStoredBookUsingOnlyItsYear) {
    BookTree tree;
    ASSERT_TRUE(tree.insert(Book(2005)));
    ASSERT_TRUE(tree.insert(Book(1999, "Atlas", "Orlov", 320)));
    ASSERT_TRUE(tree.insert(Book(2010)));

    const BookTree& view = tree;
    const auto book = view.find(Book(1999)).lock();
    ASSERT_TRUE(book);
    EXPECT_EQ(book->title(), "Atlas");
    EXPECT_EQ(book->author(), "Orlov");
    EXPECT_EQ(book->pages(), 320);
}

TEST(BookTreeTest, SearchForMissingYearReturnsAnEmptyReference) {
    const BookTree empty;
    EXPECT_FALSE(empty.find(Book(2005)).lock());

    const BookTree tree = treeWithYears({2005, 1999, 2010});
    EXPECT_FALSE(tree.find(Book(2004)).lock());
}

TEST(BookTreeTest, HeightCountsNodesOnTheLongestPath) {
    BookTree tree;
    EXPECT_EQ(tree.height(), 0u);
    ASSERT_TRUE(tree.insert(Book(2005)));
    EXPECT_EQ(tree.height(), 1u);
    ASSERT_TRUE(tree.insert(Book(1999)));
    ASSERT_TRUE(tree.insert(Book(2010)));
    EXPECT_EQ(tree.height(), 2u);
    ASSERT_TRUE(tree.insert(Book(2001)));
    EXPECT_EQ(tree.height(), 3u);
    ASSERT_TRUE(tree.insert(Book(2003)));
    EXPECT_EQ(tree.height(), 4u);
}

TEST(BookTreeTest, TraversesInBothDirections) {
    const BookTree tree = treeWithYears({2005, 1999, 2010, 2001, 2007});
    const AllBooksCriteria all;
    expectYears(tree.select(all), {1999, 2001, 2005, 2007, 2010});
    expectYears(tree.select(all, true), {2010, 2007, 2005, 2001, 1999});
}

TEST(BookTreeTest, RemovesALeaf) {
    BookTree tree = treeWithYears({2005, 1999, 2010});
    const auto removed = tree.find(Book(1999));
    ASSERT_TRUE(tree.remove(Book(1999)));
    EXPECT_EQ(tree.size(), 2u);
    EXPECT_TRUE(removed.expired());
    EXPECT_FALSE(tree.find(Book(1999)).lock());
    expectYears(tree.select(AllBooksCriteria{}), {2005, 2010});
}

TEST(BookTreeTest, PromotesAnOnlyChildInEitherDirection) {
    for (int childYear : {1999, 2001}) {
        BookTree tree = treeWithYears({2005, 2000, 2010, childYear});
        const auto child = tree.find(Book(childYear));
        ASSERT_TRUE(tree.remove(Book(2000)));
        EXPECT_EQ(tree.size(), 3u);
        EXPECT_FALSE(tree.find(Book(2000)).lock());
        const auto stored = tree.find(Book(childYear)).lock();
        ASSERT_TRUE(stored);
        EXPECT_EQ(stored, child.lock());
        expectYears(tree.select(AllBooksCriteria{}), {childYear, 2005, 2010});
    }
}

TEST(BookTreeTest, RemovesANodeWithTwoChildrenAndPreservesSuccessor) {
    BookTree tree = treeWithYears({2005, 1999, 2015, 2009, 2011, 2020});
    const auto removed = tree.find(Book(2005));
    const auto successor = tree.find(Book(2009));
    const auto successorChild = tree.find(Book(2011));

    ASSERT_TRUE(tree.remove(Book(2005)));
    EXPECT_EQ(tree.size(), 5u);
    EXPECT_TRUE(removed.expired());
    EXPECT_FALSE(tree.find(Book(2005)).lock());
    EXPECT_FALSE(successor.expired());
    EXPECT_FALSE(successorChild.expired());
    EXPECT_EQ(tree.find(Book(2009)).lock(), successor.lock());
    EXPECT_EQ(tree.find(Book(2011)).lock(), successorChild.lock());
    expectYears(tree.select(AllBooksCriteria{}), {1999, 2009, 2011, 2015, 2020});
}

TEST(BookTreeTest, RemovingMissingKeyKeepsSizeAndOrder) {
    BookTree tree = treeWithYears({2005, 1999, 2010});
    EXPECT_FALSE(tree.remove(Book(2000)));
    EXPECT_EQ(tree.size(), 3u);
    expectYears(tree.select(AllBooksCriteria{}), {1999, 2005, 2010});
}

TEST(BookTreeTest, MoveTransfersTheRootAndEmptiesTheSource) {
    static_assert(!std::is_copy_constructible_v<BookTree>);
    static_assert(!std::is_copy_assignable_v<BookTree>);

    BookTree source = treeWithYears({2005, 1999});
    const auto first = source.find(Book(1999));
    BookTree moved(std::move(source));
    EXPECT_EQ(source.size(), 0u);
    EXPECT_EQ(source.height(), 0u);

    BookTree destination = treeWithYears({2030});
    const auto replaced = destination.find(Book(2030));
    destination = std::move(moved);
    EXPECT_EQ(moved.size(), 0u);
    EXPECT_EQ(moved.height(), 0u);
    EXPECT_TRUE(replaced.expired());
    EXPECT_FALSE(first.expired());
    EXPECT_EQ(first.lock(), destination.find(Book(1999)).lock());
    expectYears(destination.select(AllBooksCriteria{}), {1999, 2005});
}

TEST(BookTreeTest, ReleasesOneBookOnRemovalAndAllBooksOnDestruction) {
    ASSERT_EQ(Book::live_count(), 0);
    Selection remembered;
    {
        BookTree tree = treeWithYears({2005, 1999, 2010});
        remembered = tree.select(AllBooksCriteria{});
        ASSERT_EQ(Book::live_count(), 3);
        ASSERT_TRUE(tree.remove(Book(2005)));
        EXPECT_EQ(Book::live_count(), 2);
    }
    EXPECT_EQ(Book::live_count(), 0);
    ASSERT_EQ(remembered.size(), 3u);
    for (std::size_t index = 0; index < remembered.size(); ++index) {
        EXPECT_TRUE(remembered.at(index).expired());
    }
}

TEST(CriteriaTest, AppliesYearAndPageBoundariesInBothDirections) {
    BookTree tree;
    ASSERT_TRUE(tree.insert(Book(2005, "Short", "Kim", 299)));
    ASSERT_TRUE(tree.insert(Book(2010, "Upper", "Orlov", 420)));
    ASSERT_TRUE(tree.insert(Book(1999, "Before", "Kim", 420)));
    ASSERT_TRUE(tree.insert(Book(2008, "Inside", "Orlov", 350)));
    ASSERT_TRUE(tree.insert(Book(2000, "Lower", "Kim", 300)));

    const YearAndPagesCriteria range(2000, 2010, 300);
    const Selection selected = tree.select(range);
    expectYears(selected, {2000, 2008});
    const auto lower = selected.at(0).lock();
    ASSERT_TRUE(lower);
    EXPECT_EQ(lower->title(), "Lower");
    EXPECT_EQ(lower->pages(), 300);
    expectYears(tree.select(range, true), {2008, 2000});
    expectYears(tree.select(AllBooksCriteria{}), {1999, 2000, 2005, 2008, 2010});
}

TEST(CriteriaTest, ProducesAnEmptySelectionWithoutMatches) {
    const BookTree empty;
    EXPECT_TRUE(empty.select(AllBooksCriteria{}).empty());

    const BookTree tree = treeWithYears({2005, 1999, 2010});
    const Selection result = tree.select(YearAndPagesCriteria(2020, 2030, 300));
    EXPECT_TRUE(result.empty());
    EXPECT_EQ(result.size(), 0u);
    EXPECT_FALSE(result.at(0).lock());
}

TEST(CriteriaTest, ChecksEachBookOnceAndLeavesTheTreeUnchanged) {
    const BookTree tree = treeWithYears({2005, 2000, 2010, 2001, 2008});
    const auto size = tree.size();
    const auto height = tree.height();
    const AllBooksCriteria all;
    expectYears(tree.select(all), {2000, 2001, 2005, 2008, 2010});

    const CountingCriteria evenYears;
    expectYears(tree.select(evenYears), {2000, 2008, 2010});
    EXPECT_EQ(evenYears.calls, size);
    EXPECT_EQ(tree.size(), size);
    EXPECT_EQ(tree.height(), height);
    expectYears(tree.select(all), {2000, 2001, 2005, 2008, 2010});
}

TEST(SelectionTest, DoublesCapacityAndChecksIndices) {
    Selection selection;
    EXPECT_TRUE(selection.empty());
    EXPECT_EQ(selection.capacity(), 0u);
    EXPECT_FALSE(selection.at(0).lock());

    const BookTree tree = treeWithYears({2001, 2002, 2003, 2004, 2005});
    const std::size_t capacities[] = {1, 2, 4, 4, 8};
    for (int year = 2001; year <= 2005; ++year) {
        selection.pushBack(tree.find(Book(year)));
        EXPECT_EQ(selection.capacity(), capacities[year - 2001]);
    }
    expectYears(selection, {2001, 2002, 2003, 2004, 2005});
    EXPECT_FALSE(selection.at(selection.size()).lock());
}

TEST(SelectionTest, CopiesHaveIndependentArraysAndObserveTheSameBooks) {
    BookTree tree = treeWithYears({2002, 2000, 2001, 2003, 2004});
    Selection original = tree.select(YearAndPagesCriteria(2000, 2003, 0));
    Selection copy(original);
    Selection assigned = tree.select(AllBooksCriteria{});
    assigned = original;

    copy.pushBack(tree.find(Book(2003)));
    expectYears(original, {2000, 2001, 2002});
    original.pushBack(tree.find(Book(2004)));
    expectYears(copy, {2000, 2001, 2002, 2003});
    expectYears(original, {2000, 2001, 2002, 2004});
    expectYears(assigned, {2000, 2001, 2002});
    EXPECT_EQ(copy.at(1).lock(), original.at(1).lock());

    ASSERT_TRUE(tree.remove(Book(2001)));
    EXPECT_EQ(original.size(), 4u);
    EXPECT_EQ(copy.size(), 4u);
    EXPECT_EQ(assigned.size(), 3u);
    EXPECT_TRUE(original.at(1).expired());
    EXPECT_TRUE(copy.at(1).expired());
    EXPECT_TRUE(assigned.at(1).expired());
}

TEST(SelectionTest, MoveTransfersEntriesAndSourceCanBeReused) {
    const BookTree tree = treeWithYears({2002, 2001, 2003});
    Selection source = tree.select(AllBooksCriteria{});
    Selection moved(std::move(source));
    EXPECT_TRUE(source.empty());
    EXPECT_EQ(source.capacity(), 0u);
    expectYears(moved, {2001, 2002, 2003});

    source.pushBack(tree.find(Book(2003)));
    expectYears(source, {2003});
    Selection destination = tree.select(AllBooksCriteria{}, true);
    destination = std::move(moved);
    EXPECT_TRUE(moved.empty());
    EXPECT_EQ(moved.capacity(), 0u);
    EXPECT_EQ(destination.capacity(), 4u);
    expectYears(destination, {2001, 2002, 2003});
}

TEST(SelectionTest, RemovedEntryExpiresWhenTheLastOwnerIsReleased) {
    BookTree tree = treeWithYears({2002, 2001, 2003});
    const Selection selected = tree.select(AllBooksCriteria{});
    auto held = selected.at(1).lock();
    ASSERT_TRUE(held);

    ASSERT_TRUE(tree.remove(Book(2002)));
    EXPECT_EQ(selected.size(), 3u);
    EXPECT_FALSE(selected.at(1).expired());
    held.reset();

    EXPECT_TRUE(selected.at(1).expired());
    EXPECT_FALSE(selected.at(0).expired());
    EXPECT_FALSE(selected.at(2).expired());
    EXPECT_EQ(selected.size(), 3u);
}
