#include <iostream>
#include <cstring>
#include <vector>
#include <map>
#include "compile/compiler.hpp"
#include "vm/vm.hpp"
using namespace std;

#define MAJOR_VER     0
#define MINOR_VER    93
#define RELEASE_VER  'O'

void printVersion() {
    printf("Owlscript v%d.%d%c, (c) 2026 MaxGCoding.com\n", MAJOR_VER, MINOR_VER, RELEASE_VER);
}

/*void initStdLib(Compiler& compiler, VM& vm) {
    FileStringBuffer fb;
    fb.readFile("/usr/local/bin/vm/stdlib.owl");
    auto code = compiler.compile(&fb, false);
    vm.run(code, 0);
}*/

void compileAndRun(CharBuffer* buff, int verbosity, bool doOpt) {
    VM vm;
    Compiler compiler(verbosity, vm.getConstPool());
    vector<Instruction> code = compiler.compile(buff, false, doOpt);
    vm.run(code, verbosity);
}

void runScript(string filename, int verbosity, bool doOpt) {
    FileStringBuffer fb;
    fb.readFile(filename);
    compileAndRun(&fb, verbosity, doOpt);
}

void runCommand(string cmd, int verbosity, bool doOpt) {
    StringBuffer sb;
    sb.init(cmd);
    compileAndRun(&sb, verbosity, doOpt);
}

void repl(int vb, bool doOpt) {
    bool looping = true;
    StringBuffer sb;
    VM vm;
    Compiler compiler(vb, vm.getConstPool());
    unsigned int lno = 0;
    string input;
    printVersion();
    cout<<"Owlscript("<<lno++<<")> ";
    while (getline(cin, input)) {
        if (input == ".exit" || input == ".quit" || input == "^D") {
            break;
        } else {
            sb.init(input);
            vector<Instruction> code = compiler.compile(&sb, false, doOpt);
            vm.run(code, vb);
        }
        cout<<"Owlscript("<<lno++<<")> ";
    }
}

int verbosityLevel(char *str) {
    int vlev = 0;
    for (char *x = str; *x; x++)
        if (*x == 'v')
            vlev++;
    return vlev;
}

bool has_flag(char *argv, char fl) {
    for (int i = 0; argv[i]; i++) {
        if (argv[i] == fl)
            return true;
    }
    return false;
}

int main(int argc, char* argv[]) {
    srand(time(0));
    switch (argc) {
        case 1: repl(0, false); break;
        case 2: repl(verbosityLevel(argv[1]), argv[1][0] == '-' && argv[1][1] == 'o'); break;
        default:
            if (argc == 3 && argv[1][0] == '-') {
                bool doOpt = has_flag(argv[1], 'o');
                switch (argv[1][1]) {
                    case 'e': runCommand(argv[2], verbosityLevel(argv[1]), doOpt); break;
                    case 'f': runScript(argv[2], verbosityLevel(argv[1]), doOpt); break;
                    default: break;
                }
            }
    }
    return 0;
}