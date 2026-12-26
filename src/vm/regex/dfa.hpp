#ifndef dfa_hpp
#define dfa_hpp
#include <set>
#include <map>
using namespace std;
struct DFAState;
static const int MAX_TRANS = 256;
struct DFAState {
    int label;
    bool accepting;
    set<int> positions;
    int trans[MAX_TRANS];
    DFAState() {

    }
    DFAState(const DFAState& os) {
        label = os.label;
        positions = os.positions;
        accepting = os.accepting;
        for (int i = 0; i < MAX_TRANS; i++) {
            trans[i] = os.trans[i];
        }
    }
    ~DFAState() {
        
    }
    DFAState& operator=(const DFAState& os) {
        if (this != &os) {
            label = os.label;
            positions = os.positions;
            accepting = os.accepting;
            for (int i = 0; i < MAX_TRANS; i++) {
                trans[i] = os.trans[i];
            }            
        }
        return *this;
    }
};

struct DFA {
    bool starting_anchored;
    bool ending_anchored;
    DFAState** states;
    int num_states;
    DFA(int max_states) {
        states = new DFAState*[max_states];
        num_states = 0;
    }
    DFA(const DFA& od) {
        states = new DFAState*[od.num_states+1];
        num_states = 0;
        for (int i = 0; i < od.num_states; i++) {
            states[i] = new DFAState();
            states[i]->label = od.states[i]->label;
            states[i]->accepting = od.states[i]->accepting;
            states[i]->positions = od.states[i]->positions;
            for (int i = 0; i < MAX_TRANS; i++) {
                states[i]->trans[i] = od.states[i]->trans[i];
            }
            num_states++;
        }
    }
    void cleanup() {
        for (int i = 0; i < num_states; i++) {
            if (states[i] != nullptr)
                delete states[i];
        }
        delete [] states;
    }
    ~DFA() {
        cleanup();
    }
    DFA& operator=(const DFA& od) {
        if (this == &od)
            return *this;
        cleanup();
        states = new DFAState*[od.num_states+1];
        num_states = 0;
        for (int i = 0; i < od.num_states; i++) {
            states[i] = new DFAState();
            states[i]->label = od.states[i]->label;
            states[i]->accepting = od.states[i]->accepting;
            states[i]->positions = od.states[i]->positions;
            for (int i = 0; i < MAX_TRANS; i++) {
                states[i]->trans[i] = od.states[i]->trans[i];
            }
            num_states++;
        }
        return *this;
    }
};

class PatternMatcher {
    private:
        map<string, DFA*> cached_patterns;
        int match_to;
        int match_from;
        string checkMatched(bool anchor, string text, string match);
        string match(DFA* dfa, string text);
    public:
        PatternMatcher();
        ~PatternMatcher();
        string matchString(string pattern, string text);
};
#endif