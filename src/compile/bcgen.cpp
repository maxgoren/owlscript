#include "bcgen.hpp"
#include "bcopt.hpp"
#include "../vm/ds/IndexedList.hpp"

ByteCodeGenerator::ByteCodeGenerator(bool debug, ConstPool* constPool) {
    code = vector<Instruction>(1024, Instruction(halt, 0));
    code.resize(1024);
    cpos = 0;
    highCI = 0;
    noisey = debug;
    setConstPool(constPool);
}

void ByteCodeGenerator::setConstPool(ConstPool* pool) {
    symTable.setConstPool(pool);
}

void ByteCodeGenerator::setDebug(bool dbg) {
    noisey = dbg;
    symTable.setDebug(dbg);
}

void ByteCodeGenerator::optimize() {
    ByteCodeOptimizer cfg(noisey);
    cfg.optimize(code, cpos, symTable);
}

vector<Instruction> ByteCodeGenerator::compile(astnode* n, CompilerState& cs, bool isImport, bool doOpt, vector<string> args) {
    cs = BUILD_ST;
    if (!symTable.existsInScope("file_open")) {
        if (noisey) {
            debug_log("Initializing Built-in functions.\n");
        }
        sr.initializePrimitives(&symTable, args);
    }
    sr.buildSymbolTable(n, &symTable);
    cs = CODE_GEN;
    genCode(n, false);
    auto hasMain = symTable.lookup("main");
    if (hasMain.addr != -1) {
        emit(Instruction(ldglobal, hasMain.addr), n->token.line());
        emit(Instruction(call, hasMain.constPoolIndex, 0, -1), n->token.line());
    }
    if (!isImport && doOpt) {
        if (noisey) {
            debug_log("Pre-optimization: \n");
            printByteCode();
        }
        optimize();
    }
    if (noisey) {
        printByteCode();
        printConstPool();
    }
    return code;
}

void ByteCodeGenerator::genCode(astnode* n, bool isLValue) {
    if (n != nullptr) {
        if (n->kind == STMTNODE) {
            genStatement(n);
        } else {
            genExpression(n, isLValue);
        }
        genCode(n->next, false);
    }
}

void ByteCodeGenerator::genStatement(astnode* n) {
    switch (n->stmt) {
        case DEF_CLASS_STMT: { emitClassDef(n);} break;
        case BLOCK_STMT:     { emitBlock(n);   } break;
        case IF_STMT:        { emitIfStmt(n);  } break;
        case LET_STMT:       { emitLet(n);     } break;
        case PRINT_STMT:     { emitPrint(n);   } break;
        case RETURN_STMT:    { emitReturn(n);  } break;
        case FOREACH_STMT:   { emitForeach(n); } break;
        case WHILE_STMT:     { emitWhile(n);   } break;
        case EXPR_STMT:      { genCode(n->left, false); } break;
        default: break;
    };
}

void ByteCodeGenerator::genExpression(astnode* n, bool isLValue) {
    switch (n->expr) {
        case CONST_EXPR:     { emitConstant(n);         } break;
        case ID_EXPR:        { emitLoad(n, isLValue); } break;
        case BIN_EXPR:       { emitBinaryOperator(n); } break;
        case UOP_EXPR:       { emitUnaryOperator(n);  } break;
        case BUILTIN_EXPR:   { emitBuiltInExpr(n); } break; 
        case LAMBDA_EXPR:    { emitLambda(n);         } break;
        case FUNC_EXPR:      { emitFunctionCall(n);   } break;
        case LISTCON_EXPR:   { emitListConstructor(n); } break;
        case HASHCON_EXPR:   { emitHashTableConstructor(n); } break;
        case SUBSCRIPT_EXPR: { emitListAccess(n, isLValue); } break;
        case FIELD_EXPR:     { emitFieldAccess(n, isLValue); } break;
        case KVPAIR_EXPR:    { genExpression(n->left, isLValue); genExpression(n->right, isLValue); }; break;
        case LIST_EXPR:      { emitListOperation(n); } break;
        case BLESS_EXPR:     { emitBlessExpr(n); } break;
        case RANGE_EXPR:     { emitRangeExpr(n); } break;
        case TERNARY_EXPR:   { emitTernaryExpr(n); } break;
        case SETCOMP_EXPR:   { emitComprehension(n); } break;
        default:
            break;
    }
}

int ByteCodeGenerator::scopeLevel() {
    return symTable.depth();
}

void ByteCodeGenerator::emit(Instruction inst, int lno) {
    if (cpos+1 == code.size()) {
        code.push_back(inst);
        cpos = code.size()-1;
    } else {
        code[cpos++] = inst;
    }
    code[cpos-1].cpos = lno;
    if (cpos > highCI)
        highCI = cpos;
}

int ByteCodeGenerator::skipEmit(int numSpaces) {
    cpos += numSpaces;
    return cpos;
}

int ByteCodeGenerator::placeHolder(int numSpaces) {
    int ret = cpos;
    cpos += numSpaces;
    return ret;
}

void ByteCodeGenerator::skipTo(int loc) {
    cpos = loc;
}

void ByteCodeGenerator::restore() {
    cpos = highCI;
}

void ByteCodeGenerator::printOperand(StackItem& operand) {
    switch (operand.type) {
        case INTEGER:
        case NUMBER: debug_log(operand.toString()); break;
        default: debug_log("."); break;
    }
}

void ByteCodeGenerator::printByteCode() {
    debug_log("Bytecode: \n");
    int addr = 0;
    for (int i = 0; i < code.size(); i++) {
        auto m = code[i];
        cout<<setw(2)<<addr<<": [0x"<<setw(2)<<m.op<<" "<<instrStr[m.op]<<" ";
        printOperand(m.operand[0]);
        debug_log(" ");
        printOperand(m.operand[1]);
        debug_log(" ]\n");
        if (m.op == halt && code[i+1].op == halt)
            break;
        addr++;
    }
    debug_log("----------------\n");
    debug_log("Symbol table: \n");
    symTable.print();
    debug_log("----------------\n");
}

void ByteCodeGenerator::printConstPool() {
    debug_log("Constant Pool: \n");
    symTable.getConstPool()->print();
    debug_log("----------------\n");
}