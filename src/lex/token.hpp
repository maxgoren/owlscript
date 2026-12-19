#ifndef token_hpp
#define token_hpp
#include <iostream>
#include "lexer_matrix.h"
using namespace std;

class Token {
    private:
        TKSymbol symbol;
        string strval;
        int depth;
        int lineNum;
        int colNum;
    public:
        Token(TKSymbol sym = TK_EOI, string st = "<nil>", int ln = 0, int cn = 0) : symbol(sym), strval(st), depth(-1), lineNum(ln), colNum(cn) { }
        TKSymbol getSymbol() { return symbol; }
        string getString() { return strval; }
        void setString(string s) { strval = s; }
        void setSymbol(TKSymbol s) { symbol = s; }
        int scopeLevel() { return depth; }
        void setScopeLevel(int level) { depth = level; }
        void setLineNum(int ln) { lineNum = ln; }
        void setColNum(int cn) { colNum = cn;}
        int line() { return lineNum; }
        int column() { return colNum; }
        bool operator==(const Token& token) const {
            return symbol == token.symbol && strval == token.strval;
        }
        bool operator!=(const Token& token) const {
            return !(*this==token);
        }
};

#endif