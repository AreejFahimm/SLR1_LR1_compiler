#include "parsing_table.h"
#include <iomanip>
#include <algorithm>
#include <sstream>

std::string Action::toString() const {
    switch (type) {
        case ActionType::SHIFT:  return "s" + std::to_string(value);
        case ActionType::REDUCE: return "r" + std::to_string(value);
        case ActionType::ACCEPT: return "acc";
        default:                 return "";
    }
}

void ParsingTable::setAction(int state, const std::string& sym, const Action& act) {
    auto& cell = action[state][sym];

    if (cell.type == ActionType::ERROR) {
        cell = act;
        return;
    }

    if (cell == act) return; // same action, no conflict

    // Conflict detected
    Conflict c;
    c.state = state;
    c.symbol = sym;
    c.existing = cell;
    c.incoming = act;

    bool existingIsShift = (cell.type == ActionType::SHIFT);
    bool incomingIsShift = (act.type  == ActionType::SHIFT);

    if (existingIsShift != incomingIsShift) {
        c.type = "Shift/Reduce";
    } else {
        c.type = "Reduce/Reduce";
    }
    conflicts.push_back(c);

    // Default conflict resolution: prefer shift over reduce
    if (incomingIsShift && !existingIsShift) {
        cell = act;
    }
    // else keep existing
}

// ──────────────── SLR(1) Table ───────────────────────────────────────────────

void ParsingTable::buildSLR(const ItemSets& items) {
    isSLR = true;
    action.clear();
    gotoTable.clear();
    conflicts.clear();

    const int numStates = (int)items.lr0States.size();

    for (int i = 0; i < numStates; i++) {
        for (const auto& item : items.lr0States[i]) {
            const auto& prod = grammar.productions[item.prodIndex];
            bool dotAtEnd = (item.dotPos == (int)prod.rhs.size()) ||
                            (prod.rhs.empty());

            if (!dotAtEnd) {
                // Dot not at end
                std::string sym = prod.rhs[item.dotPos];

                auto gotoIt = items.lr0Goto.find({i, sym});
                if (gotoIt == items.lr0Goto.end()) continue;
                int j = gotoIt->second;

                if (grammar.isTerminal(sym)) {
                    // Shift
                    Action act; act.type = ActionType::SHIFT; act.value = j;
                    setAction(i, sym, act);
                } else {
                    // GOTO
                    gotoTable[i][sym] = j;
                }
            } else {
                // Dot at end
                if (prod.lhs == grammar.augStartSymbol) {
                    // Accept
                    Action act; act.type = ActionType::ACCEPT; act.value = 0;
                    setAction(i, "$", act);
                } else {
                    // Reduce: for each terminal in FOLLOW(lhs)
                    const auto& follow = grammar.followSets.at(prod.lhs);
                    for (const auto& a : follow) {
                        Action act; act.type = ActionType::REDUCE; act.value = item.prodIndex;
                        setAction(i, a, act);
                    }
                }
            }
        }
    }
}

// ──────────────── LR(1) Table ────────────────────────────────────────────────

void ParsingTable::buildLR1(const ItemSets& items) {
    isSLR = false;
    action.clear();
    gotoTable.clear();
    conflicts.clear();

    const int numStates = (int)items.lr1States.size();

    for (int i = 0; i < numStates; i++) {
        for (const auto& item : items.lr1States[i]) {
            const auto& prod = grammar.productions[item.prodIndex];
            bool dotAtEnd = (item.dotPos == (int)prod.rhs.size()) ||
                            (prod.rhs.empty());

            if (!dotAtEnd) {
                std::string sym = prod.rhs[item.dotPos];

                auto gotoIt = items.lr1Goto.find({i, sym});
                if (gotoIt == items.lr1Goto.end()) continue;
                int j = gotoIt->second;

                if (grammar.isTerminal(sym)) {
                    Action act; act.type = ActionType::SHIFT; act.value = j;
                    setAction(i, sym, act);
                } else {
                    gotoTable[i][sym] = j;
                }
            } else {
                if (prod.lhs == grammar.augStartSymbol && item.lookahead == "$") {
                    Action act; act.type = ActionType::ACCEPT; act.value = 0;
                    setAction(i, "$", act);
                } else if (prod.lhs != grammar.augStartSymbol) {
                    // Reduce only on specific lookahead
                    Action act; act.type = ActionType::REDUCE; act.value = item.prodIndex;
                    setAction(i, item.lookahead, act);
                }
            }
        }
    }
}

