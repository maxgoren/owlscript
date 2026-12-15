#ifndef gc_hpp
#define gc_hpp
#include "constpool.hpp"
#include "stackitem.hpp"
#include "instruction.hpp"
#include <stack>
using namespace std;

class GarbageCollector {
    private:
        stack<GCObject*> fq;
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