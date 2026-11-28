#ifndef lexer_hpp
#define lexer_hpp
#include <iostream>
#include <vector>
#include "token.hpp"
#include "lexer_matrix.h"
#include "../util/buffer.hpp"
using namespace std;

class Lexer {
    private:
        bool compressed;
        CharBuffer* buffer;
        bool noisey;
        bool in_comment;
        bool shouldSkip(char ch);
        void skipNecessary(CharBuffer* buffer);
        Token makeLexToken(TKSymbol symbol, char* text, int length);
        Token nextToken();
        int find(int curr, char p);
        int getNext(int state, char p);
    public:
        Lexer(bool debug = false, bool comp = true);
        vector<Token> lex(CharBuffer* buffer);
};



#endif