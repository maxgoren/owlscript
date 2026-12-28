#ifndef actions_hpp
#define actions_hpp
#include <algorithm>
#include <vector>
#include "ast.hpp"
#include "semanticrecord.hpp"
using namespace std;

astnode* mkNum(vector<SemanticRecord>& a) {
    a[0]->kind = EXPRNODE; 
    a[0]->expr = CONST_EXPR; 
    return a[0].release(); 
}

astnode* pass(vector<SemanticRecord>& a) {
    return a[1].release();
}

astnode* mkId(vector<SemanticRecord>& a) {
    a[0]->kind = EXPRNODE; 
    a[0]->expr = ID_EXPR; 
    return a[0].release();
}

astnode* mkString(vector<SemanticRecord>& a) {
    a[0]->kind = EXPRNODE; 
    a[0]->expr = CONST_EXPR; 
    return a[0].release(); 
}

astnode* mkExprStmt(vector<SemanticRecord>& reducing) {
    reducing[1]->kind = STMTNODE;
    reducing[1]->stmt = EXPR_STMT;
    reducing[1]->left = reducing[0].release();
    return reducing[1].release();
}

astnode* mkbinop(vector<SemanticRecord>& reducing) {
    astnode* nn = reducing[1].release();
    nn->kind = EXPRNODE; nn->expr = BIN_EXPR;
    nn->left = reducing[0].release();
    nn->right = reducing[2].release();
    if (nn->token.getSymbol() == TK_RANGE) nn->expr = RANGE_EXPR;
    return nn; 
}
astnode* unary(vector<SemanticRecord>& reducing) {
    astnode* nn = nullptr;
    if (reducing[0]->token.getSymbol() == TK_NOT || reducing[0]->token.getSymbol() == TK_SUB) {
        nn = reducing[0].release();
        nn->kind = EXPRNODE; nn->expr = UOP_EXPR;
        nn->left = reducing[1].release();
    } else if (reducing[1]->token.getSymbol() == TK_INCREMENT || reducing[1]->token.getSymbol() == TK_DECREMENT) {
        nn = reducing[1].release();
        nn->kind = EXPRNODE; nn->expr = UOP_EXPR;
        nn->left = reducing[0].release();
    }
    return nn;
}

astnode* mkProg(vector<SemanticRecord>& reducing) {
    if (reducing[0]->token.getString() == "Epsilon") {
        return reducing[1].release();
    }
    reducing[0]->next = reducing[1].release();
    return reducing[0].release();
}

astnode* mkList(vector<SemanticRecord>& reducing) {
    if (reducing[0]->token.getSymbol() == TK_LPAREN && (reducing[1]->token.getSymbol() == TK_RPAREN || reducing[1]->token.getString() == "Epsilon")) {
        return  reducing[0].release();
    }
    for (int i = 1; i < reducing.size(); i++) {
            if (reducing[i]->token.getString() != "Epsilon" && reducing[i]->token.getSymbol() != TK_COMMA) {
                astnode* itr = reducing[0].get();
                while (itr->next) itr = itr->next;
                itr->next = reducing[i].release();
            } else {
                reducing[i]->next = nullptr;
                reducing[i]->left = nullptr;
                reducing[i]->right = nullptr;
            }
    }
    return reducing[0].release();
}

astnode* mkPrint(vector<SemanticRecord>& reducing) {
    astnode* nn = reducing[0].release();
    nn->kind = STMTNODE; nn->stmt = PRINT_STMT;
    nn->left = reducing[1].release();
    return nn;
}

astnode* mkIf(vector<SemanticRecord>& reducing) {
    astnode* nn = reducing[0].release();
    nn->kind = STMTNODE; nn->stmt = IF_STMT;
    nn->left = reducing[2].release();
    if (reducing[5]->token.getString() == "Epsilon") {
        nn->right = reducing[4]->left;
        reducing[4]->left = nullptr;
    } else {
        reducing[5]->left = reducing[4]->left;
        nn->right = reducing[5].release();
        reducing[4]->left = nullptr;
    }
    return nn;
}

astnode* mkElse(vector<SemanticRecord>& reducing) {
    astnode* nn = reducing[0].release();
    nn->kind = STMTNODE; nn->stmt = ELSE_STMT;
    if (reducing[1]->token.getSymbol() == TK_IF) {
        nn->right = reducing[1].release();
    } else {
        nn->right = reducing[1]->left;
        reducing[1]->left = nullptr;
    }
    return nn;
}

astnode* mkTern(vector<SemanticRecord>& reducing) {
    astnode* nn = reducing[1].release();
    nn->kind = EXPRNODE; nn->expr = TERNARY_EXPR;
    reducing[3]->kind = STMTNODE; reducing[3]->stmt = ELSE_STMT;
    nn->left = reducing[0].release();
    nn->right = reducing[3].release();
    nn->right->left = reducing[2].release();
    nn->right->right = reducing[4].release();
    return nn;
}

