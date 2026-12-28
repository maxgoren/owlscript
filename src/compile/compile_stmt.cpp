#include "bcgen.hpp"

void ByteCodeGenerator::emitReturn(astnode* n) {
    genCode(n->left, false);
    emit(Instruction(retval), n->token.line());  
}

void ByteCodeGenerator::emitPrint(astnode* n) {
    if (noisey) debug_log("Compiling Print Statement: \n");
    genExpression(n->left, false); 
    emit(Instruction(print), n->token.line());
    if (n->token.getSymbol() == TK_PRINTLN)
        emit(Instruction(newline), n->token.line());
}

void ByteCodeGenerator::emitBlock(astnode* n) {
    int L1 = skipEmit(0);
    emit(Instruction(entblk, L1+2), n->token.line());
    symTable.openFunctionScope(n->token.getString(), L1+2);
    genCode(n->left, false);
    symTable.closeScope();
    emit(Instruction(retblk), n->token.line());
}

void ByteCodeGenerator::emitClassDef(astnode* n) {
    if (noisey) debug_log("Compiling class Definition: "+n->left->token.getString()+"\n");
    int L1 = skipEmit(0);
    skipEmit(1);
    string name = n->left->token.getString();
    ClassObject* ent = symTable.lookupClass(name);
    ent->start_ip = L1+1;
    symTable.openObjectScope(name);
    emit(Instruction(defstruct, ent->cpIdx, L1+1), n->token.line());
    genCode(n->right, false);
    emit(Instruction(endstruct), n->token.line());
    int cpos = skipEmit(0);
    skipTo(L1);
    emit(Instruction(jump, cpos), n->token.line());
    symTable.closeScope();
    restore();
}

void ByteCodeGenerator::emitLet(astnode* x) {
    astnode* n = x->left;
    while (n != nullptr) {
        markVariablesAsReadyToUse(n);
        switch (n->expr) {
            case BIN_EXPR:{
                emitBinaryOperator(n); 
            } break;
            case ID_EXPR: {
                genCode(n, true);
            } break;
        }
        n = n->next;
    }
}

void ByteCodeGenerator::emitIterator(astnode* n, astnode* listExpr, int IDX, int SEQ) {
    //sets current index to 0
    emit(Instruction(ldconst, StackItem(0.0)), n->token.line());
    emit(Instruction(stlocal, IDX), n->token.line());
    //evaluate list expression and assign  the result a temp name
    //this way if passed a list constructor the list only gets built once.
    //as we use this temporary name to refer to the list moving forward.
    genExpression(listExpr, false);
    emit(Instruction(stlocal,SEQ), n->token.line());
}

void ByteCodeGenerator::emitIterTest(astnode* n, int IDX, int SEQ) {
    emit(Instruction(ldlocal, IDX), n->token.line()); //current index into list
    emit(Instruction(ldlocal, SEQ), n->token.line()); //current list to iterate
    emit(Instruction(list_len), n->token.line());      // obtain its length
    emit(Instruction(binop, VM_LT), n->token.line());  //more to go?
}

void ByteCodeGenerator::emitIterAssign(astnode* n, int IDX, int SEQ) {
    emit(Instruction(ldlocal, SEQ), n->token.line()); //current list were iterating
    emit(Instruction(ldlocal, IDX), n->token.line());  // index of current position
    emit(Instruction(ldidx), n->token.line());         // get data at that index
}

void ByteCodeGenerator::emitIterUpdate(astnode* n, int IDX, int P1, int L1) {
    emit(Instruction(inclocal, IDX), n->token.line());        //increment it by 1
    emit(Instruction(jump, P1), n->token.line());  //jump back up to test expression
    //backpatch test-expression failure branch
    int L2 = skipEmit(0);
    skipTo(L1);
    emit(Instruction(brf, L2), n->token.line());
    restore();
}

void ByteCodeGenerator::emitForeach(astnode* n) {
    //foreach loops take place in there own block scope
    emit(Instruction(entblk), n->token.line());
    symTable.openFunctionScope(n->token.getString(), -1);
    int IDX = symTable.lookup("itr").addr;    
    int SEQ = symTable.lookup("clti").addr;

    // set up Iterator object
    astnode* itexpr = n->left;
    astnode* listexpr = itexpr->right;
    emitIterator(itexpr, listexpr, IDX, SEQ);
    // loop test expr: index < list.length
    int P1 = skipEmit(0);
    emitIterTest(n, IDX, SEQ);
    //start of loop body, at the beginning of each iteration
    //we push the value at the current index of the list being iterated on to the stack
    //it's value is then stored by the name supplied by user for iterator object
    symTable.makeReady(itexpr->left->token.getString());
    int L1 = skipEmit(0); 
    skipEmit(1);
    emitIterAssign(n, IDX, SEQ);
    emit(Instruction(stlocal, symTable.findReady(itexpr->left->token.getString()).addr), n->token.line());       //store data to iterator name
    
    //whatever code user wants to perform 
    genCode(n->right, false);

    //get us ready for next run through
    emitIterUpdate(n, IDX, P1, L1);
    //close scope we opened for loop
    emit(Instruction(retblk), n->token.line());
    symTable.closeScope();
}

void ByteCodeGenerator::emitWhile(astnode* n) {
    int P1 = skipEmit(0);
    genCode(n->left, false);
    int L1 = skipEmit(0);
    skipEmit(1);
    genCode(n->right, false);
    emit(Instruction(jump, P1), n->token.line());
    int L2 = skipEmit(0);
    skipTo(L1);
    emit(Instruction(brf, L2), n->token.line());
    restore();
}

void ByteCodeGenerator::emitIfStmt(astnode* n) {
    if (n->right->token.getSymbol() == TK_ELSE) {
        astnode* lrc = n->right;
        genCode(n->left, false);
        int L1 = skipEmit(0);
        skipEmit(1);
        genCode(lrc->left, false);
        int L2 = skipEmit(0);
        skipEmit(1);
        genCode(lrc->right, false);
        int L3 = skipEmit(0);
        skipTo(L1);
        emit(Instruction(brf, L2+1), n->token.line());
        skipTo(L2);
        emit(Instruction(jump, L3), n->token.line());
        restore();
    } else {
        genCode(n->left, false);
        int L1 = skipEmit(0);
        skipEmit(1);
        genCode(n->right, false);
        int L2 = skipEmit(0);
        skipTo(L1);
        emit(Instruction(brf, L2), n->token.line());
        restore();
    }
}

