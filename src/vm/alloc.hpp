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
        GCObject* live_items;
        deque<GCItem*> free_list;
        int live_count;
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
            x->next = live_items;
            live_items = x;
            live_count++;
            //cout<<"Allocating: "<<x<<endl;
            return x;
        }
    public:
        GCAllocator() {

        }
        ~GCAllocator() {
            while (live_items != nullptr) {
                auto m = live_items;
                live_items = live_items->next;
                delete m;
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
            obj->next = live_items;
            live_items = obj;
            live_count++;
        }
        GCObject* getLiveList() {
            return live_items;
        }
        void setLiveItems(GCObject* objects) {
            live_items = objects;
        }
        int getHeapSize() {
            return live_count;
        }
};

extern GCAllocator alloc;

#endif