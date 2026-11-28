#include "lexer.hpp"

Lexer::Lexer(bool dbg, bool compd) { noisey = dbg; compressed = compd; }

Token Lexer::makeLexToken(TKSymbol symbol, char* text, int length) {
    return Token(symbol, string(text, length));
}

int Lexer::find(int curr, char p) {
    int num_entries = 2*mgc_lexer_matrix[curr][0];
    int l = 1, r = 1 + num_entries;
    if (r%2 == 0) r--;
    while (l <= r) {
        int m = (l+r)/2;
        if (m % 2 == 0) m--;
        if (p < mgc_lexer_matrix[curr][m]) {
            r = m - 2;
        } else if (p > mgc_lexer_matrix[curr][m]) {
            l = m + 2;
        } else {
            return mgc_lexer_matrix[curr][m+1];
        }
    }
    return 0;
}


int Lexer::getNext(int state, char p) {
    if (compressed) {
        if (mgc_lexer_matrix[state] != NULL) {
            return find(state, p);   
        }
        return 0;
    }
    return mgc_lexer_matrix[state][p];
}

Token Lexer::nextToken() {
    int state = 1;
    int last_match = 0;
    int start = buffer->markStart();
    int line_start = buffer->lineNo();
    string match;
    int len = 0;
     while (!buffer->done()) {
        state = getNext(state, buffer->get());
        if (state > 0 && mgc_lex_accept[state] > -1) {
            last_match = state;
            match = buffer->sliceFromStart(len);
        }
        if (state < 1) {
            break;
        } else {
            buffer->advance();
            len++;
        }
    }
    if (last_match == 0) {
        return {TK_EOI, "error"};
    }
    return Token((TKSymbol)mgc_lex_accept[last_match], match, line_start, start);
}

bool Lexer::shouldSkip(char c) {
    return (c == ' ' || c == '\t' || c == '\r' || c == '\n'); 
}

void Lexer::skipNecessary(CharBuffer* buffer) {
    while (!buffer->done()) {
        if (shouldSkip(buffer->get())) {
            buffer->advance();
        } else {
            break;
        }
    }
}

vector<Token> Lexer::lex(CharBuffer* buff) {
    buffer = buff;
    in_comment = false;
    vector<Token> tokens;
    while (!buffer->done()) { 
        skipNecessary(buffer);
        Token next = nextToken();
        if (next.getSymbol() != TK_EOI) {
            tokens.push_back(next);
            //cout<<"Recognized: {"<<tokens.back().line()<<":"<<tokens.back().column() <<"'"<<tokenStr[next.getSymbol()]<<","<<tokens.back().getString()<<"'}"<<endl;
        } else {
            buffer->advance();
        }
    }
    tokens.push_back(Token(TK_EOI, "<fin>"));
    return tokens;
}