#ifndef bcopt_hpp
#define bcopt_hpp
#include <iomanip>
#include <iostream>
#include <map>
#include <set>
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


class ByteCodeOptimizer {
    private:
        bool loud;
        set<int> leaders = {0};
        vector<BasicBlock> blocks;
        list<BasicBlock*> rpo;
        vector<int> findBlockLeaders(vector<Instruction>& codepage) {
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
            return vector<int>(leaders.begin(), leaders.end());
        }
        void partitionBlocks(vector<Instruction>& codepage) {
            vector<int> leader_idx = findBlockLeaders(codepage);
            int funclev = 0;
            for (int i = 0; i < leader_idx.size()-1; i++) {
                blocks.push_back({leader_idx[i], leader_idx[i+1]-1});
                if (loud) {
                    cout<<blocks.back().start_index<<" - "<<blocks.back().fin_index<<", "<<funclev<<endl;
                }
                for (int j = blocks.back().start_index; j <= blocks.back().fin_index; j++) {
                    switch (codepage[j].op) {
                        case defstruct:
                        case defun: funclev++; break;
                        case endstruct:
                        case retfun: funclev--; break;
                        default:
                            break;
                    }
                    blocks.back().func_level = funclev;
                }
            }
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
                            obj_ip = j;
                            break;
                        case endstruct:
                            currObjDef = nullptr;
                            obj_ip = -1;
                            break;
                        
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
        void visit_dfs(BasicBlock* block, set<BasicBlock*>& seen) {
            if (loud)
                cout<<"DFS: \n";
            rpo.clear();
            seen.clear();
            dfs(block, 0, seen);
            if (loud)
                cout<<"-----------\n";
        }
        void placeInRPO(vector<Instruction>& codepage, ScopingST& st) {
            vector<int> idx_old_to_new(codepage.size(), 0);
            set<int> new_leaders;
            vector<Instruction> reordered;
            set<BasicBlock*> bfs_seen;
            set<BasicBlock*> dfs_seen;
            queue<BasicBlock*> fq;
            fq.push(&blocks[0]);
            bfs_seen.insert(&blocks[0]);
            while (!fq.empty()) {
                BasicBlock* curr = fq.front(); fq.pop();
                visit_dfs(curr, dfs_seen);
                for (BasicBlock* b : rpo) {
                    for (BasicBlock* c : b->call_targets) {
                        if (!bfs_seen.count(c)) {
                            bfs_seen.insert(c);
                            fq.push(c);
                        }
                    }
                    for (int i = b->start_index; i <= b->fin_index; i++) {
                        idx_old_to_new[i] = reordered.size();
                        if (!isRemoveable(codepage, i)) {
                            reordered.push_back(codepage[i]);
                        }
                    }
                    new_leaders.insert(idx_old_to_new[b->start_index]);
                }
            }
            leaders = new_leaders;
            retargetConstPoolObjects(st.getConstPool(), idx_old_to_new);
            peepholePass(reordered, st, idx_old_to_new);
            codepage.swap(reordered);
        }
        bool isRemoveable(vector<Instruction>& reordered, int i) {
            return  reordered[i].op == defstruct || reordered[i].op == endstruct || 
                   (reordered[i].op == ldaddr && i+1 < reordered.size() && (reordered[i+1].op == stlocal || reordered[i+1].op == stglobal));
        }
        void removeNopsAndRenumber(vector<Instruction>& reordered, ScopingST& st, vector<int>& idx_old_to_new) {
            int i = 0, j = 0;
            vector<Instruction> codepage;
            vector<int> final_order(reordered.size(), 0);
            set<int> new_leaders;
            codepage.resize(reordered.size());
            bool didnop = false;
            while (i < reordered.size()) {
                if (reordered[i].op == jump || reordered[i].op == brf) {
                    int newTarget = idx_old_to_new[reordered[i].operand[0].intval];
                    if (newTarget == i+1) {
                        reordered[i].op = nop;
                        cout<<"Changing Jump to Nop at "<<i<<endl;
                    } else {
                        cout<<"Retargeting branch from "<<reordered[i].operand[0].intval<<" to "<<newTarget<<endl;
                        reordered[i].operand[0].intval = newTarget;
                    }
                }
                final_order[i] = j;
                if (reordered[i].op == nop) {
                    i++;
                    codepage.resize(codepage.size()-1);
                    didnop = true;
                } else {
                    codepage[j++] = reordered[i++];
                }
            }
            for (auto m : leaders) {
                new_leaders.insert(final_order[m]);
            }
            leaders = new_leaders;
            if (didnop) {
                cout<<"Retarget Pass"<<endl;
                retargetConstPoolObjects(st.getConstPool(), final_order);
                removeNopsAndRenumber(codepage, st, final_order);
            }
            reordered.swap(codepage);
        }
        void retargetConstPoolObjects(ConstPool* cp, vector<int>& idx_old_to_new) {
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
        bool isTailCall(vector<Instruction>& code, int cpos, int addr) {
            int i = cpos;
            vector<VMInstruction> seen;
            while (--i >= 0) {
                if (code[i].op == retfun || code[i].op == retval) seen.push_back(code[i].op);
                else if (code[i].op == defun && i > addr) if (!seen.empty()) seen.pop_back();
                if (code[i].op == defun && i == addr)
                    return seen.empty() || seen.back() == retval;
            }
            return false;
        }
        void peepholePass(vector<Instruction>& reordered, ScopingST& st, vector<int>& idxmap) {
            cout<<"\nPeephole Optimization Pass: "<<endl;
            for (int i = 0; i < reordered.size(); i++) {
                //tail call elimination
                if (i+1 < reordered.size() && reordered[i].op == call && reordered[i+1].op == retval) {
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
                VMInstruction si = nop;
                //redundant store -> load sequence elimination
                if (i+1 < reordered.size() && reordered[i].op == stlocal && reordered[i+1].op == ldlocal && reordered[i].operand[0].intval == reordered[i+1].operand[0].intval) {
                    si = stlocal;
                } else if (i+1 < reordered.size() && reordered[i].op == stglobal && reordered[i+1].op == ldglobal && reordered[i].operand[0].intval == reordered[i+1].operand[0].intval) {
                    si = stglobal;
                }
                if (si != nop) {
                    reordered[i].op = dup;
                    reordered[i].operand[0].type = NIL;
                    reordered[i+1].op = si;
                    si = nop;
                    i++;
                }
                if (leaders.count(i+2)) continue;
                if (i+2 < reordered.size() && reordered[i].op == ldlocal && reordered[i+1].op == incr && reordered[i+2].op == stlocal && reordered[i].operand[0].intval == reordered[i+2].operand[0].intval) {
                    si = inclocal;
                } else if (i+2 < reordered.size() && reordered[i].op == ldglobal && reordered[i+1].op == incr && reordered[i+2].op == stglobal && reordered[i].operand[0].intval == reordered[i+2].operand[0].intval) {
                    si = incglobal;
                } else if (i+2 < reordered.size() && reordered[i].op == ldlocal && reordered[i+1].op == decr && reordered[i+2].op == stlocal && reordered[i].operand[0].intval == reordered[i+2].operand[0].intval) {
                    si = declocal;
                } else if (i+2 < reordered.size() && reordered[i].op == ldglobal && reordered[i+1].op == decr && reordered[i+2].op == stglobal && reordered[i].operand[0].intval == reordered[i+2].operand[0].intval) {
                    si = decglobal;
                }
                if (si != nop) {
                    reordered[i].op = si;
                    reordered[i+1].op = nop;
                    reordered[i+2].op = nop;
                    si = nop;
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
                            case VM_DIV: reordered[i].operand[0].numval = lhs/rhs; didchange = true; break;
                            case VM_SUB: reordered[i].operand[0].numval = lhs-rhs; didchange = true; break;
                            case VM_MUL: reordered[i].operand[0].numval = lhs*rhs; didchange = true; break;
                            case VM_EQU: reordered[i].operand[0].type = BOOLEAN; reordered[i].operand[0].boolval = lhs==rhs; didchange = true; break;
                            case VM_LT:  reordered[i].operand[0].type = BOOLEAN; reordered[i].operand[0].boolval = lhs<rhs; didchange = true; break;
                            case VM_LTE: reordered[i].operand[0].type = BOOLEAN; reordered[i].operand[0].boolval = lhs<=rhs; didchange = true; break;
                            case VM_GT:  reordered[i].operand[0].type = BOOLEAN; reordered[i].operand[0].boolval = lhs>rhs; didchange = true; break;
                            case VM_GTE: reordered[i].operand[0].type = BOOLEAN; reordered[i].operand[0].boolval = lhs>=rhs; didchange = true; break;
                            default: break;
                        }
                        if (didchange) {
                            reordered[i].op = ldconst;
                            reordered[i+1].op = nop;
                            reordered[i+2].op = nop;
                            i += 2;
                        }
                    }
                } else if (i+1 < reordered.size() && reordered[i+1].op == unop && reordered[i].op == ldconst) {
                    switch (reordered[i].operand[0].type) {
                        case NUMBER:  reordered[i].operand[0].numval = -reordered[i].operand[0].numval; 
                                      reordered[i+1].op = nop; i++; 
                                      break;
                        case BOOLEAN: reordered[i].operand[0].boolval = !reordered[i].operand[0].boolval; 
                                      reordered[i+1].op = nop; i++; 
                                      break;
                        default:
                            break;
                    }
                }
            }
            cout<<"De-NOP Pass: "<<endl;
            removeNopsAndRenumber(reordered, st, idxmap);
        }
        void buildGraph(vector<Instruction>& codepage, ScopingST& st) {
            partitionBlocks(codepage);
            addInterBlockEdges(codepage, st);
            addInterProcedureEdges(codepage, st);
        }
    public:
        ByteCodeOptimizer(bool noisey = true) {
            loud = noisey;
        }
        void optimize(vector<Instruction>& codepage, int numInstr, ScopingST& st) {
            int starting = numInstr;
            buildGraph(codepage, st);
            placeInRPO(codepage, st);
            int finishing = codepage.size();
            if (loud) {
                cout<<starting<<" -> "<<finishing<<" instructions. ("<< (1-((double)finishing/(double)starting))*100<<"% reduction)"<<endl;
            }
        }
};

#endif