#ifndef vm_hpp
#define vm_hpp
#include <unordered_map>
#include <memory>
#include <fstream>
#include "instruction.hpp"
#include "regex/dfa.hpp"
#include "gc.hpp"
using namespace std;

static const int BLOCK_CPIDX = -420;

class VM {
    private:
        static const int GLOBAL_SCOPE = -1;
        static const int LOCAL_SCOPE = 0;
        friend class GarbageCollector;
        bool running;
        bool warm;
        int verbLev;
        StackItem nilSent;
        Instruction haltSent;
        vector<Instruction> codePage;
        int ip;
        int sp;
        PatternMatcher pm;
        unordered_map<long, unique_ptr<fstream>> filehandles;
        unsigned long next_file_handle;
        ConstPool constPool;
        GarbageCollector collector;
        ActivationRecord* callstk;
        ActivationRecord* globals;
        StackItem *opstk;
        int MAX_OP_STACK;
        void grow();
        StackItem& top(int depth = 0);
        StackItem pop();
        void push(const StackItem& item);
        ActivationRecord* mostRecentAR(int func_id);
        ActivationRecord* walkChain(int d);
        StackItem& getUpValue(int d, int i);
        void closeOver(const Instruction& inst);
        void openBlock(const Instruction& inst);
        void closeBlock();
        void invokeMethod(const Instruction& inst);
        void tailCall(const Instruction& inst);
        void callProcedure(const Instruction& inst) ;
        void retProcedure() ;
        void instantiate(const Instruction& inst);
        void storeGlobal(const Instruction& inst) ;
        void loadGlobal(const Instruction& inst);
        void loadLocal(const Instruction& inst);
        void loadUpval(const Instruction& inst);
        void storeLocal(const Instruction& inst);
        void storeUpval(const Instruction& inst);
        void ldfastUpval1(const Instruction& inst);
        void ldfastUpval2(const Instruction& inst);
        void stfastUpval1(const Instruction& inst);
        void stfastUpval2(const Instruction& inst);
        void makeList(const Instruction& inst);
        void makeSet(const Instruction& inst);
        void insertSet(const Instruction& inst);
        void loadIndexed(const Instruction& inst);
        void storeIndexed(const Instruction& inst);
        void loadField(const Instruction& inst);
        void storeField(const Instruction& inst);
        void loadConst(const Instruction& inst);
        void loadAddress(const Instruction& inst);
        void randNumber(const Instruction& inst);
        void branchOnFalse(const Instruction& inst);
        void uncondBranch(const Instruction& inst);
        void appendList();
        void pushList();
        void popList();
        void shiftList();
        void collectionLength();
        void collectionEmpty();
        void makeRange();
        void duplicateTop();
        void floorvalue();
        void sqrtvalue();
        void increment(const Instruction& inst);
        void decrement(const Instruction& inst);
        void unaryOperation(const Instruction& inst);
        void binaryOperation(const Instruction& inst);
        void relationOperation(const Instruction& inst);
        void arithmeticOperation(const Instruction& inst);
        void builtIn(StackItem item, int numArgs);
        void haltvm();
        void printTopOfStack();
        void execute(const Instruction& inst);
        const Instruction& fetch();
        void printInstruction(const Instruction& inst);
        void printOperandStack() ;
        void printCallStack();
        void stackTrace();
        void error(string errstr, bool canContinue);
        void init(const vector<Instruction>& cp, int verbosity);
    public:
        VM();
        ~VM();
        long registerFile(unique_ptr<fstream> file);
        fstream* getFile(long id);
        void closeFile(long id);
        ConstPool* getConstPool();
        StackItem runtimeError(string errstr, StackItem retval);
        void run(const vector<Instruction>& cp, int verbosity);
};



#endif