#ifndef callframe_hpp
#define callframe_hpp
#include "stackitem.hpp"
#include "gcobject.hpp"

static const int MAX_LOCAL = 64;

struct ActivationRecord : GCObject {
    int cp_index;
    int ret_addr;
    int num_locals;
    bool escaped;
    StackItem locals[MAX_LOCAL];
    ActivationRecord* control;
    ActivationRecord* access;
    ActivationRecord(int nl = MAX_LOCAL, int idx = -1, int ra = 0, ActivationRecord* calling = nullptr, ActivationRecord* defining = nullptr) {
        cp_index = idx;
        ret_addr = ra;
        control = calling;
        access = defining;
        kind = AR;
        num_locals = nl;
        escaped = false;
    }
    ActivationRecord(const ActivationRecord& ar) {
        cp_index = ar.cp_index;
        ret_addr = ar.ret_addr;
        control = ar.control;
        access = ar.access;
        kind = AR;
        marked = ar.marked;
        num_locals = ar.num_locals;
        escaped = ar.escaped;
        for (int i = 0; i < num_locals; i++)
            locals[i] = ar.locals[i];
    }
    ~ActivationRecord() {

    }
    ActivationRecord& operator=(const ActivationRecord& ar) {
        if (this == &ar)
            return *this;
        escaped = ar.escaped;
        cp_index = ar.cp_index;
        ret_addr = ar.ret_addr;
        control = ar.control;
        access = ar.access;
        kind = ar.kind;
        marked = ar.marked;
        num_locals = ar.num_locals;
        for (int i = 0; i < num_locals; i++)
            locals[i] = ar.locals[i];
        return *this;
    }
};

void freeAR(ActivationRecord* to);

#endif