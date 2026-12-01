#include "book.h"
#include "book_tree.h"
#include "criteria.h"
#include "selection.h"

#include <cstddef>
#include <iostream>

static void printSelection(const Selection& selection) {
    std::cout << selection.size() << '\n';
    for (std::size_t index = 0; index < selection.size(); ++index) {
        if (const auto book = selection.at(index).lock()) {
            std::cout << book->title() << ' ' << book->author() << ' '
                      << book->year() << ' ' << book->pages() << '\n';
        } else {
            std::cout << "[книга удалена]\n";
        }
    }
}

int main() {
    BookTree tree;
    tree.insert(Book(2005, "Навигатор", "Орлов", 350));
    tree.insert(Book(1998, "Парус", "Волков", 420));
    tree.insert(Book(2010, "Маяк", "Иванова", 360));
    tree.insert(Book(2000, "Архив", "Соколова", 300));
    tree.insert(Book(2009, "Горизонт", "Лебедев", 420));
    tree.insert(Book(2008, "Эскиз", "Ким", 299));

    std::cout << "Симметричный обход\n";
    printSelection(tree.select(AllBooksCriteria{}));

    const YearAndPagesCriteria criteria(2000, 2010, 300);
    const Selection selected = tree.select(criteria);
    std::cout << "\nВыборка по году [2000, 2010) и числу страниц от 300\n";
    printSelection(selected);

    const int removedYear = 2005;
    if (!tree.remove(Book(removedYear))) {
        std::cerr << "Книга за " << removedYear << " год не найдена\n";
        return 1;
    }

    std::cout << "\nТа же выборка после удаления книги за " << removedYear << " год\n";
    printSelection(selected);
}
