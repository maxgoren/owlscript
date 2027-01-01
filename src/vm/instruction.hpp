#ifndef instruction_hpp
#define instruction_hpp
#include "stackitem.hpp"

enum VMInstruction {
    ldrand, ldconst,
    ldfield, ldidx,
    ldglobal, ldlocal,
    ldupval, ldaddr, 
    stglobal, stlocal, 
    stupval, stfield,
    ldupval1,ldupval2,
    stupval1,stupval2, 
    stidx, dup, popstack,
    tcall, call, retval, entblk, retblk, 
    jump, brf, incr, decr, inclocal, incglobal, incupval, 
    declocal, decglobal, decupval, floorval, sqrtval,
    binop, unop, defun, retfun, invoke_method,
    defstruct,endstruct, mkclosure, mkstruct, mkrange,
    mklist, mkhmap, list_append, list_push, list_len,
    list_pop, hmap_fast_insert, print, newline, nop, halt
};

static const string instrStr[] = { 
                     "ldrand", "ldconst", "ldfield", "ldidx", "ldglobal", "ldlocal", "ldupval", "ldaddr", 
                     "stglobal", "stlocal", "stupval", "stfield", "ldupval1","ldupval2","stupval1","stupval2", "stidx", 
                     "dup", "popstack", "tcall", "call", "retval", "entblk", "retblk", "jump", "brf", 
                     "incr", "decr","inclocal", "incglobal", "incupval", "declocal", "decglobal", "decupval", 
                     "floorval","sqrtval", "binop", "unop",
                     "defun", "retfun", "invoke", "defstruct", "endstruct", "mkclosure", "mkstruct", "mkrange", "mklist", "mkhmap", 
                     "list_append", "list_push", "list_len", "list_pop", "dict_fast_insert", "print", "newline", "nop", "halt"};

enum VMOperators {
    VM_ADD = 1, VM_SUB = 2, VM_MUL = 3, VM_DIV = 4, 
    VM_MOD=5, VM_LT=7, VM_GT=8, VM_EQU=9, VM_NEQ=10,
    VM_NEG = 11, VM_LTE = 12, VM_GTE = 13, VM_LOGIC_AND = 14,
    VM_LOGIC_OR = 15, VM_REGEX = 16
};

struct Instruction {
    int cpos;
    VMInstruction op;
    StackItem operand[3];
    Instruction(VMInstruction instr, StackItem val, StackItem val2, StackItem val3) : op(instr) { operand[0] = val; operand[1] = val2; operand[2] = val3; cpos = 0; } 
    Instruction(VMInstruction instr, StackItem val, StackItem val2) : op(instr) { operand[0] = val; operand[1] = val2;  cpos = 0; }
    Instruction(VMInstruction instr, StackItem val) : op(instr) { operand[0] = val; cpos = 0; }
    Instruction(VMInstruction instr = halt) : op(instr) { cpos = 0; }
};

#endif