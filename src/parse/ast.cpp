#include "ast.hpp"
#include "../util/console_log.hpp"



void preorder(astnode* node, int d) {
    if (node != nullptr) {
        indent(d);
        string treenode = "[";
        switch (node->kind) {
            case EXPRNODE: treenode += exprTypeStr[node->expr]; break;
            case STMTNODE: treenode += stmtTypeStr[node->stmt]; break;
        }
        treenode += "] " + node->token.getString() + "\n";
        debug_log(treenode);
        preorder(node->left, d + 1);
        preorder(node->right, d + 1);
        preorder(node->next, d);
    }
}

void cleanUpAST(astnode* node) {
    if (node != nullptr) {
        cleanUpAST(node->next);
        cleanUpAST(node->left);
        cleanUpAST(node->right);
        if (node != nullptr)
            delete node;
    }
}

bool isStmtNode(astnode* ast) {
    return ast != nullptr && ast->kind == STMTNODE;
}

bool isExprNode(astnode* ast) {
    return ast != nullptr && ast->kind == EXPRNODE;
}

bool isExprType(astnode* ast, ExprType type) {
    return isExprNode(ast) && ast->expr == type;
}

bool isStmtType(astnode* ast, StmtType type) {
    return isStmtNode(ast) && ast->stmt == type;
}