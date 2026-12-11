#ifndef alloc_hpp
#define alloc_hpp
#include <iostream>
#include <unordered_set>
#include <deque>
#include "heapitem.hpp"
#include "stackitem.hpp"
using namespace std;


class GCAllocator {
    private:
        friend class GarbageCollector;
        unordered_set<GCObject*> live_items;
        deque<GCItem*> free_list;
        GCItem* next() {
            GCItem* x = nullptr;
            if (free_list.empty()) {
                x = new GCItem();
            } else {
                x = free_list.front();
                free_list.pop_front();
            }
            x->marked = false;
            x->kind = ITEM;
            live_items.insert(x);
            //cout<<"Allocating: "<<x<<endl;
            return x;
        }
    public:
        GCAllocator() {

        }
        ~GCAllocator() {
            for (auto* m : live_items) {
                if (m != nullptr) {
                    delete m;
                    m = nullptr;
                }
            }
        }
        void free(GCItem* item) {
            if (item == nullptr)
                return;
            //cout<<"Freeing item "<<item<<endl;
            switch (item->type) {
                case STRING: {
                    if (item->strval) {
                        delete item->strval;
                        item->strval = nullptr;
                    }
                } break;
                case LIST: {
                    if (item->list) {
                        delete item->list;
                        item->list = nullptr;
                    }
                } break;
                case CLOSURE: {
                    freeClosure(item->closure);
                    item->closure = nullptr;
                } break;
                case BUILTIN: {
                    freeBuiltin(item->nativefn);
                    item->nativefn = nullptr;
                } break;
                case CLASS: {
                    freeClass(item->object);
                    item->object = nullptr;
                } break;
            };
            item->type = NILPTR;
            free_list.push_back(item);
        }
        GCItem* alloc(string s) {
            GCItem* x = next();
            x->type = STRING;
            x->strval = new string(s);
            return x;
        }
        GCItem* alloc(string* s) {
            GCItem* x = next();
            x->type = STRING;
            x->strval = s;
            return x;
        }
        GCItem* alloc(Closure* c) {
            GCItem* x = next();
            x->type = CLOSURE;
            x->closure = c;
            return x;
        }
        GCItem* alloc(deque<StackItem>* l) {
            GCItem* x = next();
            x->type = LIST;
            x->list = l;
            return x;
        }
        GCItem* alloc(NativeFN* fn) {
            GCItem* x = next();
            x->type = BUILTIN;
            x->nativefn = fn;
            return x;
        }
        GCItem* alloc(ClassObject* l) {
            GCItem* x = next();
            x->type = CLASS;
            x->object = l;
            return x;
        }
        void registerObject(GCObject* obj) {
            live_items.insert(obj);
        }
        unordered_set<GCObject*>& getLiveList() {
            return live_items;
        }
};

extern GCAllocator alloc;

#endif