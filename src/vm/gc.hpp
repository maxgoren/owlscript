#ifndef gc_hpp
#define gc_hpp
#include "constpool.hpp"
#include "stackitem.hpp"
#include "instruction.hpp"
#include "ds/IndexedList.hpp"
#include <vector>
using namespace std;
const int MAX_FAST_STACK = 65536;
class FastStack {
    private:
        GCObject* st[MAX_FAST_STACK];
        vector<GCObject*> spilled;
        int sp;
        bool overflow;
    public:
        FastStack() {
            sp = 0;
            overflow = false;
        }
        bool empty() {
            return sp == 0;
        }
        void push(GCObject* obj) {
            if (sp < MAX_FAST_STACK)
                st[sp++] = obj;
            else {
                overflow = true;
                spilled.push_back(obj);
            }
        }
        GCObject* pop() {
            if (overflow) {
                if (spilled.empty()) {
                    overflow = false;
                } else {
                    auto ret = spilled.back();
                    spilled.pop_back();
                    return ret;
                }
            }
            if (sp > 0) {
                return st[--sp];
            }
            return nullptr;
        }
        GCObject* top() {
            return (overflow && !spilled.empty()) ? spilled.back():(sp > 0) ? st[sp-1]:nullptr;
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
        unsigned long run_count;
        bool noisey;
    public:
        GarbageCollector();
        void setLoud(bool v);
        bool ready();
        int runCount();
        void run(ActivationRecord* callstk, StackItem opstk[], int sp, ConstPool* constPool);
};

#endif