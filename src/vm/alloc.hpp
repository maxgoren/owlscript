#ifndef alloc_hpp
#define alloc_hpp
#include <iostream>
#include "callframe.hpp"
#include "heapitem.hpp"
using namespace std;


class GCAllocator {
    private:
        friend class GarbageCollector;
        GCObject* live_items;
        GCItem* item_free_list;
        int live_count;
        GCItem* next() {
            GCItem* x = nullptr;
            if (item_free_list == nullptr) {
                x = new GCItem();
            } else {
                x = item_free_list;
                item_free_list = (GCItem*)(item_free_list->next);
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
            live_count = 0;
            item_free_list = nullptr;
        }
        ~GCAllocator() {
            int l = 0, f = 0;
            while (live_items != nullptr) {
                auto m = live_items;
                live_items = live_items->next;
                delete m;
                l++;
            }
            while (item_free_list != nullptr) {
                f++;
                auto m = item_free_list;
                item_free_list = (GCItem*)item_free_list->next;
                delete m;
            }
            cout<<"\n final sweep: "<<l<<" live items and "<<f<<" from the free list"<<endl;
        }
        void free(ActivationRecord* ar) {
            if (ar == nullptr)
                return;
            delete ar;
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
            item->next = item_free_list;
            item_free_list = item;
            live_count--;
        }
        ActivationRecord* alloc(int numLocals, int scopeLevel, int returnAddr, ActivationRecord* calling, ActivationRecord* defining) {
            ActivationRecord* ar = nullptr;
            ar = new ActivationRecord(numLocals, scopeLevel, returnAddr, calling, defining);
            ar->marked = false;
            ar->next = live_items;
            live_items = ar;
            live_count++;
            return ar;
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
        void setLiveItems(GCObject* objects, int len) {
            live_items = objects;
            live_count = len;
        }
        int getHeapSize() {
            return live_count;
        }
        bool ready() {
            return live_items != nullptr && item_free_list == nullptr;
        }
};

extern GCAllocator alloc;

#endif