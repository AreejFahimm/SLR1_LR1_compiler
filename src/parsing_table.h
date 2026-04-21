#ifndef PARSING_TABLE_H
#define PARSING_TABLE_H

#include "grammar.h"
#include "items.h"
#include <map>
#include <string>
#include <vector>
#include <iostream>

// Action types
enum class ActionType { SHIFT, REDUCE, ACCEPT, ERROR };

struct Action {
    ActionType type = ActionType::ERROR;
    int value = -1; // state index for SHIFT, production index for REDUCE

    std::string toString() const;
    bool operator==(const Action& o) const {
        return type == o.type && value == o.value;
    }
};

struct Conflict {
    int state;
    std::string symbol;
    Action existing;
    Action incoming;
    std::string type; // "Shift/Reduce" or "Reduce/Reduce"
};

class ParsingTable {
public:
    const Grammar& grammar;

    // ACTION[state][terminal] = Action
    std::map<int, std::map<std::string, Action>> action;
    // GOTO[state][nonTerminal] = state
    std::map<int, std::map<std::string, int>> gotoTable;

    std::vector<Conflict> conflicts;
    bool isSLR; // true = SLR(1), false = LR(1)

    ParsingTable(const Grammar& g, bool slr) : grammar(g), isSLR(slr) {}

    void buildSLR(const ItemSets& items);
    void buildLR1(const ItemSets& items);

    void display(std::ostream& out) const;
    void displayConflicts(std::ostream& out) const;

private:
    void setAction(int state, const std::string& sym, const Action& act);
};

#endif
