#ifndef bytecodecompiler_hpp
#define bytecodecompiler_hpp
#include "../parse/ast.hpp"
#include "../vm/instruction.hpp"
#include "../vm/constpool.hpp"
#include "scopingst.hpp"
#include "stbuilder.hpp"
#include "compiler_state.hpp"
using namespace std;


class  ByteCodeGenerator {
    private:
        bool noisey;
        vector<Instruction> code;
        int cpos;
        int highCI;
        ScopingST symTable;
        STBuilder sr;
        VM* vmptr;
        int scopeLevel();
        void emit(Instruction inst, int lno);
        int skipEmit(int numSpaces);
        int placeHolder(int numSpaces);
        void skipTo(int loc);
        void restore();
        void emitBinaryOperator(astnode* n);
        void emitUnaryOperator(astnode* n);
        void emitLoad(astnode* n, bool isLValue);
        void emitStore(astnode* n);
        void emitListAccess(astnode* n, bool isLvalue);
        void emitFieldAccess(astnode* n, bool isLvalue);
        void emitListOperation(astnode* listExpr);
        void emitComprehension(astnode* n);
        void initializeAccumulator(int SEQ, int accum, int lno);
        void emitDoComprehending(astnode* n, int IDX, int SEQ, int RET, int accum);
        void emitReturn(astnode* n);
        void emitPrint(astnode* n);
        void emitConstant(astnode* n);
        void emitLambda(astnode* n);
        void emitBlessExpr(astnode* n);
        void emitBuiltInExpr(astnode* n);
        void emitFunctionCall(astnode* n);
        void emitListConstructor(astnode* n);
        void emitHashTableConstructor(astnode* n);
        void emitRangeExpr(astnode* n);
        void emitBlock(astnode* n);
        void emitClassDef(astnode* n);
        void emitStoreFuncInEnvironment(astnode* n, bool isLambda);
        void emitLet(astnode* n);
        void emitWhile(astnode* n);
        void emitForeach(astnode* n);
        void emitIterator(astnode* n, astnode* listExpr, int idx, int seq);
        void emitIterTest(astnode* n, int idx, int seq);
        void emitIterAssign(astnode* n, int IDX, int SEQ);
        void emitIterUpdate(astnode* n, int IDX, int P1, int L1);
        void emitIfStmt(astnode* n);
        void emitTernaryExpr(astnode* n);
        void genStatement(astnode* n);
        void genExpression(astnode* n, bool isLValue);
        void genCode(astnode* n, bool isLValue);
        void printOperand(StackItem& operand);
        void printByteCode();
        void markVariablesAsReadyToUse(astnode* n);
        void printConstPool();
        bool isTailCall(int i);
        void optimize();
    public:
        ByteCodeGenerator(bool debug = false, ConstPool* constPool = nullptr);
        void setDebug(bool debug);
        void setConstPool(ConstPool* pool);
        vector<Instruction> compile(astnode* n, CompilerState& cs, bool isImport, bool doOpt, vector<string> args);
};

#endif