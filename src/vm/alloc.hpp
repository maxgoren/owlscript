#ifndef alloc_hpp
#define alloc_hpp
#include <iostream>
#include "callframe.hpp"
#include "heapitem.hpp"
using namespace std;

const int MAX_FREE_AR = 41337;
class GCAllocator {
    private:
        friend class GarbageCollector;
        int live_ar_count;
        int live_count;
        int free_ar_count;
        int item_free_count;
        GCItem* item_free_list;
        GCObject* live_items;
        ActivationRecord* live_ars;
        ActivationRecord* ar_free_list;
        GCItem* next() {
            GCItem* x = nullptr;
            if (item_free_list == nullptr) {
                x = new GCItem();
            } else {
                x = item_free_list;
                item_free_list = (GCItem*)(item_free_list->next);
                item_free_count--;
            }
            x->marked = WHITE;
            x->kind = ITEM;
            x->next = live_items;
            live_items = x;
            live_count++;
            return x;
        }
    public:
        GCAllocator() {
            live_count = 0;
            live_ar_count = 0;
            free_ar_count = 0;
            item_free_count = 0;
            live_items = nullptr;
            live_ars = nullptr;
            item_free_list = nullptr;
            ar_free_list = nullptr;
        }
        ~GCAllocator() {
            int l = 0, f = 0, fa = 0;
            while (live_items != nullptr) {
                auto m = live_items;
                live_items = live_items->next;
                delete m;
                l++;
            }
            while (live_ars != nullptr) {
                auto m = live_ars;
                live_ars = (ActivationRecord*)live_ars->next;
                delete m;
                l++;
            }
            while (item_free_list != nullptr) {
                f++;
                auto m = item_free_list;
                item_free_list = (GCItem*)item_free_list->next;
                delete m;
            }
            while (ar_free_list != nullptr) {
                fa++;
                auto m = ar_free_list;
                ar_free_list = (ActivationRecord*)ar_free_list->next;
                delete m;
            }
            cout<<"\n final sweep: "<<l<<" live items and "<<f<<" from the free list, and "<<fa<<" activation records."<<endl;
        }
        string order;
        void free(ActivationRecord* ar) {
            if (ar == nullptr)
                return;
            if (free_ar_count > MAX_FREE_AR) {
                delete ar;
                //if (order.back() != 'D') order.push_back('D');
            } else {
                //if (order.back() != 'L') order.push_back('L');
                ar->access = nullptr;
                ar->control = nullptr;
                ar->cp_index = -1;
                ar->num_locals = 0;
                ar->ret_addr = -1;
                ar->next = ar_free_list;
                ar_free_list = ar;
                free_ar_count++;
            }
            live_count--;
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
                default:
                    break;
            };

                item->type = NILPTR;
                item->marked = WHITE;
                item->next = item_free_list;
                item_free_list = item;
                item_free_count++;
            live_count--;
        }
        ActivationRecord* alloc(int numLocals, int cpidx, int returnAddr, ActivationRecord* calling, ActivationRecord* defining) {
            ActivationRecord* ar = nullptr;
            if (free_ar_count > 0 && ar_free_list != nullptr) {
                ar = ar_free_list;
                ar_free_list = (ActivationRecord*)ar_free_list->next;
                free_ar_count--;
                ar->num_locals = numLocals;
                ar->cp_index = cpidx;
                ar->ret_addr = returnAddr;
                ar->control = calling;
                ar->access = defining;
                //if (order.back() != 'F') order.push_back('F');
            } else {
                ar = new ActivationRecord(numLocals, cpidx, returnAddr, calling, defining);
                //if (order.back() != 'M') order.push_back('M');
            }
            ar->kind = AR;
            ar->marked = WHITE;
            ar->next = live_ars;
            live_ars = ar;
            live_ar_count++;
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
        GCItem* alloc(Primitive* fn) {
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
        GCObject* getLiveItems() {
            return live_items;
        }
        ActivationRecord* getLiveAR() {
            return live_ars;
        }
        void setLiveItems(GCObject* objects, int len) {
            live_items = objects;
            live_count = len;
            //cout<<"Memory use pattern: "<<order<<endl;
        }
        void setLiveAR(ActivationRecord* ar, int len) {
            live_ars = ar;
            live_ar_count = len;
        }
        int getHeapSize() {
            return live_count;
        }
        bool ready() {
            return live_items != nullptr && (item_free_list == nullptr);
        }
};

extern GCAllocator alloc;

#endif