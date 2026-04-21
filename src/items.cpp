#include "items.h"
#include <algorithm>
#include <sstream>

// ──────────────────────── helpers ────────────────────────────────────────────

std::string ItemSets::symbolAfterDot0(const LR0Item& item) const {
    const auto& rhs = grammar.productions[item.prodIndex].rhs;
    if (item.dotPos < (int)rhs.size()) return rhs[item.dotPos];
    return ""; // dot at end
}

std::string ItemSets::symbolAfterDot1(const LR1Item& item) const {
    const auto& rhs = grammar.productions[item.prodIndex].rhs;
    if (item.dotPos < (int)rhs.size()) return rhs[item.dotPos];
    return "";
}

std::string ItemSets::itemToString0(const LR0Item& item) const {
    const auto& p = grammar.productions[item.prodIndex];
    std::ostringstream oss;
    oss << p.lhs << " -> ";
    if (p.rhs.empty()) {
        oss << ". epsilon";
    } else {
        for (int i = 0; i <= (int)p.rhs.size(); i++) {
            if (i == item.dotPos) oss << ".";
            if (i < (int)p.rhs.size()) {
                if (i > 0 || item.dotPos == 0) oss << " ";
                oss << p.rhs[i];
            }
        }
    }
    return oss.str();
}

std::string ItemSets::itemToString1(const LR1Item& item) const {
    const auto& p = grammar.productions[item.prodIndex];
    std::ostringstream oss;
    oss << p.lhs << " -> ";
    if (p.rhs.empty()) {
        oss << ". epsilon";
    } else {
        for (int i = 0; i <= (int)p.rhs.size(); i++) {
            if (i == item.dotPos) oss << ".";
            if (i < (int)p.rhs.size()) {
                if (i > 0 || item.dotPos == 0) oss << " ";
                oss << p.rhs[i];
            }
        }
    }
    oss << " , " << item.lookahead;
    return oss.str();
}

// ──────────────────────── LR(0) ──────────────────────────────────────────────

LR0ItemSet ItemSets::closure0(const LR0ItemSet& items) const {
    LR0ItemSet result = items;
    bool changed = true;

    while (changed) {
        changed = false;
        LR0ItemSet toAdd;

        for (const auto& item : result) {
            std::string sym = symbolAfterDot0(item);
            if (sym.empty() || !grammar.isNonTerminal(sym)) continue;

            // Add B -> . γ for all productions B -> γ
            for (int i = 0; i < (int)grammar.productions.size(); i++) {
                if (grammar.productions[i].lhs == sym) {
                    LR0Item newItem{i, 0};
                    if (!result.count(newItem)) {
                        toAdd.insert(newItem);
                    }
                }
            }
        }

        if (!toAdd.empty()) {
            for (const auto& it : toAdd) result.insert(it);
            changed = true;
        }
    }
    return result;
}

LR0ItemSet ItemSets::gotoLR0(const LR0ItemSet& items, const std::string& sym) const {
    LR0ItemSet kernel;
    for (const auto& item : items) {
        if (symbolAfterDot0(item) == sym) {
            kernel.insert({item.prodIndex, item.dotPos + 1});
        }
    }
    if (kernel.empty()) return {};
    return closure0(kernel);
}

void ItemSets::buildLR0() {
    lr0States.clear();
    lr0Goto.clear();

    // I0: CLOSURE({S' -> . S})
    LR0ItemSet init;
    // Find the augmented production (production 0)
    init.insert({0, 0});
    lr0States.push_back(closure0(init));

    bool changed = true;
    while (changed) {
        changed = false;
        for (int i = 0; i < (int)lr0States.size(); i++) {
            // Collect all symbols after dots
            std::set<std::string> symbols;
            for (const auto& item : lr0States[i]) {
                std::string sym = symbolAfterDot0(item);
                if (!sym.empty()) symbols.insert(sym);
            }

            for (const auto& sym : symbols) {
                LR0ItemSet nextState = gotoLR0(lr0States[i], sym);
                if (nextState.empty()) continue;

                // Check if already exists
                int found = -1;
                for (int j = 0; j < (int)lr0States.size(); j++) {
                    if (lr0States[j] == nextState) { found = j; break; }
                }

                if (found == -1) {
                    lr0States.push_back(nextState);
                    found = (int)lr0States.size() - 1;
                    changed = true;
                }
                lr0Goto[{i, sym}] = found;
            }
        }
    }
}

