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
        vector<int> findBlockLeaders(vector<Instruction>& codepage) {
            for (int i = 0; i < codepage.size(); i++) {
                switch (codepage[i].op) {
                    case jump:  leaders.insert(codepage[i].operand[0].asInt()); 
                                leaders.insert(i+1);
                                break;
                    case brf:   leaders.insert(codepage[i].operand[0].asInt()); 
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
            blockMap.reserve(codepage.size());
            for (int i = 0; i < leader_idx.size()-1; i++) {
                blocks.push_back({i, leader_idx[i], leader_idx[i+1]-1});
                if (loud) {
                    debug_log(to_string(blocks.back().block_no)+": "+to_string(blocks.back().start_index)+" - "+to_string(blocks.back().end_index)+", "+to_string(funclev) + "\n");
                }
                for (int j = blocks.back().start_index; j <= blocks.back().end_index; j++) {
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
            for (int i = 0; i < blocks.size(); i++)
                if (target >= blocks[i].start_index && target <= blocks[i].end_index)
                    return &blocks[i];
            return nullptr;
        }
        void addCallTarget(BasicBlock* from, BasicBlock* to) {
            from->call_targets.push_back(to);
        }
        void linkBlocks(BasicBlock* from, BasicBlock* to) {
            from->successors.push_back(to);
        }
        void addInterBlockEdges(vector<Instruction>& codepage, ScopingST& st) {
            for (int i = 0; i < blocks.size(); i++) {
                switch (codepage[blocks[i].end_index].op) {
                    case halt:
                    case defstruct:
                    case endstruct:
                    case retval:
                    case retfun: break;
                    case brf:   {
                        int target = codepage[blocks[i].end_index].operand[0].asInt();
                        auto block = findBlock(target);
                        linkBlocks(&blocks[i], block);
                        if (i+1 < blocks.size()) {
                            linkBlocks(&blocks[i], &blocks[i+1]);
                        }
                    } break;
                    case jump:  {
                        int target = codepage[blocks[i].end_index].operand[0].asInt();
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
                for (int j = blocks[i].start_index; j <= blocks[i].end_index; j++) {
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
                            int idx = codepage[j].operand[0].asInt();
                            auto clsr = st.getConstPool()->get(idx);
                            if (clsr.type == OBJECT && clsr.asObject()->type == CLASS) {
                                int target = clsr.asObject()->asClass()->start_ip;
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
                            if (codepage[j].operand[0].asInt() >= 0) {
                                auto clsr = st.getConstPool()->get(codepage[j].operand[0].asInt());
                                if (clsr.type == OBJECT && clsr.asObject()->type == CLOSURE) {
                                    int target = clsr.asObject()->asClosure()->func.start_ip;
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
        bool isRemoveable(vector<Instruction>& reordered, int i) {
            return  reordered[i].op == defstruct || reordered[i].op == endstruct || 
                   (reordered[i].op == ldaddr && i+1 < reordered.size() && (reordered[i+1].op == stlocal || reordered[i+1].op == stglobal));
        }
        void dfs(BasicBlock* block, int d, set<BasicBlock*>& seen) {
            seen.insert(block);
            for (auto nx : block->successors) {
                if (!seen.count(nx))
                    dfs(nx, d+1, seen);
            }
            if (loud) {
                indent(d);
                debug_log(to_string(block->block_no)+" ("+to_string(block->start_index)+" - "+to_string(block->end_index)+")\n");
            }
            rpo.push_front(block);
        }
        void visit_dfs(BasicBlock* block, set<BasicBlock*>& seen) {
            if (loud)
                debug_log("DFS: \n");
            rpo.clear();
            seen.clear();
            dfs(block, 0, seen);
            if (loud)
                debug_log("-----------\n");
        }
        void scheduleInstructions(vector<Instruction>& codepage, ScopingST& st) {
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
                    int ns = reordered.size();
                    for (int i = b->start_index; i <= b->end_index; i++) {
                        idx_old_to_new[i] = reordered.size();
                        if (!isRemoveable(codepage, i)) {
                            reordered.push_back(codepage[i]);
                        }
                    }
                    new_leaders.insert(idx_old_to_new[b->start_index]);
                    if (loud) {
                        debug_log("New block mapping on block ");
                        debug_log(to_string(b->block_no)+": ("+to_string(b->start_index)+" - "+to_string(b->end_index)+") -> (");
                        debug_log(to_string(ns)+" - "+to_string(reordered.size()-1)+")\n");
                    }
                }
            }
            leaders = new_leaders;
            peepholePass(reordered, st, idx_old_to_new);
            codepage.swap(reordered);
        }
        void peepholePass(vector<Instruction>& reordered, ScopingST& st, vector<int>& idxmap) {
            for (int i = 0; i < reordered.size(); i++) {
                if (reordered[i].op == jump || reordered[i].op == brf) {
                    int newTarget = idxmap[reordered[i].operand[0].asInt()];
                    if (newTarget == i+1) {
                        reordered[i].op = nop;
                    }
                }
                //tail call elimination
                if (i+1 < reordered.size() && reordered[i].op == call && reordered[i+1].op == retval) {
                    int cpidx = reordered[i].operand[0].asInt();
                    if (cpidx > -1) {
                        auto ent = st.getConstPool()->get(reordered[i].operand[0].asInt());
                        if (ent.type == OBJECT && ent.asObject()->type == CLOSURE) {
                            int tg = idxmap[ent.asObject()->asClosure()->func.start_ip];
                            if (isTailCall(reordered, i, tg)) {
                                reordered[i].op = tcall;
                            }
                        }
                    }
                }
                if (leaders.count(i+1))
                    continue;
                VMInstruction si = nop;
                //redundant store -> load sequence elimination
                if (i+1 < reordered.size() && reordered[i].op == stlocal && reordered[i+1].op == ldlocal && reordered[i].operand[0].asInt() == reordered[i+1].operand[0].asInt()) {
                    si = stlocal;
                } else if (i+1 < reordered.size() && reordered[i].op == stglobal && reordered[i+1].op == ldglobal && reordered[i].operand[0].asInt() == reordered[i+1].operand[0].asInt()) {
                    si = stglobal;
                } else if (i+1 < reordered.size() && reordered[i].op == stupval && reordered[i+1].op == ldupval && reordered[i].operand[0].asInt() == reordered[i+1].operand[0].asInt()) {
                    si = stupval;
                } 
                if (si != nop) {
                    reordered[i].op = dup;
                    reordered[i].operand[0].type = NIL;
                    reordered[i+1].op = si;
                    si = nop;
                    i++;
                }
                if (leaders.count(i+2)) continue;
                if (i+2 < reordered.size() && reordered[i].op == ldlocal && reordered[i+1].op == incr && reordered[i+2].op == stlocal && reordered[i].operand[0].asInt() == reordered[i+2].operand[0].asInt()) {
                    si = inclocal;
                } else if (i+2 < reordered.size() && reordered[i].op == ldglobal && reordered[i+1].op == incr && reordered[i+2].op == stglobal && reordered[i].operand[0].asInt() == reordered[i+2].operand[0].asInt()) {
                    si = incglobal;
                } else if (i+2 < reordered.size() && reordered[i].op == ldlocal && reordered[i+1].op == decr && reordered[i+2].op == stlocal && reordered[i].operand[0].asInt() == reordered[i+2].operand[0].asInt()) {
                    si = declocal;
                } else if (i+2 < reordered.size() && reordered[i].op == ldglobal && reordered[i+1].op == decr && reordered[i+2].op == stglobal && reordered[i].operand[0].asInt() == reordered[i+2].operand[0].asInt()) {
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
                        double lhs = reordered[i].operand[0].asDouble();
                        double rhs = reordered[i+1].operand[0].asDouble();
                        bool didchange = false;
                        switch (reordered[i+2].operand[0].asInt()) {
                            case VM_ADD: reordered[i].operand[0].setDouble(lhs+rhs); didchange = true; break;
                            case VM_DIV: reordered[i].operand[0].setDouble(lhs/rhs); didchange = true; break;
                            case VM_SUB: reordered[i].operand[0].setDouble(lhs-rhs); didchange = true; break;
                            case VM_MUL: reordered[i].operand[0].setDouble(lhs*rhs); didchange = true; break;
                            case VM_EQU: reordered[i].operand[0].type = BOOLEAN; reordered[i].operand[0].setBool(lhs==rhs); didchange = true; break;
                            case VM_LT:  reordered[i].operand[0].type = BOOLEAN; reordered[i].operand[0].setBool(lhs<rhs); didchange = true; break;
                            case VM_LTE: reordered[i].operand[0].type = BOOLEAN; reordered[i].operand[0].setBool(lhs<=rhs); didchange = true; break;
                            case VM_GT:  reordered[i].operand[0].type = BOOLEAN; reordered[i].operand[0].setBool(lhs>rhs); didchange = true; break;
                            case VM_GTE: reordered[i].operand[0].type = BOOLEAN; reordered[i].operand[0].setBool(lhs>=rhs); didchange = true; break;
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
                        case NUMBER:  reordered[i].operand[0].setDouble(-reordered[i].operand[0].asDouble()); 
                                      reordered[i+1].op = nop; i++; 
                                      break;
                        case BOOLEAN: reordered[i].operand[0].setBool(!reordered[i].operand[0].asBool()); 
                                      reordered[i+1].op = nop; i++; 
                                      break;
                        default:
                            break;
                    }
                }
            }
            if (loud) {
                debug_log("De-NOP & First Re-Target Pass:\n");
            }
            removeNopsAndRenumber(reordered, st, idxmap);
        }
        void removeNopsAndRenumber(vector<Instruction>& reordered, ScopingST& st, vector<int>& idx_old_to_new) {
            int i = 0, j = 0;
            vector<int> final_order(reordered.size(), 0);
            bool didnop = false;
            while (i < reordered.size()) {
                if (reordered[i].op == jump || reordered[i].op == brf) {
                    int newTarget = idx_old_to_new[reordered[i].operand[0].asInt()];
                    if (newTarget != i+1) {
                        if (loud) {
                            debug_log("Re-targeting @ "+to_string(i)+" From "+reordered[i].operand[0].toString()+" to "+to_string(newTarget) + "\n");
                        }
                        reordered[i].operand[0].setInt(newTarget);
                    }
                }
                final_order[i] = j;
                if (reordered[i].op == nop) {
                    if (loud) {
                        debug_log("Removing NOP @ " + to_string(i) + "\n");
                    }
                    i++;
                    didnop = true;
                } else {
                    reordered[j++] = reordered[i++];
                }
            }

            if (didnop) {
                reordered.resize(j);
                final_order.resize(j);
                retargetConstPoolObjects(st.getConstPool(), idx_old_to_new, final_order);
                if (loud) {
                    debug_log("\nRetarget Pass:\n---------------\n");
                }
                removeNopsAndRenumber(reordered, st, final_order);
            }
        }
        void retargetConstPoolObjects(ConstPool* cp, const vector<int>& idx_old_to_new, const vector<int>& final) {
            for (int i = 1; i <= cp->size(); i++) {
                if (cp->get(i).type == OBJECT) {
                    if (cp->get(i).asObject()->type == CLOSURE) {
                        cp->get(i).asObject()->asClosure()->func.start_ip = final[idx_old_to_new[cp->get(i).asObject()->asClosure()->func.start_ip]];
                    } else if (cp->get(i).asObject()->type == CLASS) {
                        cp->get(i).asObject()->asClass()->start_ip = final[idx_old_to_new[cp->get(i).asObject()->asClass()->start_ip]];
                    }
                }
            }
        }
        bool isTailCall(vector<Instruction>& code, int cpos, int addr) {
            int i = cpos;
            bool hasClosure = false;
            vector<VMInstruction> seen;
            while (--i >= 0) {
                if (code[i].op == mkclosure && seen.empty()) {
                    hasClosure = true; continue;
                }
                if (code[i].op == retfun || code[i].op == retval) {
                    seen.push_back(code[i].op);
                } else if (code[i].op == defun && i != addr) {
                     if (!seen.empty()) { seen.pop_back(); } else { return false; }
                } else if (code[i].op == defun && i == addr) {
                    return !hasClosure && (seen.empty() || seen.back() == retval);
                }
            }
            return false;
        }
        void buildGraph(vector<Instruction>& codepage, ScopingST& st) {
            partitionBlocks(codepage);
            addInterBlockEdges(codepage, st);
            addInterProcedureEdges(codepage, st);
        }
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