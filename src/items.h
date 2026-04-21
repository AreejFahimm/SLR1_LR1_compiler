#ifndef ITEMS_H
#define ITEMS_H

#include "grammar.h"
#include <vector>
#include <set>
#include <map>
#include <string>

// ─── LR(0) Item ────────────────────────────────────────────────────────────────
struct LR0Item {
    int prodIndex;          // index into Grammar::productions
    int dotPos;             // position of dot in rhs (0 = before first symbol)

    bool operator==(const LR0Item& o) const {
        return prodIndex == o.prodIndex && dotPos == o.dotPos;
    }
    bool operator<(const LR0Item& o) const {
        if (prodIndex != o.prodIndex) return prodIndex < o.prodIndex;
        return dotPos < o.dotPos;
    }
};

using LR0ItemSet = std::set<LR0Item>;

// ─── LR(1) Item ────────────────────────────────────────────────────────────────
struct LR1Item {
    int prodIndex;
    int dotPos;
    std::string lookahead;  // single terminal

    bool operator==(const LR1Item& o) const {
        return prodIndex == o.prodIndex && dotPos == o.dotPos && lookahead == o.lookahead;
    }
    bool operator<(const LR1Item& o) const {
        if (prodIndex != o.prodIndex) return prodIndex < o.prodIndex;
        if (dotPos != o.dotPos)       return dotPos < o.dotPos;
        return lookahead < o.lookahead;
    }
};

using LR1ItemSet = std::set<LR1Item>;

// ─── Item Sets / States ────────────────────────────────────────────────────────
class ItemSets {
public:
    const Grammar& grammar;

    // LR(0)
    std::vector<LR0ItemSet> lr0States;
    std::map<std::pair<int,std::string>, int> lr0Goto; // (stateIdx, symbol) -> stateIdx

    // LR(1)
    std::vector<LR1ItemSet> lr1States;
    std::map<std::pair<int,std::string>, int> lr1Goto;

    explicit ItemSets(const Grammar& g) : grammar(g) {}

    // LR(0) operations
    LR0ItemSet closure0(const LR0ItemSet& items) const;
    LR0ItemSet gotoLR0(const LR0ItemSet& items, const std::string& sym) const;
    void buildLR0();

    // LR(1) operations
    LR1ItemSet closure1(const LR1ItemSet& items) const;
    LR1ItemSet gotoLR1(const LR1ItemSet& items, const std::string& sym) const;
    void buildLR1();

    // Display helpers
    void displayLR0(std::ostream& out) const;
    void displayLR1(std::ostream& out) const;

    std::string itemToString0(const LR0Item& item) const;
    std::string itemToString1(const LR1Item& item) const;

private:
    std::string symbolAfterDot0(const LR0Item& item) const;
    std::string symbolAfterDot1(const LR1Item& item) const;
};

#endif
