#include <algorithm>
#include "parser.hpp"
#include "../util/console_log.hpp"
using namespace std;

Token& Parser::current() {
    if (tpos < tokens.size() && tokens[tpos].getSymbol() == TK_OPEN_COMMENT) {
        advance();
    }
    if (tpos >= tokens.size() || tokens[tpos].getSymbol() == TK_EOI) return haltToken;
    return tokens[tpos];
}
void Parser::advance() {
    if (tpos < tokens.size() && tokens[tpos].getSymbol() == TK_OPEN_COMMENT) {
        while (tpos < tokens.size() && tokens[tpos].getSymbol() != TK_CLOSE_COMMENT)
            tpos++;
    }
    tpos++;    
}

int Parser::getNext(const int *table[], int state, int sym, int maxrow) {
    if (state > -1 && state < maxrow) {
        int N = table[state][0];
        for (int i = 1; i < 2*N+1; i+=2) {
            if (table[state][i] == sym || sym == TK_EOI && table[state][i] == DOLLARACCEPT) {
                return i+1;
            }
        }
    }
    return PARSE_ERR;
}

Parser::Parser(bool loud) {
    debug_noise = loud;
}

void Parser::doShift(int next) {
    if (debug_noise) debug_log("SHIFT "+current().getString()+"\n");
    st.push(next);
    semStack.emplace(new astnode(current()));
    advance();
}

vector<SemanticRecord> Parser::removeFromStack(int numSym) {
    vector<SemanticRecord> tmp(numSym);
    for (int i = numSym-1; i >= 0; i--) {
        st.pop();
        if (!semStack.empty()) {
            if (semStack.top()->token.getString() != "<nil>") {
                tmp[i] = move(semStack.top());
            }
            semStack.pop();
        } else {
            display_err("Uh oh: Semantic Stack and Parse Stack have diverged");
        }
    }
    return tmp;
}

void Parser::reduceBy(Production& X) {
    if (debug_noise) { debug_log("REDUCE "+string(nonTermAsStr[X.lhs-DOLLARACCEPT])+"\n"); }
    vector<SemanticRecord> tmp = removeFromStack(X.rhs.size());
    if (!X.actsym.empty()) {
        if (debug_noise) { debug_log("And do: "+X.actsym+"\n"); }
        auto func = actions.at(X.actsym.substr(1));
        semStack.emplace(move(func(tmp)));
        if (debug_noise) { preorder(semStack.top().get(), 1); }
    } else {
        if (X.rhs.empty()) {
            semStack.emplace(new astnode(Token(TK_EOI, "Epsilon")));
        } else {
            semStack.push(move(tmp.front()));
        }
    }
}

void Parser::doReduce(int next) {
    Production X = prod[abs(next)];
    reduceBy(X);
    next = st.empty() ? PARSE_ERR:getNext(goTab, st.top(), X.lhs, mgc_pgen_num_goTab_rows);
    if (next != PARSE_ERR) {
        st.push(goTab[st.top()][next]);
    }
}

void Parser::printCurrent(int state_num, Token& T) {
    debug_log("[ state: "+to_string(state_num)+"][ token: "+tokenStr[T.getSymbol()]+"]\n");
}

astnode* Parser::cleanUpAndAccept(bool did_panic) {
    if (did_panic) {
        cleanUpAST(semStack.top().release());
        return nullptr;
    }
    astnode* tmp = semStack.top().release();
    if (tmp->token.getString() == "Epsilon") {
        auto t = tmp;
        tmp = tmp->next;
        t->next = nullptr;
        delete t;
    }
    return tmp;
}

bool Parser::panicRecovery(int curr_state, int action, Token& curr_token) {
    if (curr_token == haltToken)
        return false;
    stack<int> st_backup;
    stack<SemanticRecord> semantic_backup;
    while (action == PARSE_ERR && !st.empty()) {
        st_backup.push(st.top());
        st.pop();
        if (!semStack.empty()) {
            semantic_backup.emplace(move(semStack.top()));
            semStack.pop();
        } else {
            break;
        }
        if (st.empty())
            break;
        curr_state = st.top();
        action = getNext(actTab, curr_state, curr_token.getSymbol(), mgc_pgen_num_actTab_rows);
    }
    if (st.empty() && action == PARSE_ERR) {
        while (!st_backup.empty()) {
            if (!semantic_backup.empty()) {
                semStack.emplace(move(semantic_backup.top())); semantic_backup.pop();
            }
            st.push(st_backup.top()); st_backup.pop();
        }
        advance();
        curr_token = current();
    }
    return action != PARSE_ERR;
}

astnode* Parser::parse(vector<Token>& tok, CharBuffer* buff) {
    tokens = tok;
    tpos = 0;
    st.push(0);
    bool did_panic = false;
    bool is_parsing = true;
    while (!st.empty() && is_parsing) {
        Token curr_token = current();
        int curr_state = st.top();
        int action = getNext(actTab, curr_state, curr_token.getSymbol(), mgc_pgen_num_actTab_rows);
        if (action != PARSE_ERR) {
            if (debug_noise) { printCurrent(curr_state, curr_token); }
            int rule = actTab[curr_state][action];
            if (rule > 0) {
                doShift(rule);
            } else if (rule < 0) {
                doReduce(rule);
            } else {
                return cleanUpAndAccept(did_panic);
            }
        } else {
            display_err("Syntax error at line "+to_string(curr_token.line())+":"+to_string(curr_token.column())+" - "+curr_token.getString());
            display_err("\t '" + buff->getLine() + "'");
            is_parsing = panicRecovery(curr_state, action, curr_token);
            did_panic = true;
        }
    }
    return nullptr;
}