// ──────────────── Display ────────────────────────────────────────────────────

void ParsingTable::display(std::ostream& out) const {
    std::string title = isSLR ? "SLR(1)" : "LR(1)";
    out << "\n=== " << title << " Parsing Table ===\n\n";

    // Collect all terminals and non-terminals that appear in table
    std::vector<std::string> terms, nonterms;
    for (const auto& t : grammar.terminals) {
        // Check if any state has an action for this terminal
        for (const auto& kv : action) {
            if (kv.second.count(t)) { terms.push_back(t); break; }
        }
    }
    for (const auto& nt : grammar.nonTerminals) {
        if (nt == grammar.augStartSymbol) continue;
        for (const auto& kv : gotoTable) {
            if (kv.second.count(nt)) { nonterms.push_back(nt); break; }
        }
    }
    std::sort(terms.begin(), terms.end());
    std::sort(nonterms.begin(), nonterms.end());

    // Make sure $ is last in terms
    auto dollarIt = std::find(terms.begin(), terms.end(), "$");
    if (dollarIt != terms.end()) {
        terms.erase(dollarIt);
        terms.push_back("$");
    }

    int numStates = 0;
    for (const auto& kv : action)    numStates = std::max(numStates, kv.first + 1);
    for (const auto& kv : gotoTable) numStates = std::max(numStates, kv.first + 1);

    // Column widths
    const int stateW = 7;
    const int cellW  = 9;

    // Header separator
    auto hline = [&]() {
        out << std::string(stateW, '-');
        for (size_t i = 0; i < terms.size() + nonterms.size(); i++)
            out << "+" << std::string(cellW, '-');
        out << "\n";
    };

    // Header
    hline();
    out << std::setw(stateW) << std::left << "State";
    for (const auto& t : terms)    out << "|" << std::setw(cellW) << std::left << t;
    for (const auto& nt: nonterms) out << "|" << std::setw(cellW) << std::left << nt;
    out << "\n";
    hline();

    // Rows
    for (int s = 0; s < numStates; s++) {
        out << std::setw(stateW) << std::left << ("I" + std::to_string(s));

        for (const auto& t : terms) {
            auto it1 = action.find(s);
            std::string cell = "";
            if (it1 != action.end()) {
                auto it2 = it1->second.find(t);
                if (it2 != it1->second.end()) cell = it2->second.toString();
            }
            out << "|" << std::setw(cellW) << std::left << cell;
        }

        for (const auto& nt : nonterms) {
            auto it1 = gotoTable.find(s);
            std::string cell = "";
            if (it1 != gotoTable.end()) {
                auto it2 = it1->second.find(nt);
                if (it2 != it1->second.end()) cell = std::to_string(it2->second);
            }
            out << "|" << std::setw(cellW) << std::left << cell;
        }
        out << "\n";
    }
    hline();

    // Legend
    out << "\nLegend: s<n>=Shift to state n, r<n>=Reduce by production n, acc=Accept\n";
    out << "ACTION columns: terminals | GOTO columns: non-terminals\n";

    if (conflicts.empty()) {
        out << "\nNo conflicts found. Grammar is " << title << ".\n";
    } else {
        out << "\n" << conflicts.size() << " conflict(s) found. Grammar is NOT " << title << ".\n";
    }
}

void ParsingTable::displayConflicts(std::ostream& out) const {
    if (conflicts.empty()) {
        out << "No conflicts.\n";
        return;
    }
    out << "\n=== Conflicts ===\n";
    for (const auto& c : conflicts) {
        out << c.type << " Conflict in State I" << c.state
            << " on symbol '" << c.symbol << "':\n";
        out << "  Existing: " << c.existing.toString() << "\n";
        out << "  Incoming: " << c.incoming.toString() << "\n";
    }
}
