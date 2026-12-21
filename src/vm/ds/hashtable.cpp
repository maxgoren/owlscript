#include "hashtable.hpp"
#include "../stackitem.hpp"
#include "../../util/stringhash.hpp"

HTItem::HTItem(StackItem& k, StackItem& v) : key(k), item(v), next(nullptr) { }
HTItem::HTItem(StackItem& si) : key(si), item(si), next(nullptr) { }
HTItem::HTItem() : item(StackItem()), next(nullptr) { }
bool HTItem::empty() {
    return item.type == NIL;
}

bool HTItem::equals(StackItem& item) {
    return key.equals(item);
}

const StackItem& HTItem::getKey() const {
    return key;
}


StackItem& HTItem::get() {
    return item;
}

void HTItem::setNext(HTItem* n) {
    next = n;
}

void HTItem::setItem(StackItem& i) {
    item = i;
}

HTItem* HTItem::getNext() {
    return next;
}

HTItem& HashTableIterator::get() { 
    return *pos; 
}

void HashTable::init(int sz) {
    inshead = nullptr;
    instail = nullptr;
    n = 0;
    maxN = sz;
    data = new HTItem[maxN];
}

HashTable::HashTable(int tableSize) {
    init(tableSize);
}
HashTable::HashTable(const HashTable& ht) {
    init(ht.maxN);
    for (auto it = ht.inshead; it != nullptr; it = it->getNext()) {
        insert(it->get());
    }
}

HashTable::~HashTable() { 
    delete [] data;
}

HashTable& HashTable::operator=(const HashTable& ht) {
    if (this == &ht) 
        return *this;

    delete [] data;
    init(ht.maxN);
    for (auto it = ht.inshead; it != nullptr; it = it->getNext()) {
        insert(it->get());
    }
    return *this;
}

void swap(HashTable& lhs, HashTable& rhs) {
    using std::swap;
    swap(lhs.n, rhs.n);
    swap(lhs.maxN, rhs.maxN);
    swap(lhs.data, rhs.data);
    swap(lhs.inshead, rhs.inshead);
    swap(lhs.instail, rhs.instail);
}

bool HashTable::empty() { 
    return n == 0;
}
int HashTable::size() { 
    return n;
}

void HashTable::grow() {
    HashTable tmp(2*maxN);
    for (auto it = inshead; it != nullptr; it = it->getNext()) {
        tmp.insert(const_cast<StackItem&>(it->getKey()), it->get());
    }
    swap(tmp, *this);
}

void HashTable::insert(StackItem& item) { 
    if (double(n)/double(maxN) > 0.65) {
        grow();
    }
    int idx = stringhash(item.toString(), maxN);
    while (!data[idx].empty()) idx = (idx+1) % maxN;
    data[idx] = item;
    n++;
    if (inshead == nullptr) {
        inshead = &data[idx];
    } else {
        instail->setNext(&data[idx]);
    }
    instail = &data[idx];
}

void HashTable::insert(StackItem& key, StackItem& item) { 
    if (double(n)/double(maxN) > 0.65) {
        grow();
    }
    int idx = stringhash(key.toString(), maxN);
    while (!data[idx].empty() && !data[idx].equals(key)) idx = (idx+1) % maxN;
    if (data[idx].empty()) {
        data[idx] = HTItem(key, item);
        n++;
        if (inshead == nullptr) {
            inshead = &data[idx];
        } else {
            instail->setNext(&data[idx]);
        }
        instail = &data[idx];
    } else {
        data[idx].setItem(item);
    }
}

HashTableIterator HashTable::find(StackItem item) { 
    int idx = stringhash(item.toString(), maxN);
    while (!data[idx].empty() && !data[idx].equals(item)) idx = (idx+1) % maxN;
    return HashTableIterator(&data[idx]);
}
void HashTable::erase(StackItem item) { 
    int idx = stringhash(item.toString(), maxN);
    while (!data[idx].empty() && !data[idx].equals(item)) idx = (idx+1) % maxN;
    if (data[idx].get().equals(item)) {
        auto it = inshead;
        while (it->getNext() != nullptr) {
            if (it->getNext()->get().equals(item)) {
                it->setNext(data[idx].getNext());
                break;
            }
            it = it->getNext();
        }
        data[idx].get().type = NIL;
        n--;
    }
}
HashTableIterator HashTable::iter() { 
    return HashTableIterator(inshead);
}