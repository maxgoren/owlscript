#ifndef control_flow_graph
#define control_flow_graph
#include <iomanip>
#include <iostream>
#include <map>
#include <list>
#include <vector>
#include "scopingst.hpp"
#include "../vm/instruction.hpp"
using namespace std;

struct BasicBlock {
    int func_level;
    int start_index;
    int fin_index;
    vector<BasicBlock*> predeccesors;
    vector<BasicBlock*> successors;
    vector<BasicBlock*> call_targets;
    BasicBlock(int s = -1, int f = -1) : start_index(s), fin_index(f), func_level(0) { }
};


class CFG {
    private:
        vector<BasicBlock> blocks;
        void makeBlocks(vector<Instruction>& codepage) {
            set<int> leaders = {0};
            for (int i = 0; i < codepage.size(); i++) {
                switch (codepage[i].op) {
                    case defstruct:
                    case defun: leaders.insert(i);
                                break;
                    case jump:  leaders.insert(codepage[i].operand[0].intval); 
                                leaders.insert(i+1);
                                break;
                    case brf:   leaders.insert(codepage[i].operand[0].intval); 
                                leaders.insert(i+1); 
                                break;
                    case endstruct:
                    case retval:
                    case retfun:
                    case halt:   leaders.insert(i+1); 
                                 break;
                    default:
                        break;
                }
                if (i+1 < codepage.size() && codepage[i].op == halt && codepage[i+1].op == halt)
                    break;
            }
            vector<int> tmp;
            for (auto m : leaders) tmp.push_back(m); 
            for (int i = 0; i < tmp.size()-1; i++)
                blocks.push_back({tmp[i], tmp[i+1]-1});
        }
        BasicBlock* findBlock(int target) {
            for (int j = 0; j < blocks.size(); j++) {
                if (target >= blocks[j].start_index && target <= blocks[j].fin_index) {
                    return &blocks[j];                    
                }
            }
            return nullptr;
        }
        void addInterBlockEdges(vector<Instruction>& codepage, ScopingST& st) {
            for (int i = 0; i < blocks.size(); i++) {
                switch (codepage[blocks[i].fin_index].op) {
                    case brf:   {
                        int target = codepage[blocks[i].fin_index].operand[0].intval;
                        auto block = findBlock(target);
                        blocks[i].successors.push_back(block);
                        block->predeccesors.push_back(&(blocks[i]));
                        if (i+1 < blocks.size()) {
                            blocks[i].successors.push_back(&(blocks[i+1]));
                            blocks[i+1].predeccesors.push_back(&(blocks[i]));
                        }
                    } break;
                    case jump:  {
                        int target = codepage[blocks[i].fin_index].operand[0].intval;
                        auto block = findBlock(target);
                        blocks[i].successors.push_back(block);
                        block->predeccesors.push_back(&(blocks[i]));
                    } break;
                    case halt:
                    case endstruct:
                    case retval:
                    case retfun: break;
                    default: {
                        if (i+1 < blocks.size()) {
                            blocks[i].successors.push_back(&(blocks[i+1]));
                            blocks[i+1].predeccesors.push_back(&(blocks[i]));
                        }
                    } break;
                }
            }
        }
        void addInterProcedureEdges(vector<Instruction>& codepage, ScopingST& st) {
            for (int i = 0; i < blocks.size(); i++) {
                for (int j = blocks[i].start_index; j <= blocks[i].fin_index; j++) {
                    switch (codepage[j].op) {
                        case brf:   {
                            if (j != blocks[i].fin_index) {
                                int target = codepage[j].operand[0].intval;
                                auto block = findBlock(target);
                                if (block != nullptr) {
                                    blocks[i].call_targets.push_back(block);
                                    block->predeccesors.push_back(&(blocks[i]));
                                }
                                if (i+1 < blocks.size()) {
                                    blocks[i].successors.push_back(&(blocks[i+1]));
                                    blocks[i+1].predeccesors.push_back(&(blocks[i]));
                                }
                            }
                        } break;
                        case jump:  {
                        if (j != blocks[i].fin_index) {
                            int target = codepage[j].operand[0].intval;
                            auto block = findBlock(target);
                            if (block != nullptr) {
                                blocks[i].call_targets.push_back(block);
                                block->predeccesors.push_back(&(blocks[i]));
                            }
                        }
                        } break;
                    case mkclosure:
                        case tcall:
                        case call: {
                            if (codepage[j].operand[0].intval >= 0) {
                            auto clsr = st.getConstPool()->get(codepage[j].operand[0].intval);
                            if (clsr.type == OBJECT && clsr.objval->type == CLOSURE) {
                                int target = clsr.objval->closure->func.start_ip;
                                auto block = findBlock(target);
                                if (block != nullptr) {
                                    blocks[i].call_targets.push_back(block);
                                    block->predeccesors.push_back(&(blocks[i]));
                                }
                            } 
                        }
                        } break;
                        default:
                            break;
                    }
                }
            }
        }
        void addEdges(vector<Instruction>& codepage, ScopingST& st) {
            addInterBlockEdges(codepage, st);
            addInterProcedureEdges(codepage, st);
        }
        list<BasicBlock*> rpo;
        void dfs(BasicBlock* block, int d, set<BasicBlock*>& seen) {
            seen.insert(block);
            for (auto nx : block->successors) {
                if (!seen.count(nx))
                    dfs(nx, d+1, seen);
            }
            for (int i = 0; i < d; i++) cout<<" ";
            cout<<block->start_index<<" - "<<block->fin_index<<endl;
            rpo.push_front(block);
        }
    public:
        CFG() {

        }
        void doIt(vector<Instruction>& codepage, ScopingST& st) {
            makeBlocks(codepage);
            cout<<"Blocks: \n";
            int funclev = 0;
            for (int i = 0; i < blocks.size(); i++) {
                cout<<blocks[i].start_index<<" - "<<blocks[i].fin_index<<", "<<funclev<<endl;
                for (int j = blocks[i].start_index; j <= blocks[i].fin_index; j++) {
                    switch (codepage[j].op) {
                        case defstruct:
                        case defun: funclev++; break;
                        case endstruct:
                        case retfun: funclev--; break;
                        default:
                            break;
                    }
                    blocks[i].func_level = funclev;
                }
            }
            cout<<endl;
            addEdges(codepage, st);
            vector<BasicBlock*> ordered;
            modifiedRPO(ordered);
            reMapNewBlocks(codepage, ordered, st.getConstPool());
        }
        void modifiedRPO(vector<BasicBlock*>& ordered) {
            cout<<"DFS: \n";
            set<BasicBlock*> visited_func;
            queue<BasicBlock*> funcent;
            funcent.push(&blocks[0]);
            visited_func.insert(&blocks[0]);
            while (!funcent.empty()) {
                BasicBlock* curr = funcent.front(); funcent.pop();
                rpo.clear();
                set<BasicBlock*> seen;
                dfs(curr, 0, seen);
                for (BasicBlock* b : rpo) {
                    ordered.push_back(b);
                    for (BasicBlock* c : b->call_targets) {
                        if (!visited_func.count(c)) {
                            visited_func.insert(c);
                            funcent.push(c);
                        }
                    }
                }
            }
        }
        void reMapNewBlocks(vector<Instruction>& codepage, vector<BasicBlock*>& ordered, ConstPool* cp) {
            cout<<"New Blocks Order: \n";
            vector<Instruction> reordered;
            auto it = ordered.begin();
            vector<int> idx_old_to_new(codepage.size(), 0);
            while (it != ordered.end()) {
                BasicBlock* curr = *it++;
                cout<<curr->start_index<<" - "<<curr->fin_index<<"\n--------------------\n";
                for (int i = curr->start_index; i <= curr->fin_index; i++) {
                    reordered.push_back(codepage[i]);
                    idx_old_to_new[i] = reordered.size()-1;
                }
            }   
            retargetBranches(reordered, idx_old_to_new, cp);
            int i = 0, j = 0;
            vector<int> final_order(codepage.size(), 0);
            codepage.clear();
            codepage.resize(reordered.size());
            while (i < reordered.size()) {
                if (reordered[i].op == nop) {
                    i++;
                    codepage.resize(codepage.size()-1);
                } else {
                    final_order[i] = j;
                    codepage[j++] = reordered[i++];
                }
            }
            retargetBranches(codepage, final_order, cp);
        }
        void retargetBranches(vector<Instruction>& reordered, vector<int> idx_old_to_new, ConstPool* cp) {
            for (int i = 0; i < reordered.size(); i++) {
                switch (reordered[i].op) {
                    case brf:
                    case jump: {
                        int newTarget = idx_old_to_new[reordered[i].operand[0].intval];
                        if (newTarget == i+1) {
                            reordered[i].op = nop;
                            reordered[i].operand[0].intval = newTarget;
                        } else {
                            reordered[i].operand[0].intval = newTarget;
                        }
                    }    break;
                    case mkclosure: cp->get(reordered[i].operand[0].intval).objval->closure->func.start_ip = idx_old_to_new[cp->get(reordered[i].operand[0].intval).objval->closure->func.start_ip];
                        break;
                    default:
                    break;
                };
            }
        }
};

#endif