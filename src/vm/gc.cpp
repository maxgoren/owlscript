#include "gc.hpp"
#include "ds/hashtable.hpp"
#include "../vm/alloc.hpp"
unsigned const long AR_SIZE = sizeof(ActivationRecord);
unsigned const long ITEM_SIZE = sizeof(GCItem);
unsigned const long GC_MIN_BYTES = (32256 * ITEM_SIZE) + (65536 * AR_SIZE);
GarbageCollector::GarbageCollector() {
    GC_LIMIT = GC_MIN_BYTES;
    noisey = false;
}
void GarbageCollector::setLoud(bool val) {
    noisey = val;
    alloc.setLoud(val);
}

bool GarbageCollector::ready() {
    return ((alloc.getHeapSize()*(AR_SIZE/ITEM_SIZE)) > GC_LIMIT);
}

int GarbageCollector::runCount() {
    return run_count;
}

void GarbageCollector::run(ActivationRecord* callstk, StackItem opstk[], int sp, ConstPool* constPool) {
    markRoots(callstk, opstk, sp, constPool);
    sweep();
}
void GarbageCollector::markObjects() {
    while (!fq.empty()) {
        GCObject* cur = fq.pop();
        if (cur != nullptr && cur->kind == ITEM) { 
            GCItem* curr = (GCItem*)cur;
                if (curr->type == LIST && curr->list != nullptr) {
                    for (auto & it : *curr->list) {
                        if (it.type == OBJECT && it.objval != nullptr && it.objval->marked == WHITE) {
                            it.objval->marked = GREY;
                            fq.push(it.objval);
                        }
                    }
                } else if (curr->type == HASHMAP && curr->object != nullptr) {
                    for (auto it = curr->asDict()->iter(); !it.done(); it.next()) {
                        if (it.get().getKey().type == OBJECT && it.get().getKey().objval->marked == WHITE) {
                            it.get().getKey().objval->marked = GREY;
                            fq.push(it.get().getKey().objval);
                        }
                        if (it.get().getValue().type == OBJECT && it.get().getValue().objval->marked == WHITE) {
                            it.get().getValue().objval->marked = GREY;
                            fq.push(it.get().getValue().objval);
                        }
                    }
                } else if (curr->type == CLASS && curr->object != nullptr) {
                    for (int i = 0; i < MAX_LOCAL; i++) {
                        if (curr->object->fields[i].type == OBJECT && curr->object->fields[i].objval != nullptr && curr->object->fields[i].objval->marked == WHITE) {
                            curr->object->fields[i].objval->marked = GREY;
                            fq.push(curr->object->fields[i].objval);
                        }
                    }
                } else if (curr->type == CLOSURE && curr->closure != nullptr) {
                    if (curr->closure->env != nullptr && curr->closure->env->marked == WHITE) {
                        curr->closure->env->marked = GREY;
                        fq.push(curr->closure->env);
                    }
                } else if (curr->type == MODULE && curr->module != nullptr) {
                    for (auto & m : curr->module->methods) {
                        if (m.second.type == OBJECT && (m.second).objval->marked == WHITE) {
                            m.second.objval->marked = GREY;
                            fq.push(m.second.objval);
                        }
                    }
                }
                curr->marked = BLACK;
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
    GCObject nextGen;
    int frd = 0, ltn_ar = 0, ltn = 0;
    GCObject* thisGen = alloc.getLiveItems();
    while (thisGen != nullptr) {
        GCObject* it = thisGen;
        it->prev = nullptr;
        thisGen = thisGen->next;
        if (it != nullptr && it->marked) {
            it->marked = WHITE;
            it->next = nextGen.next;
            if (nextGen.next != nullptr && nextGen.next->kind == AR) nextGen.next->prev = it;
            nextGen.next = it;
            ltn++;
            ltn_ar += (it->kind == AR);
        } else if (it != nullptr) {
            switch (it->kind) {
                case AR:   alloc.recycle((ActivationRecord*)it); break;
                case ITEM: alloc.recycle((GCItem*)it); break;
                default: 
                    break;
            }
            frd++;
        }
    } 
    alloc.setLiveItems(nextGen.next, ltn);
    const unsigned long a = (((ltn_ar*AR_SIZE)+((ltn-ltn_ar)*ITEM_SIZE)));
    GC_LIMIT = std::max(GC_MIN_BYTES, 2*a);
    debug_log(" [GC] "+to_string(frd)+" items freed, "+to_string(ltn)+" still reachable with "+to_string(ltn_ar) + " of them AR's\n", noisey);
    run_count++;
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
        }
    }
}

void GarbageCollector::markRoots(ActivationRecord* callstk, StackItem opstk[], int sp, ConstPool* constPool) { 
    callstk->marked = GREY;
    fq.push(callstk);
    markOpStack(opstk, sp);
    markObjects();
    markConstPool(constPool);
}