astnode* mkWhile(vector<SemanticRecord>& reducing) {
    astnode* nn = reducing[0].release();
    nn->kind = STMTNODE; nn->stmt = WHILE_STMT;
    nn->left = reducing[2].release();
    nn->right = reducing[4]->left;
    reducing[4]->left = nullptr;
    return nn;
}

astnode* mkFor(vector<SemanticRecord>& reducing) {
    astnode* nn = reducing[0].release();
    nn->kind = STMTNODE;
    nn->stmt = FOREACH_STMT;
    nn->left = reducing[2].release();
    nn->right = reducing[4]->left;
    reducing[4]->left = nullptr;
    return nn;
}

astnode* mkOf(vector<SemanticRecord>& reducing) {
    astnode* nn = reducing[1].release();
    nn->kind = EXPRNODE;
    nn->expr = ITERATOR_EXPR;
    reducing[0]->kind = EXPRNODE;
    reducing[0]->expr = ID_EXPR;
    nn->left = reducing[0].release();
    nn->right = reducing[2].release();
    return nn;
}

astnode* mkBlock(vector<SemanticRecord>& reducing) {
    astnode* nn = reducing[0].release();
    nn->kind = STMTNODE; nn->stmt = BLOCK_STMT;
    nn->left = reducing[1].release();
    return nn;
}

astnode* mkStmtList(vector<SemanticRecord>& reducing) {
    astnode* nn = reducing[0].release();
    nn->kind = STMTNODE; nn->stmt = STMT_LIST;
    nn->left = reducing[1].release();
    return nn;
}

astnode* mkCall(vector<SemanticRecord>& reducing) {
    astnode* nn = reducing[1].release();
    nn->kind = EXPRNODE;
    nn->expr = FUNC_EXPR;
    nn->left = reducing[0].release();
    if (nn->left->kind == TEMP_NODE) {
        nn->left->expr = ID_EXPR;
    }
    nn->left->kind = EXPRNODE;
    if (reducing[2]->token.getString() != "Epsilon") {
        nn->right = reducing[2].release();
    } else {
        nn->right = nullptr;
    }
    return nn;
}

astnode* mkLet(vector<SemanticRecord>& reducing) {
    reducing[0]->kind = STMTNODE;
    reducing[0]->stmt = LET_STMT;
    reducing[0]->left = reducing[1].release();
    if (reducing[0]->left->expr != BIN_EXPR) {
        reducing[0]->left->kind = EXPRNODE;
        reducing[0]->left->expr = ID_EXPR;
    }
    return reducing[0].release();
}

astnode* mkRet(vector<SemanticRecord>& reducing) {
    reducing[0]->kind = STMTNODE;
    reducing[0]->stmt = RETURN_STMT;
    reducing[0]->left = reducing[1].release();
    return reducing[0].release();
}


astnode* mkFunc(vector<SemanticRecord>& reducing) {
    astnode* ls = new astnode(LET_STMT, reducing[1]->token);
    astnode* nn = reducing[0].release();
    nn->kind = EXPRNODE;
    nn->expr = LAMBDA_EXPR;
    if (reducing.size() == 6) {
        if( reducing[3]->token.getString() == "Epsilon") {
            nn->left = nullptr;
        } else {
            nn->left = reducing[3].release();
        }
        nn->right = reducing[5]->left;
        reducing[5]->left = nullptr;
        for (auto m = nn->right; m != nullptr; m = m->next) {
            if (m->token.getSymbol() == TK_LET) {
                if (m->left->expr != BIN_EXPR && m->left->expr != ID_EXPR) {
                    m->left->kind = EXPRNODE;
                    m->left->expr = ID_EXPR;
                }
            }
        }
        astnode* res = new astnode(BIN_EXPR, Token(TK_ASSIGN, ":="));
        res->left = reducing[1].release();
        res->left->kind = EXPRNODE;
        res->left->expr = ID_EXPR;
        nn->token.setString(res->left->token.getString());
        res->right = nn;
        ls->left = res;
        nn = ls;
    } 
    return nn;
}

astnode* mkStruct(vector<SemanticRecord>& reducing) {
    astnode* nn = reducing[0].release();
    nn->kind = STMTNODE;
    nn->stmt = DEF_CLASS_STMT;
    reducing[1]->kind = EXPRNODE;
    reducing[1]->expr = ID_EXPR;
    nn->left = reducing[1].release();
    nn->right = reducing[2]->left;
    reducing[2]->left = nullptr;
    return nn;
}

