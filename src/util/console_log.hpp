#ifndef console_log_hpp
#define console_log_hpp
#include <iostream>
#include <sstream>
using namespace std;

void indent(int d);
void display_err(const string& s);
void debug_log(string str);
void debug_log(string str, int level, int threshold);
void debug_log(string str, bool show);

#endif