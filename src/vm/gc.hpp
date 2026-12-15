#ifndef gc_hpp
#define gc_hpp
#include "constpool.hpp"
#include "stackitem.hpp"
#include "instruction.hpp"
using namespace std;
const int MAX_FAST_STACK = 65536;
class FastStack {
    private:
        GCObject* st[MAX_FAST_STACK];
        int sp;
    public:
        FastStack() {
            sp = 0;
        }
        bool empty() {
            return sp == 0;
        }
        void push(GCObject* obj) {
            if (sp < MAX_FAST_STACK)
                st[sp++] = obj;
            else cout<<"FAST STACK FULL.\n";
        }
        GCObject* pop() {
            if (sp > 0) {
                return st[--sp];
            }
            return nullptr;
        }
        GCObject* top() {
            return st[sp-1];
        }
};

class GarbageCollector {
    private:
        FastStack fq;
        void markObjects();
        void sweep() ;
        void markOpStack(StackItem ops[], int sp);
        void markConstPool(ConstPool* constPool);
        void markRoots(ActivationRecord* callstk, StackItem opstk[], int sp, ConstPool* constPool);
        unsigned long GC_LIMIT;
    public:
        GarbageCollector();
        bool ready();
        void run(ActivationRecord* callstk, StackItem opstk[], int sp, ConstPool* constPool);
};

#endif