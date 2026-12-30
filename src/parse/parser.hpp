#ifndef lr_parser_hpp
#define lr_parser_hpp
#include <stack>
#include <climits>
#include "actions.hpp"
#include "parser_tables.hpp"
#include "ast.hpp"
#include "../util/buffer.hpp"
#include "semanticrecord.hpp"
using namespace std;

const static int PARSE_ERR = INT_MIN;

class Parser {
    private:
        stack<SemanticRecord> semStack;
        stack<int> st;
        int tpos;
        vector<Token> tokens;
        Token haltToken;
        bool debug_noise;
        Token& current();
        void advance();
        void doShift(int next);
        void doReduce(int next);
        void reduceBy(Production& X);
        void printCurrent(int state_num, Token& T);
        int getNext(const int *table[], int state, int sym, int maxrow);
        vector<SemanticRecord> removeFromStack(int numSym);
        astnode* cleanUpAndAccept(bool did_panic);
        bool panicRecovery(int curr_state, int action, Token& curr_token);
    public:
        Parser(bool loud = false) ;
        astnode* parse(vector<Token>& tokm, CharBuffer* buff);
    };

#endif