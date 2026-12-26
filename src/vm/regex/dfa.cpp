#include <iostream>
#include "dfa.hpp"
#include "compile_dfa.hpp"
using namespace std;

PatternMatcher::PatternMatcher() { 
    match_to = 0;
    match_from = 0;
}

PatternMatcher::~PatternMatcher() { 
    for (auto& [name, pattern] : cached_patterns) {
        delete pattern;
    }
}

string PatternMatcher::checkMatched(bool isAnchored, string text, string matched) {
    if (matched.empty()) {
        matched = text.substr(match_from, (match_to-match_from));
    } else if (match_to-match_from > matched.length()) {
        matched = text.substr(match_from, (match_to-match_from));
    }
    if (isAnchored && match_to != text.length()-1) {
        matched.clear();
        match_to = 0;
    }
    return matched;
}

string PatternMatcher::match(DFA* dfa, string text) {
    DFAState* state = dfa->states[0];
    string matched;
    match_to = 0, match_from = 0;
    for (int i = 0; i < text.length(); i++) {
        DFAState* next = nullptr;
        int sidx = state->trans[text[i]];
        if (sidx > -1 && sidx < 256)
            next = dfa->states[sidx];
        if (next == nullptr && !dfa->starting_anchored) {
            match_from = i+1;
            state = dfa->states[0];
        } else if (next != nullptr && next->accepting) {
            match_to = i+1;
            state = next;
            matched = checkMatched(dfa->ending_anchored, text, matched);
        } else if (next != nullptr) {
            state = next;
        } else {
            break;
        }
    }
    return matched;
}

string PatternMatcher::matchString(string text, string pattern) {
    if (cached_patterns.find(pattern) == cached_patterns.end()) {
        DFA* dfa = DFACompiler().re2dfa(pattern, false);
        cached_patterns.insert(make_pair(pattern, dfa));
    }
    return match(cached_patterns[pattern], text);
}