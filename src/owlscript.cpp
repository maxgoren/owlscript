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

void prompt(unsigned int& lno) {
    cout<<"Owlscript("<<lno++<<")> ";
}

void compileAndRun(CharBuffer* buff, int verbosity, bool doOpt, vector<string> args) {
    VM vm;
    Compiler compiler(verbosity, vm.getConstPool());
    vector<Instruction> code = compiler.compile(buff, false, doOpt, args);
    vm.run(code, verbosity);
}

void runScript(string filename, int verbosity, bool doOpt, vector<string> args) {
    FileStringBuffer fb;
    fb.readFile(filename);
    compileAndRun(&fb, verbosity, doOpt, args);
}

void runCommand(string cmd, int verbosity, bool doOpt) {
    StringBuffer sb;
    sb.init(cmd);
    compileAndRun(&sb, verbosity, doOpt, vector<string>());
}

void repl(int vb, bool doOpt, vector<string> args) {
    bool looping = true;
    StringBuffer sb;
    VM vm;
    Compiler compiler(vb, vm.getConstPool());
    unsigned int lno = 0;
    string input;
    printVersion();
    prompt(lno);
    while (getline(cin, input)) {
        if (input == ".exit" || input == ".quit" || input == "^D") {
            break;
        } else if (input.empty()) {
            prompt(lno);
            continue;
        } else {
            sb.init(input);
            vector<Instruction> code = compiler.compile(&sb, false, doOpt, args);
            vm.run(code, vb);
        }
        prompt(lno);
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
    vector<string> args;
    switch (argc) {
        case 1: repl(0, false, args); break;
        case 2: repl(verbosityLevel(argv[1]), argv[1][0] == '-' && argv[1][1] == 'o', args); break;
        default:
            break;
    }
    if (argc >= 3) {
        for (int i = 0; i < argc; i++) {
            args.push_back(argv[i]);
        }
        if (argv[1][0] == '-') {
            bool doOpt = has_flag(argv[1], 'o');
            if (has_flag(argv[1], 'e')) {
                runCommand(argv[2], verbosityLevel(argv[1]), doOpt);
            } else if (has_flag(argv[1], 'f')) {
                runScript(argv[2], verbosityLevel(argv[1]), doOpt, args);
            } else {
                repl(verbosityLevel(argv[1]), doOpt, args);
            }
        } else {
            repl(0, false, args);
        }
    }
    return 0;
}