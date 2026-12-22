#include "hashtable.hpp"
#include "../stackitem.hpp"
#include "../../util/stringhash.hpp"

HTItem::HTItem(StackItem& k, StackItem& v) : key(k), item(v), next(nullptr) { }
HTItem::HTItem(StackItem& si) : key(si), item(si), next(nullptr) { }
HTItem::HTItem() : item(StackItem()), next(nullptr) { }
bool HTItem::empty() {
    return item.type == NIL;
}

void HTItem::clear() {
    key = StackItem();
    item = StackItem();
    if (prev != nullptr && next != nullptr) {
        next->prev = prev;
        prev->next = next;
        next = this;
        prev = this;
    }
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

void HTItem::setPrev(HTItem* n) {
    prev = n;
}

void HTItem::setItem(StackItem& i) {
    item = i;
}

HTItem* HTItem::getNext() {
    return next;
}

HTItem* HTItem::getPrev() {
    return prev;
}

HTItem& HashTableIterator::get() { 
    return *pos; 
}

HTItem& HashTableIterator::operator*() {
    return *pos;
}

void HashTable::init(int sz) {
    n = 0;
    maxN = sz;
    data = new HTItem[maxN];
    inshead = new HTItem();
    instail = new HTItem();
    instail->setNext(instail);
    inshead->setPrev(inshead);
    inshead->setNext(instail);
    instail->setPrev(inshead);
}

HashTable::HashTable(int tableSize) {
    init(tableSize);
}
HashTable::HashTable(const HashTable& ht) {
    init(ht.maxN);
    HashTableIterator it = (const_cast<HashTable&>(ht)).iter();
    while (!it.done()) {
        StackItem key = it.get().getKey();
        StackItem val = it.get().get();
        insert(key, val);
        it.next();
    }
}

HashTable::~HashTable() { 
    cout<<"Adios from "<<maxN<<endl;
    delete [] data;
    delete inshead;
    delete instail;
}

HashTable& HashTable::operator=(const HashTable& ht) {
    if (this == &ht) 
        return *this;
    cout<<"assignment operator."<<endl;
    delete [] data;
    delete inshead;
    delete instail;
    init(ht.maxN);
    HashTableIterator it = (const_cast<HashTable&>(ht)).iter();
    while (!it.done()) {
        StackItem key = it.get().getKey();
        StackItem val = it.get().get();
        insert(key, val);
        it.next();
    }
    return *this;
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
        StackItem key = it->getKey();
        StackItem val = it->get();
        tmp.insert(key, val);
    }
    *this = tmp;
}

void HashTable::insert(StackItem& item) { 
    if (double(n)/double(maxN) > 0.75) {
        grow();
    }
    int idx = stringhash(item.toString(), maxN);
    while (!data[idx].empty()) idx = (idx+1) % maxN;
    data[idx] = item;
    n++;
    data[idx].setPrev(instail->getPrev());
    data[idx].setNext(instail);
    instail->getPrev()->setNext(&data[idx]);
    instail->setPrev(&data[idx]);
}

void HashTable::insert(StackItem& key, StackItem& item) { 
    if (double(n)/double(maxN) > 0.75) {
        grow();
    }
    int idx = stringhash(key.toString(), maxN);
    while (!data[idx].empty() && !data[idx].equals(key)) idx = (idx+1) % maxN;
    if (data[idx].empty()) {
        data[idx] = HTItem(key, item);
        n++;
        data[idx].setPrev(instail->getPrev());
        data[idx].setNext(instail);
        instail->getPrev()->setNext(&data[idx]);
        instail->setPrev(&data[idx]);
    } else {
        data[idx].setItem(item);
    }
}

HashTableIterator HashTable::find(StackItem item) { 
    int idx = stringhash(item.toString(), maxN);
    while (!data[idx].empty() && !data[idx].equals(item)) idx = (idx+1) % maxN;
    return (!data[idx].empty() && data[idx].equals(item)) ? HashTableIterator(&data[idx], instail):end();
}

void HashTable::erase(StackItem item) { 
    int idx = stringhash(item.toString(), maxN);
    while (!data[idx].empty() && !data[idx].equals(item)) idx = (idx+1) % maxN;
    if (data[idx].equals(item)) {
        data[idx].clear(); n--;
        for (idx = (idx+1) % maxN; !data[idx].empty(); idx = (idx+1) % maxN) {
            StackItem key = data[idx].getKey();
            StackItem val = data[idx].get();
            data[idx].clear();
            insert(key, val);
        }
    }
}
HashTableIterator HashTable::iter() { 
    return HashTableIterator(inshead->getNext(), instail);
}
HashTableIterator HashTable::begin() { 
    return iter();
}
HashTableIterator HashTable::end() { 
    return HashTableIterator(instail, instail);
}
const HashTableIterator HashTable::begin() const { 
    return HashTableIterator(inshead->getNext(), instail);
}
const HashTableIterator HashTable::end() const { 
    return HashTableIterator(instail, instail);
}