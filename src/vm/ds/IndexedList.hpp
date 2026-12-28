#ifndef IndexedList_hpp
#define IndexedList_hpp
#include "../stackitem.hpp" 
#include "../../util/console_log.hpp"

class IndexedList;

class IdxListIterator {
    private:
        IndexedList* list;
        int idx;
    public:
        IdxListIterator(IndexedList* p, int indx):  list(p), idx(indx) { }
        IdxListIterator(const IndexedList* p, int indx) : idx(indx) { list = const_cast<IndexedList*>(p); }
        StackItem& operator*();
        IdxListIterator operator++() {
            idx++;
            return *this;
        }
        IdxListIterator operator++(int) {
            return ++*this;
        }
        bool operator==(const IdxListIterator& oit) const {
            return idx == oit.idx;
        }
        bool operator!=(const IdxListIterator& oit) const {
            return !(*this==oit);
        }
};

class IndexedList {
    private:
        StackItem* data;
        int maxN;
        int fp;
        int bp;
        int count;
        void grow() {
            int nextsize = 2*maxN;
            auto tmp = data;
            data = new StackItem[nextsize];
            for (int i = 0, j = fp; i < maxN; i++) {
                data[i+1] = tmp[(j+i)&(maxN-1)];
            }
            delete [] tmp;
            maxN *= 2;
            fp = 1;
            bp = count+1;
        }
        int getIndex(int index) const {
            return (fp+index) & (maxN-1);
        }
        void init() {
            maxN = 8; //must always be power of 2.
            data = new StackItem[maxN];
            bp = 1;
            fp = 1;
            count = 0;
        }
    public:
        IndexedList() {
            init();
        }
        IndexedList(const IndexedList& ol) {
            init();
            for (auto& m : ol) {
                push_back(m);
            }
        }
        IndexedList& operator=(const IndexedList& ol) {
            if (this != &ol) {
                delete [] data;
                init();
                for (auto & m : ol) {
                    push_back(m);
                }
            }
            return *this;
        }
        ~IndexedList() {
            delete [] data;
        }
        int size() {
            return count;
        }
        bool empty() {
            return count == 0;
        }
        StackItem& front() {
            return data[getIndex(0)];
        }
        StackItem& back() {
            return data[getIndex(count-1)];
        }
        StackItem pop_front() {
            if (count == 0) {
                display_err("Error: list is empty.");
                return StackItem();
            }
            auto ret = data[fp++];
            if (fp >= maxN) fp = 0;
            count--;
            return ret;
        }
        StackItem pop_back() {
            if (bp == 0) bp = maxN;
            count--;
            return data[++bp];
        }
        void push_front(StackItem item) {
            if (count == maxN) grow();
            if (fp <= 0) fp = maxN;
            data[--fp] = item;
            count++;
        }
        void push_back(StackItem item) {
            if (count == maxN) grow();
            data[bp++] = item;
            if (bp >= maxN)
                bp = 0;
            count++;
        }
        StackItem& at(int index) const {
            return data[getIndex(index)];
        }
        StackItem& operator[](int index) {
            return data[getIndex(index)];
        }
        IdxListIterator begin() {
            return IdxListIterator(this, 0);
        }
        IdxListIterator end() {
            return IdxListIterator(this, count);
        }
        const IdxListIterator begin() const {
            return IdxListIterator(this, 0);
        }
        const IdxListIterator end() const {
            return IdxListIterator(this, count);
        }
};

void freeList(IndexedList* list);

#endif