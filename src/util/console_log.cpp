#include "console_log.hpp"

void display_err(const string& s) {
    cout<< s <<endl;
}

void indent(int d) {
    for (int i = 0; i < d; i++) cout<<" ";
}

void debug_log(string str) {
    cout<<str<<flush;
}
