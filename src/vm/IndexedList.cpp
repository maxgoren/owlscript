#include "IndexedList.hpp"


StackItem& IdxListIterator::operator*() {
    return (*list)[idx];
}

void freeList(IndexedList* list) {
    if (list != nullptr) {
        delete list;
    }
}
