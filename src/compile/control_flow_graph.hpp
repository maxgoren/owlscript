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


class ControlFlowGraph {
    private:
        bool loud;
        set<int> leaders = {0};
        vector<BasicBlock> blocks;
        list<BasicBlock*> rpo;
        void partitionBlocks(vector<Instruction>& codepage) {
            for (int i = 0; i < codepage.size(); i++) {
                switch (codepage[i].op) {
                    case jump:  leaders.insert(codepage[i].operand[0].intval); 
                                leaders.insert(i+1);
                                break;
                    case brf:   leaders.insert(codepage[i].operand[0].intval); 
                                leaders.insert(i+1); 
                                break;
                    case defstruct:
                    case defun:
                                leaders.insert(i);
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
            vector<int> tmp(leaders.begin(), leaders.end());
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
        void addCallTarget(BasicBlock* from, BasicBlock* to) {
            to->predeccesors.push_back(from);
            from->call_targets.push_back(to);
        }
        void linkBlocks(BasicBlock* from, BasicBlock* to) {
            to->predeccesors.push_back(from);
            from->successors.push_back(to);
        }
        void addInterBlockEdges(vector<Instruction>& codepage, ScopingST& st) {
            for (int i = 0; i < blocks.size(); i++) {
                switch (codepage[blocks[i].fin_index].op) {
                    case halt:
                    case defstruct:
                    case endstruct:
                    case retval:
                    case retfun: break;
                    case brf:   {
                        int target = codepage[blocks[i].fin_index].operand[0].intval;
                        auto block = findBlock(target);
                        linkBlocks(&blocks[i], block);
                        if (i+1 < blocks.size()) {
                            linkBlocks(&blocks[i], &blocks[i+1]);
                        }
                    } break;
                    case jump:  {
                        int target = codepage[blocks[i].fin_index].operand[0].intval;
                        auto block = findBlock(target);
                        linkBlocks(&blocks[i], block);
                    } break;
                    default: {
                        if (i+1 < blocks.size()) {
                            linkBlocks(&blocks[i], &blocks[i+1]);
                        }
                    } break;
                }
            }
        }
        void addInterProcedureEdges(vector<Instruction>& codepage, ScopingST& st) {
            BasicBlock* currObjDef = nullptr;
            int obj_ip = -1;
            for (int i = 0; i < blocks.size(); i++) {
                for (int j = blocks[i].start_index; j <= blocks[i].fin_index; j++) {
                    switch (codepage[j].op) {
                        case defstruct:
                            currObjDef = &blocks[i];
                            obj_ip = i;
                            break;
                        case endstruct:
                            currObjDef = nullptr;
                            obj_ip = -1;
                            break;
                        case brf:   {
                            if (j != blocks[i].fin_index) {
                                int target = codepage[j].operand[0].intval;
                                auto block = findBlock(target);
                                if (block != nullptr) {
                                    addCallTarget(&blocks[i], block);
                                }
                                if (i+1 < blocks.size()) {
                                    linkBlocks(&blocks[i], &blocks[i+1]);
                                }
                            }
                        } break;
                        case jump:  {
                            if (j != blocks[i].fin_index) {
                                int target = codepage[j].operand[0].intval;
                                auto block = findBlock(target);
                                if (block != nullptr) {
                                    linkBlocks(&blocks[i], block);
                                }
                            }
                        } break;
                        case defun: {
                            if (currObjDef != nullptr) {
                                addCallTarget(currObjDef, &blocks[i]);
                            }
                        } break;
                        case mkstruct: {
                            int idx = codepage[j].operand[0].intval;
                            auto clsr = st.getConstPool()->get(idx);
                            if (clsr.type == OBJECT && clsr.objval->type == CLASS) {
                                int target = clsr.objval->object->start_ip;
                                auto block = findBlock(target);
                                if (block != nullptr) {
                                    addCallTarget(&blocks[i], block);
                                }
                            } 
                        } break;
                        case invoke_method: {
                            auto block = findBlock(obj_ip);
                            if (block != nullptr) {
                                addCallTarget(&blocks[i], block);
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
                                        addCallTarget(&blocks[i], block);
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
        void dfs(BasicBlock* block, int d, set<BasicBlock*>& seen) {
            seen.insert(block);
            for (auto nx : block->successors) {
                if (!seen.count(nx))
                    dfs(nx, d+1, seen);
            }
            if (loud) {
                for (int i = 0; i < d; i++) cout<<" ";
                cout<<block->start_index<<" - "<<block->fin_index<<endl;
            }
            rpo.push_front(block);
        }
        void arrangeAsRPO(vector<BasicBlock*>& ordered) {
            if (loud) {
                cout<<"DFS: \n";
            }
            set<BasicBlock*> func_seen;
            queue<BasicBlock*> fq;
            fq.push(&blocks[0]);
            func_seen.insert(&blocks[0]);
            while (!fq.empty()) {
                BasicBlock* curr = fq.front(); fq.pop();
                rpo.clear();
                set<BasicBlock*> seen;
                dfs(curr, 0, seen);
                for (BasicBlock* b : rpo) {
                    ordered.push_back(b);
                    for (BasicBlock* c : b->call_targets) {
                        if (!func_seen.count(c)) {
                            func_seen.insert(c);
                            fq.push(c);
                        }
                    }
                }
            }
        }
        bool isRemoveable(vector<Instruction>& reordered, int i) {
            return reordered[i].op == nop || 
                   reordered[i].op == defstruct || 
                   reordered[i].op == endstruct || 
                   (reordered[i].op == ldaddr && i+1 < reordered.size() && (reordered[i+1].op == stlocal || reordered[i+1].op == stglobal));
        }
        void reMapInstructions(vector<Instruction>& codepage, vector<BasicBlock*>& ordered, ScopingST& st) {
            if (loud) {
                cout<<"New Blocks Order: \n";
            }
            ConstPool* cp = st.getConstPool();
            vector<Instruction> reordered;
            auto it = ordered.begin();
            vector<int> idx_old_to_new(codepage.size(), 0);
            set<int> new_leaders;
            while (it != ordered.end()) {
                BasicBlock* curr = *it++;
                if (loud) cout<<curr->start_index<<" - "<<curr->fin_index<<"\n--------------------\n";
                for (int i = curr->start_index; i <= curr->fin_index; i++) {
                    reordered.push_back(codepage[i]);
                    idx_old_to_new[i] = reordered.size()-1;
                }
                new_leaders.insert(idx_old_to_new[curr->start_index]);
            }   
            leaders = new_leaders;
            retargetBranchInstructions(reordered, idx_old_to_new);
            retargetConstPoolObjects(cp, idx_old_to_new);
            codepage.swap(reordered);
            squeeze(codepage, st);
        }
        void squeeze(vector<Instruction>& reordered, ScopingST& st) {
            int i = 0, j = 0;
            vector<Instruction> codepage;
            vector<int> final_order(reordered.size(), 0);
            set<int> new_leaders;
            codepage.resize(reordered.size());
            while (i < reordered.size()) {
                final_order[i] = j;
                if (isRemoveable(reordered, i)) {
                    i++;
                    codepage.resize(codepage.size()-1);
                } else {
                    codepage[j++] = reordered[i++];
                }
            }
            for (auto m : leaders) {
                new_leaders.insert(final_order[m]);
            }
            leaders = new_leaders;
            retargetBranchInstructions(codepage, final_order);
            retargetConstPoolObjects(st.getConstPool(), final_order);
            reordered.swap(codepage);
        }
        bool isTailCall(vector<Instruction>& code, int cpos, int addr) {
            int i = cpos;
            int nest = 0;
            while (--i > 0) {
                if (code[i].op == retfun) nest++;
                else if (code[i].op == defun && i != addr) nest--;
                if (code[i].op == defun && i == addr)
                    return nest == 0;
            }
            return false;
        }
        void retargetBranchInstructions(vector<Instruction>& reordered, vector<int> idx_old_to_new) {
            for (int i = 0; i < reordered.size(); i++) {
                if (reordered[i].op == jump || reordered[i].op == brf) {
                    int newTarget = idx_old_to_new[reordered[i].operand[0].intval];
                    if (newTarget == i+1) {
                        reordered[i].op = nop;
                    } else {
                        reordered[i].operand[0].intval = newTarget;
                    }
                }
            }
        }
        void retargetConstPoolObjects(ConstPool* cp, vector<int> idx_old_to_new) {
            for (int i = 0; i < cp->size(); i++) {
                if (cp->get(i).type == OBJECT) {
                    if (cp->get(i).objval->type == CLOSURE) {
                        cp->get(i).objval->closure->func.start_ip = idx_old_to_new[cp->get(i).objval->closure->func.start_ip];
                    } else if (cp->get(i).objval->type == CLASS) {
                        cp->get(i).objval->object->start_ip = idx_old_to_new[cp->get(i).objval->object->start_ip];
                    }
                }
            }
        }
        void peepholePass(vector<Instruction>& reordered, ScopingST& st) {
            for (int i = 0; i < reordered.size(); i++) {
                //tail call elimination
                if (reordered[i].op == call && reordered[i+1].op == retval) {
                    int cpidx = reordered[i].operand[0].intval;
                    if (cpidx > -1) {
                        auto ent = st.getConstPool()->get(reordered[i].operand[0].intval);
                        if (ent.type == OBJECT && ent.objval->type == CLOSURE) {
                            int tg = ent.objval->closure->func.start_ip;
                            if (isTailCall(reordered, i, tg))
                                reordered[i].op = tcall;
                        }
                    }
                }
                if (leaders.count(i+1))
                    continue;
                //redundant store -> load sequence elimination
                if (i+1 < reordered.size() && reordered[i].op == stlocal && reordered[i+1].op == ldlocal && reordered[i].operand[0].intval == reordered[i+1].operand[0].intval) {
                    reordered[i].op = dup;
                    reordered[i].operand[0].type = NIL;
                    reordered[i+1].op = stlocal;
                    i++;
                } else if (i+1 < reordered.size() && reordered[i].op == stglobal && reordered[i+1].op == ldglobal && reordered[i].operand[0].intval == reordered[i+1].operand[0].intval) {
                    reordered[i].op = dup;
                    reordered[i].operand[0].type = NIL;
                    reordered[i+1].op = stglobal;
                    i++;
                }
                if (i+2 < reordered.size() && reordered[i].op == ldlocal && reordered[i+1].op == incr && reordered[i+2].op == stlocal) {
                    reordered[i].op = inclocal;
                    reordered[i+1].op = nop;
                    reordered[i+2].op = nop;
                    i += 2;
                } else if (i+2 < reordered.size() && reordered[i].op == ldglobal && reordered[i+1].op == incr && reordered[i+2].op == stglobal) {
                    reordered[i].op = incglobal;
                    reordered[i+1].op = nop;
                    reordered[i+2].op = nop;
                    i += 2;
                } else if (i+2 < reordered.size() && reordered[i].op == ldlocal && reordered[i+1].op == decr && reordered[i+2].op == stlocal) {
                    reordered[i].op = declocal;
                    reordered[i+1].op = nop;
                    reordered[i+2].op = nop;
                    i += 2;
                } else if (i+2 < reordered.size() && reordered[i].op == ldglobal && reordered[i+1].op == decr && reordered[i+2].op == stglobal) {
                    reordered[i].op = decglobal;
                    reordered[i+1].op = nop;
                    reordered[i+2].op = nop;
                    i += 2;
                }
                //constant folding
                if (i+2 < reordered.size() && reordered[i+2].op == binop && reordered[i].op == ldconst && reordered[i+1].op == ldconst) {
                    if (reordered[i].operand[0].type == NUMBER && reordered[i+1].operand[0].type == NUMBER) {
                        double lhs = reordered[i].operand[0].numval;
                        double rhs = reordered[i+1].operand[0].numval;
                        bool didchange = false;
                        switch (reordered[i+2].operand[0].intval) {
                            case VM_ADD: reordered[i].operand[0].numval = lhs+rhs; didchange = true; break;
                            case VM_DIV: reordered[i].operand[0].numval = lhs/rhs;didchange = true; break;
                            case VM_SUB: reordered[i].operand[0].numval = lhs-rhs; didchange = true; break;
                            case VM_MUL: reordered[i].operand[0].numval = lhs*rhs; didchange = true; break;
                            case VM_EQU: reordered[i].operand[0].boolval = lhs==rhs; didchange = true; break;
                            case VM_LT:  reordered[i].operand[0].boolval = lhs<rhs; didchange = true; break;
                            case VM_LTE: reordered[i].operand[0].boolval = lhs<=rhs; didchange = true; break;
                            case VM_GT:  reordered[i].operand[0].boolval = lhs>rhs; didchange = true; break;
                            case VM_GTE: reordered[i].operand[0].boolval = lhs>=rhs; didchange = true; break;
                            default: break;
                        }
                        if (didchange) {
                            reordered[i].op = ldconst;
                            reordered[i+1].op = nop;
                            reordered[i+2].op = nop;
                        }
                    }
                    i += 2;
                }
            }
            squeeze(reordered, st);
        }
        void markBlocksFunctionLevels(vector<Instruction>& codepage) {
            if (loud) {
                cout<<"Blocks: \n";
            }
            int funclev = 0;
            for (int i = 0; i < blocks.size(); i++) {
                if (loud) {
                    cout<<blocks[i].start_index<<" - "<<blocks[i].fin_index<<", "<<funclev<<endl;
                }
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
        }
    public:
        ControlFlowGraph(bool noisey = true) {
            loud = noisey;
        }
        void buildGraph(vector<Instruction>& codepage, ScopingST& st) {
            partitionBlocks(codepage);
            markBlocksFunctionLevels(codepage);
            addInterBlockEdges(codepage, st);
            addInterProcedureEdges(codepage, st);
        }
        void optimize(vector<Instruction>& codepage, ScopingST& st) {
            vector<BasicBlock*> ordered;        
            buildGraph(codepage, st);
            arrangeAsRPO(ordered);
            reMapInstructions(codepage, ordered, st);
            peepholePass(codepage, st);
        }
};

#endif