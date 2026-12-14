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
void GarbageCollector::markObject(GCObject* cur) {
    if (cur == nullptr || cur == NULL)
        return;
    if (cur->kind == ITEM) {
        GCItem* curr = (GCItem*)cur;
        if (curr != nullptr && curr->marked == false) {
            curr->marked = true;
            if (curr->type == LIST && curr->list != nullptr) {
                for (auto & it : *curr->list) {
                    markItem(&it);
                }
            } else if (curr->type == CLASS && curr->object != nullptr) {
                for (auto & it : curr->object->fields) {
                    markItem(&it.second);
                }
            } else if (curr->type == CLOSURE && curr->closure != nullptr) {
                markAR(curr->closure->env);
            }
        }
    } else if (cur->kind == AR) {
        markAR((ActivationRecord*) cur);
    }
}

void GarbageCollector::markItem(StackItem* si) {
    if (si->type == OBJECT && si->objval != nullptr) {
        markObject(si->objval);
    }
}

void GarbageCollector::markAR(ActivationRecord* ar) {
    if (ar != nullptr && !ar->marked) {
        ar->marked = true;
        int N = min(100, ar->num_locals);
        for (int i = 0; i < N; i++) {
            markItem(&ar->locals[i]);
        }
        markAR(ar->control);
        markAR(ar->access);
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
    //cout<<"Free'd: "<<frd<<" live to next: "<<ltn<<endl;
    alloc.setLiveItems(nextGen, ltn);
    GC_LIMIT = (2*(ltn*sizeof(ActivationRecord))) + GC_MIN_BYTES;
}

void GarbageCollector::markOpStack(StackItem ops[], int sp) {
    for (int i = sp; i > 0; i--) {
        markItem(&ops[i]);
    }
}

void GarbageCollector::markConstPool(ConstPool* constPool) {
    for (int i = 0; i < constPool->maxN; i++) {
       markItem(&constPool->data[i]);
    }
}

void GarbageCollector::markRoots(ActivationRecord* callstk, StackItem opstk[], int sp, ConstPool* constPool) { 
    markOpStack(opstk, sp);
    markAR(callstk);
    markConstPool(constPool);
}