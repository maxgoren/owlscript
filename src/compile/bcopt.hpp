#ifndef bcopt_hpp
#define bcopt_hpp
#include <iomanip>
#include <iostream>
#include <set>
#include <list>
#include <vector>
#include "scopingst.hpp"
#include "../util/console_log.hpp"
#include "../vm/instruction.hpp"
using namespace std;

struct BasicBlock {
    int block_no;
    int func_level;
    int start_index;
    int end_index;
    vector<BasicBlock*> successors;
    vector<BasicBlock*> call_targets;
    BasicBlock(int bno = -1, int s = -1, int f = -1) : block_no(bno), start_index(s), end_index(f), func_level(0) { }
};


class ByteCodeOptimizer {
    private:
        bool loud;
        vector<BasicBlock> blocks;
        vector<int> blockMap;
        list<BasicBlock*> rpo;
        set<int> leaders = {0};
        vector<int> findBlockLeaders(vector<Instruction>& codepage);
        void partitionBlocks(vector<Instruction>& codepage);
        BasicBlock* findBlock(int target);
        void addCallTarget(BasicBlock* from, BasicBlock* to);
        void linkBlocks(BasicBlock* from, BasicBlock* to);
        void addInterBlockEdges(vector<Instruction>& codepage, ScopingST& st);
        void addInterProcedureEdges(vector<Instruction>& codepage, ScopingST& st);
        bool isRemoveable(vector<Instruction>& reordered, int i);
        void dfs(BasicBlock* block, int d, set<BasicBlock*>& seen);
        void visit_dfs(BasicBlock* block, set<BasicBlock*>& seen);
        void scheduleInstructions(vector<Instruction>& codepage, ScopingST& st);
        void peepholePass(vector<Instruction>& reordered, ScopingST& st, vector<int>& idxmap);
        void removeNopsAndRenumber(vector<Instruction>& reordered, ScopingST& st, vector<int>& idx_old_to_new);
        int getNewAddr(int idx, const vector<int>& idx_old_to_new, const vector<int>& final);
        void retargetConstPoolObjects(ConstPool* cp, const vector<int>& idx_old_to_new, const vector<int>& final);
        bool isTailCall(vector<Instruction>& code, int cpos, int addr);
        void buildGraph(vector<Instruction>& codepage, ScopingST& st);
    public:
        ByteCodeOptimizer(bool noisey = false) {
            loud = noisey;
        }
        void optimize(vector<Instruction>& codepage, int numInstr, ScopingST& st) {
            int starting = numInstr;
            buildGraph(codepage, st);
            scheduleInstructions(codepage, st);
            int finishing = codepage.size();
            if (loud) {
                double percent_reduced = (1-((double)finishing/(double)starting))*100;
                debug_log(to_string(starting)+" -> "+to_string(finishing)+" instructions. ("+ to_string(percent_reduced)+"% reduction)\n");
            }
        }
};

#endif