void ItemSets::displayLR0(std::ostream& out) const {
    out << "\n+------------------------------+\n";
    out << "| Canonical LR(0) Item Sets    |\n";
    out << "+------------------------------+\n";
    out << "Total States: " << lr0States.size() << "\n\n";
    
    for (int i = 0; i < (int)lr0States.size(); i++) {
        out << "State I" << i << ":\n";
        for (const auto& item : lr0States[i]) {
            out << "  " << itemToString0(item) << "\n";
        }
        
        // Show transitions
        bool hasTransitions = false;
        for (const auto& kv : lr0Goto) {
            if (kv.first.first == i) {
                out << "  GOTO(I" << i << ", " << kv.first.second 
                    << ") -> I" << kv.second << "\n";
                hasTransitions = true;
            }
        }
        if (hasTransitions) out << "\n";
    }
}


// ──────────────────────── LR(1) ──────────────────────────────────────────────

LR1ItemSet ItemSets::closure1(const LR1ItemSet& items) const {
    LR1ItemSet result = items;
    bool changed = true;

    while (changed) {
        changed = false;
        LR1ItemSet toAdd;

        for (const auto& item : result) {
            std::string B = symbolAfterDot1(item);
            if (B.empty() || !grammar.isNonTerminal(B)) continue;

            const auto& rhs = grammar.productions[item.prodIndex].rhs;

            // Build β a (symbols after B + lookahead)
            std::vector<std::string> betaA;
            for (int k = item.dotPos + 1; k < (int)rhs.size(); k++) {
                betaA.push_back(rhs[k]);
            }
            betaA.push_back(item.lookahead);

            // FIRST(βa)
            auto firstBetaA = grammar.firstOfSequence(betaA, 0);

            // For each production B -> γ and each b in FIRST(βa)
            for (int i = 0; i < (int)grammar.productions.size(); i++) {
                if (grammar.productions[i].lhs != B) continue;
                for (const auto& b : firstBetaA) {
                    if (b == "epsilon") continue;
                    LR1Item newItem{i, 0, b};
                    if (!result.count(newItem)) {
                        toAdd.insert(newItem);
                    }
                }
            }
        }

        if (!toAdd.empty()) {
            for (const auto& it : toAdd) result.insert(it);
            changed = true;
        }
    }
    return result;
}

LR1ItemSet ItemSets::gotoLR1(const LR1ItemSet& items, const std::string& sym) const {
    LR1ItemSet kernel;
    for (const auto& item : items) {
        if (symbolAfterDot1(item) == sym) {
            kernel.insert({item.prodIndex, item.dotPos + 1, item.lookahead});
        }
    }
    if (kernel.empty()) return {};
    return closure1(kernel);
}

void ItemSets::buildLR1() {
    lr1States.clear();
    lr1Goto.clear();

    // I0: CLOSURE({[S' -> . S, $]})
    LR1ItemSet init;
    init.insert({0, 0, "$"});
    lr1States.push_back(closure1(init));

    bool changed = true;
    while (changed) {
        changed = false;
        for (int i = 0; i < (int)lr1States.size(); i++) {
            std::set<std::string> symbols;
            for (const auto& item : lr1States[i]) {
                std::string sym = symbolAfterDot1(item);
                if (!sym.empty()) symbols.insert(sym);
            }

            for (const auto& sym : symbols) {
                LR1ItemSet nextState = gotoLR1(lr1States[i], sym);
                if (nextState.empty()) continue;

                int found = -1;
                for (int j = 0; j < (int)lr1States.size(); j++) {
                    if (lr1States[j] == nextState) { found = j; break; }
                }

                if (found == -1) {
                    lr1States.push_back(nextState);
                    found = (int)lr1States.size() - 1;
                    changed = true;
                }
                lr1Goto[{i, sym}] = found;
            }
        }
    }
}


void ItemSets::displayLR1(std::ostream& out) const {
    out << "\n+------------------------------+\n";
    out << "| Canonical LR(1) Item Sets    |\n";
    out << "+------------------------------+\n";
    out << "Total States: " << lr1States.size() << "\n\n";
    
    for (int i = 0; i < (int)lr1States.size(); i++) {
        out << "State I" << i << ":\n";
        for (const auto& item : lr1States[i]) {
            out << "  " << itemToString1(item) << "\n";
        }
        
        // Show transitions
        bool hasTransitions = false;
        for (const auto& kv : lr1Goto) {
            if (kv.first.first == i) {
                out << "  GOTO(I" << i << ", " << kv.first.second 
                    << ") -> I" << kv.second << "\n";
                hasTransitions = true;
            }
        }
        if (hasTransitions) out << "\n";
    }
}

