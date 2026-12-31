#ifndef constpool_hpp
#define constpool_hpp
#include <unordered_map>
#include <queue>
#include "stackitem.hpp"
#include "closure.hpp"
using namespace std;

class ConstPool {
    private:
    friend class GarbageCollector;
        unordered_map<string, int> stringPool;
        unordered_map<string, int> builtins;
        unordered_map<string, int> modules;
        StackItem* data;
        int sysargs;
        int n;
        int maxN;
        void grow();
        int nextAddress() ;
    public:
        ConstPool();
        ~ConstPool();
        ConstPool(const ConstPool& cp);
        ConstPool& operator=(const ConstPool& cp) ;
        bool checkStringPool(string str);
        int insert(StackItem item) ;
        int getStringIndex(string str);
        StackItem& get(int indx);
        int getArgs();
        int setArgs(StackItem args);
        StackItem& fetchBuiltIn(int idx);
        StackItem& fetchMethod(int indx, string objName);
        unordered_map<string, int>& builtIns();
        void print();
        int size();
};


#endif