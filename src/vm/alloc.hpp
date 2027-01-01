#ifndef alloc_hpp
#define alloc_hpp
#include "callframe.hpp"
#include "heapitem.hpp"
#include "ds/hashtable.hpp"
#include "../util/console_log.hpp"
using namespace std;

class GCAllocator {
    private:
        friend class GarbageCollector;
        bool noisey;
        int live_count;
        int free_ar_count;
        int item_free_count;
        GCItem* item_free_list;
        GCObject* live_items;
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
            x->prev = nullptr;
            x->marked = WHITE;
            x->kind = ITEM;
            x->next = live_items;
            if (live_items != nullptr && live_items->kind == AR) live_items->prev = x;
            live_items = x;
            live_count++;
            return x;
        }
    public:
        GCAllocator() {
            live_count = 0;
            free_ar_count = 137;
            item_free_count = 0;
            noisey = false;
            live_items = nullptr;
            item_free_list = nullptr;
            ar_free_list = nullptr;
            for (int i = 0; i < free_ar_count; i++) {
                ActivationRecord* t = new ActivationRecord();
                t->next = ar_free_list;
                ar_free_list = t;
            }
        }
        ~GCAllocator() {
            int l = 0, f = 0, fa = 0;
            while (live_items != nullptr) {
                auto m = live_items;
                live_items = live_items->next;
                switch (m->kind) {
                    case ITEM:  free((GCItem*)m); break;
                    case AR:    freeAR((ActivationRecord*)m); break;
                    default:
                        break;
                }
                l++;
            }
            while (item_free_list != nullptr) {
                f++;
                auto m = item_free_list;
                item_free_list = (GCItem*)item_free_list->next;
                this->free((GCItem*)m);
            }
            while (ar_free_list != nullptr) {
                fa++;
                auto m = ar_free_list;
                ar_free_list = (ActivationRecord*)ar_free_list->next;
                delete m;
            }
            debug_log(" [GC] Final Sweep: "+to_string(l)+" live items freed, and "+to_string(fa+f)+" free list items.\n", noisey);
        }
        void recycle(ActivationRecord* ar) {
            if (ar == nullptr)
                return;
            ar->access = nullptr;
            ar->control = nullptr;
            ar->cp_index = -1;
            ar->num_locals = 0;
            ar->ret_addr = -1;
            if ((ActivationRecord*)live_items == ar) {
                live_items = ar->next;
                if (live_items != nullptr && live_items->kind == AR)
                    live_items->prev = nullptr;
            } else {
                auto prev = ar->prev;
                if (prev != nullptr)
                   prev->next = ar->next;
                if (ar->next != nullptr && ar->next->kind == AR)
                    ar->next->prev = prev;
            }
            ar->prev = nullptr;
            ar->next = ar_free_list;
            ar_free_list = ar;
            free_ar_count++;
            live_count--;
        }
        void freeAllocd(GCItem* item) {
            if (item == nullptr)
                return;
            switch (item->type) {
                case STRING: {
                    if (item->strval) {
                        delete item->strval;
                        item->strval = nullptr;
                    }
                } break;
                case LIST: {
                    if (item->list) {
                        freeList(item->list);
                        item->list = nullptr;
                    }
                } break;
                case HASHMAP: {
                    if (item->dict) {
                        delete item->dict;
                        item->dict = nullptr;
                    }
                };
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
                case MODULE: {
                    freeModule(item->module);
                    item->module = nullptr;
                } break;
                default:
                    break;
            };
        }
        void free(GCItem* item) {
            freeAllocd(item);
            delete item;
        }
        void recycle(GCItem* item) {
            freeAllocd(item);
            item->type = NILPTR;
            item->marked = WHITE;
            item->next = item_free_list;
            item_free_list = item;
            item_free_count++;
            live_count--;
        }
        ActivationRecord* alloc(int numLocals, int cpidx, int returnAddr, ActivationRecord* calling, ActivationRecord* defining) {
            ActivationRecord* ar = nullptr;
            if (ar_free_list != nullptr) {
                ar = ar_free_list;
                ar_free_list = (ActivationRecord*)ar_free_list->next;
                free_ar_count--;
                ar->num_locals = numLocals;
                ar->cp_index = cpidx;
                ar->ret_addr = returnAddr;
                ar->control = calling;
                ar->access = defining;
            } else {
                ar = new ActivationRecord(numLocals, cpidx, returnAddr, calling, defining);
            }
            ar->prev = nullptr;
            ar->escaped = false;
            ar->kind = AR;
            ar->marked = WHITE;
            ar->next = live_items;
            live_items = ar;
            if (live_items->next != nullptr && live_items->next->kind == AR) live_items->next->prev = live_items;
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
        GCItem* alloc(Module* m) {
            GCItem* x = next();
            x->type = MODULE;
            x->module = m;
            return x;
        }
        GCItem* alloc(IndexedList* l) {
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
        GCItem* alloc(HashTable* l) {
            GCItem* x = next();
            x->type = HASHMAP;
            x->dict = l;
            return x;
        }
        GCObject* getLiveItems() {
            return live_items;
        }
        void setLoud(bool val) {
            noisey = val;
        }
        void setLiveItems(GCObject* objects, int len) {
            live_items = objects;
            GCObject* prev = nullptr;
            for (auto it = live_items; it != nullptr; it = it->next) {
                if (it->kind == AR) {
                    it->prev = prev;
                }
                prev = it;
            }
            live_count = len;
        }
        int getHeapSize() {
            return live_count;
        }
        bool ready() {
            return (live_items != nullptr && item_free_list == nullptr);
        }
};

extern GCAllocator alloc;

#endif