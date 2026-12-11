#include "stbuilder.hpp"

StackItem nativeClock(vector<StackItem> args) {
    return StackItem((double)clock()/CLOCKS_PER_SEC);
}