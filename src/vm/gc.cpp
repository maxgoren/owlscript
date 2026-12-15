#include "gc.hpp"
#include "../vm/alloc.hpp"
unsigned const int GC_MIN_BYTES = 31337 * sizeof(ActivationRecord);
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
        GCObject* cur = fq.front();
        fq.pop();
        if (cur != nullptr && cur->kind == ITEM) {
            GCItem* curr = (GCItem*)cur;
            if (curr != nullptr && curr->marked == false) {
                curr->marked = true;
                if (curr->type == LIST && curr->list != nullptr) {
                    for (auto & it : *curr->list) {
                        if (it.type == OBJECT && it.objval != nullptr && it.objval->marked == false) {
                            fq.push(it.objval);
                        }
                    }
                } else if (curr->type == CLASS && curr->object != nullptr) {
                    for (auto & si : curr->object->fields) {
                        if (si.second.type == OBJECT && si.second.objval != nullptr && si.second.objval->marked == false) {
                            fq.push(si.second.objval);
                        }
                    }
                } else if (curr->type == CLOSURE && curr->closure != nullptr) {
                    if (curr->closure->env != nullptr && curr->closure->env->marked == false) {
                        fq.push(curr->closure->env);
                    }
                }
            }
        } else if (cur != nullptr && cur->kind == AR && cur->marked == false) {
            ActivationRecord* ar = (ActivationRecord*) cur;
            for (int i = 0; i < MAX_LOCAL; i++) {
                if (ar->locals[i].type == OBJECT && ar->locals[i].objval != nullptr && ar->locals[i].objval->marked == false) {
                    fq.push(ar->locals[i].objval);
                }
            }
            ar->marked = true;
            fq.push(ar->access);
            fq.push(ar->control);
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
            it->marked = false;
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
    //cout<<"Free'd: "<<frd<<" live to next: "<<ltn<<", ";
    alloc.setLiveItems(nextGen, ltn);
    GC_LIMIT = (2*(ltn*sizeof(ActivationRecord))) + GC_MIN_BYTES;
}

void GarbageCollector::markOpStack(StackItem ops[], int sp) {
    for (int i = sp; i >= 0; i--) {
        if (ops[i].type == OBJECT && ops[i].objval != nullptr && ops[i].objval->marked == false) {
            fq.push(ops[i].objval);   
        }
    }
}

void GarbageCollector::markConstPool(ConstPool* constPool) {
    for (int i = 0; i < constPool->n; i++) {
       StackItem* item = &constPool->data[i];
        if (item->type == OBJECT && item->objval != nullptr && item->objval->marked == false) {
            fq.push(item->objval);    
        }
    }
}

void GarbageCollector::markRoots(ActivationRecord* callstk, StackItem opstk[], int sp, ConstPool* constPool) { 
    markOpStack(opstk, sp);
    markConstPool(constPool);
    fq.push(callstk);
    markObjects();
}