astnode* mkInstance(vector<SemanticRecord>& reducing) {
    astnode* nn = reducing[0].release();
    nn->kind = EXPRNODE;
    nn->expr = BLESS_EXPR;
    nn->left = reducing[1].release();
    nn->left->kind = EXPRNODE;
    nn->left->expr = ID_EXPR;
    if (reducing[3]->token.getString() != "Epsilon") {
        nn->right = reducing[3].release();
    }
    return nn;
}

astnode* mkLambda(vector<SemanticRecord>& reducing) {
    astnode* nn = reducing[0].release();
    nn->kind = EXPRNODE;
    nn->expr = LAMBDA_EXPR;
    nn->token.setString("lambda");
    if (reducing[1]->token.getString() != "Epsilon")
        nn->left = reducing[1].release();
    nn->right = reducing[4]->left;
    reducing[4]->left = nullptr;
    for (auto m = nn->right; m != nullptr; m = m->next) {
        if (m->token.getSymbol() == TK_LET) {
            m->left->kind = EXPRNODE;
            m->left->expr = ID_EXPR;
        }
    }
    return nn;
}

astnode* mkSubscript(vector<SemanticRecord>& reducing) {
    astnode* nn = reducing[1].release();
    nn->kind = EXPRNODE; nn->expr = SUBSCRIPT_EXPR;
    nn->left = reducing[0].release();
    nn->right = reducing[2].release();
    return nn;
}

astnode* mkDotted(vector<SemanticRecord>& reducing) {
    astnode* nn = reducing[1].release();
    nn->kind = EXPRNODE;
    nn->expr = FIELD_EXPR;
    astnode* ll = reducing[0].release();
    astnode* rr = reducing[2].release(); 
    nn->left = ll;
    nn->right = rr;
    return nn;
}

astnode* mkListCon(vector<SemanticRecord>& reducing) {
    reducing[0]->kind = EXPRNODE;
    reducing[0]->expr = LISTCON_EXPR;
    if (reducing[1]->token.getString() == "Epsilon") {
        reducing[0]->left = nullptr;
    } else {
        reducing[0]->left = reducing[1].release();
    }
    return reducing[0].release();
}

astnode* mkHashCon(vector<SemanticRecord>& reducing) {
    reducing[0]->kind = EXPRNODE;
    reducing[0]->expr = HASHCON_EXPR;
    if (reducing[2]->token.getString() == "Epsilon") {
        reducing[0]->left = nullptr;
    } else {
        reducing[0]->left = reducing[2].release();
    }   
    return reducing[0].release();
}

astnode* mkKVPair(vector<SemanticRecord>& reducing) {
    reducing[1]->kind = EXPRNODE;
    reducing[1]->expr = KVPAIR_EXPR;
    reducing[1]->left = reducing[0].release();
    reducing[1]->right = reducing[2].release();
    return reducing[1].release();
}

astnode* mkSetComp(vector<SemanticRecord>& reducing) {
    astnode* nn = reducing[1].get();
    if (nn->token.getSymbol() == TK_IF && reducing[0]->token.getSymbol() == TK_AS) {
        auto it = reducing[0]->right;
        while (it->next != nullptr) it = it->next;
        it->next = reducing[2].release();
        nn = reducing[0].release();
    } else {
        nn = reducing[1].release();
        nn->left = reducing[0].release();
        nn->right = reducing[2].release();
    }
    nn->kind = EXPRNODE;
    nn->expr = SETCOMP_EXPR;
    return nn;
}

astnode* mkConst(vector<SemanticRecord>& reducing) {
    reducing[0]->kind = EXPRNODE;
    reducing[0]->expr = CONST_EXPR;
    return reducing[0].release();
}

astnode* mkImport(vector<SemanticRecord>& reducing) {
    reducing[0]->kind = STMTNODE;
    reducing[0]->stmt = IMPORT_STMT;
    reducing[1]->kind = EXPRNODE;
    reducing[1]->expr = ID_EXPR;
    reducing[0]->left = reducing[1].release();
    return reducing[0].release();
}

astnode* mkRandom(vector<SemanticRecord>& reducing) {
    astnode* nn = reducing[0].release();
    nn->kind = EXPRNODE;
    nn->expr = CONST_EXPR;
    if (reducing[2]->token.getString() != "Epsilon")
        nn->left = reducing[2].release();
    return nn;
}

astnode* mkBuiltin(vector<SemanticRecord>& reducing) {
    astnode* nn = reducing[0].release();
    nn->kind = EXPRNODE;
    nn->expr = BUILTIN_EXPR;
    if (reducing[2]->token.getString() != "Epsilon")
        nn->left = reducing[2].release();
    return nn;
}

#endif