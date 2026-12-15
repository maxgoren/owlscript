#include <algorithm>
#include "gc.hpp"
#include "../vm/alloc.hpp"
unsigned const long GC_MIN_BYTES = 91337 * sizeof(ActivationRecord);
GarbageCollector::GarbageCollector() {
    GC_LIMIT = GC_MIN_BYTES;
}

bool GarbageCollector::ready() {
    return alloc.ready() && ((alloc.getHeapSize()*sizeof(ActivationRecord)) > GC_LIMIT);
}

void GarbageCollector::run(ActivationRecord* callstk, StackItem opstk[], int sp, ConstPool* constPool) {
    markRoots(callstk, opstk, sp, constPool);
    sweep();
}
void GarbageCollector::markObjects() {
    while (!fq.empty()) {
        GCObject* cur = fq.top();
        fq.pop();
        if (cur != nullptr && cur->kind == ITEM) { 
            GCItem* curr = (GCItem*)cur;
            if (curr->marked != BLACK) {
                if (curr->type == LIST && curr->list != nullptr) {
                    for (auto & it : *curr->list) {
                        if (it.type == OBJECT && it.objval != nullptr && it.objval->marked == WHITE) {
                            it.objval->marked = GREY;
                            fq.push(it.objval);
                        }
                    }
                } else if (curr->type == CLASS && curr->object != nullptr) {
                    for (auto & si : curr->object->fields) {
                        if (si.second.type == OBJECT && si.second.objval != nullptr && si.second.objval->marked == WHITE) {
                            si.second.objval->marked = GREY;
                            fq.push(si.second.objval);
                        }
                    }
                } else if (curr->type == CLOSURE && curr->closure != nullptr) {
                    if (curr->closure->env != nullptr && curr->closure->env->marked == WHITE) {
                        curr->closure->env->marked = GREY;
                        fq.push(curr->closure->env);
                    }
                } else if (curr->type == REF && curr->reference != nullptr) {
                    if (curr->reference->type == OBJECT && curr->reference->objval != nullptr && curr->reference->objval->marked == WHITE) {
                        curr->reference->objval->marked = GREY;
                        fq.push(curr->reference->objval);
                    }
                }
                curr->marked = BLACK;
            }
        } else if (cur != nullptr && cur->kind == AR) {
            ActivationRecord* ar = (ActivationRecord*) cur;
            for (int i = 0; i < MAX_LOCAL; i++) {
                if (ar->locals[i].type == OBJECT && ar->locals[i].objval != nullptr && ar->locals[i].objval->marked == WHITE) {
                    ar->locals[i].objval->marked = GREY;
                    fq.push(ar->locals[i].objval);
                }
            }
            if (ar->access != nullptr && ar->access->marked == WHITE) {
                ar->access->marked = GREY;
                fq.push(ar->access);
            }
            if (ar->control != nullptr && ar->control->marked == WHITE) {
                ar->control->marked = GREY;
                fq.push(ar->control);
            }
            ar->marked = BLACK;
        }
    }
}

void GarbageCollector::sweep() {
    GCObject* nextGen = nullptr;
    int frd = 0, ltn = 0;
    GCObject* thisGen = alloc.getLiveList();
    while (thisGen != nullptr) {
        GCObject* it = thisGen;
        thisGen = thisGen->next;
        if (it != nullptr && it->marked) {
            it->marked = WHITE;
            it->next = nextGen;
            nextGen = it;
            ltn++;
        } else if (it != nullptr) {
            switch (it->kind) {
                case AR:   alloc.free((ActivationRecord*)it); break;
                case ITEM: alloc.free((GCItem*)it); break;
                default: 
                    break;
            }
            frd++;
        }
    } 
    cout<<"Free'd: "<<frd<<" live to next: "<<ltn<<"\n ";
    alloc.setLiveItems(nextGen, ltn);
    const unsigned long a = 2*((frd+ltn)*sizeof(ActivationRecord));
    GC_LIMIT = a < GC_MIN_BYTES ? GC_MIN_BYTES:a;
}

void GarbageCollector::markOpStack(StackItem ops[], int sp) {
    for (int i = sp; i >= 0; i--) {
        if (ops[i].type == OBJECT && ops[i].objval != nullptr && ops[i].objval->marked == WHITE) {
            ops[i].objval->marked = GREY;
            fq.push(ops[i].objval);   
        }
    }
}

void GarbageCollector::markConstPool(ConstPool* constPool) {
    for (int i = 0; i <= constPool->n; i++) {
       StackItem* item = &constPool->data[i];
        if (item->type == OBJECT && item->objval != nullptr && item->objval->marked == WHITE) {
            item->objval->marked = GREY;
            fq.push(item->objval);    
        }
    }
}

void GarbageCollector::markRoots(ActivationRecord* callstk, StackItem opstk[], int sp, ConstPool* constPool) { 
    markOpStack(opstk, sp);
    markConstPool(constPool);
    callstk->marked = GREY;
    fq.push(callstk);
    markObjects();
}