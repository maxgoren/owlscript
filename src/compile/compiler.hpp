#ifndef compiler_hpp
#define compiler_hpp
#include <iostream>
#include <vector>
#include "../lex/lexer.hpp"
#include "../parse/parser.hpp"
#include "../vm/vm.hpp"
#include "bcgen.hpp"
#include "compiler_state.hpp"
using namespace std;

typedef vector<Instruction> ByteCode;


class Compiler {
    private:
        Lexer lexer;
        Parser parser;
        ByteCodeGenerator codeGen;
        CompilerState state;
        bool isImportStatement(astnode* ast) {
            return isStmtType(ast, IMPORT_STMT);
        }
        bool isIDExpr(astnode* ast) {
            return isExprType(ast, ID_EXPR);
        }
    public:
        Compiler(int verbosity = 0, ConstPool* pool = nullptr) {
            if (verbosity > 0) {
                lexer = Lexer(true);
                parser = Parser(true);
            } else {
                lexer = Lexer(false);
                parser = Parser(false);
            }
            codeGen.setDebug(verbosity > 0);
            codeGen.setConstPool(pool);
            state = READY;
        }
        vector<Instruction> compile(CharBuffer* buff, bool isImport, bool doOpt, vector<string> args) {
            state = LEX;
            vector<Token> tokens = lexer.lex(buff);
            if (tokens.size() > 1) {
                state = PARSE;
                astnode* ast = parser.parse(tokens, buff);
                if (ast != nullptr) {
                    while (isImportStatement(ast)) {
                        if (isIDExpr(ast->left)) {
                            string name = ast->left->token.getString();
                            name += ".owl";
                            FileStringBuffer fsb;
                            if (!fsb.readFile(name)) {
                                state = DONE;
                                return {halt};
                            }
                            compile(&fsb, true, doOpt, args);
                        }
                        auto tmp = ast;
                        ast = ast->next;
                        tmp->next = nullptr;
                        delete tmp;
                    }
                    if (ast != nullptr) {
                        state = CODE_GEN;
                        vector<Instruction> pg = codeGen.compile(ast, state, isImport, doOpt, args);
                        delete ast;
                        state = DONE;
                        return pg;
                    } else {
                        state = DONE;
                        return {halt};
                    }
                }
            }
            state = ERROR;
            display_err("\n[X] Parser Error.");
            return {halt};
        }
};

#endif