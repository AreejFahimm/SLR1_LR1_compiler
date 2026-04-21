#ifndef GRAMMAR_H
#define GRAMMAR_H

#include <string>
#include <vector>
#include <set>
#include <map>
#include <iostream>

// A single production: LHS -> RHS
struct Production {
    std::string lhs;
    std::vector<std::string> rhs; // empty rhs means epsilon

    bool operator==(const Production& o) const {
        return lhs == o.lhs && rhs == o.rhs;
    }
    bool operator<(const Production& o) const {
        if (lhs != o.lhs) return lhs < o.lhs;
        return rhs < o.rhs;
    }
};

class Grammar {
public:
    std::string startSymbol;          // original start symbol
    std::string augStartSymbol;       // e.g. "ExprPrime"
    std::vector<Production> productions; // index 0 = augmented production
    std::set<std::string> terminals;
    std::set<std::string> nonTerminals;

    // FIRST and FOLLOW sets
    std::map<std::string, std::set<std::string>> firstSets;
    std::map<std::string, std::set<std::string>> followSets;

    bool readFromFile(const std::string& filename);
    void augment();
    void computeFirst();
    void computeFollow();

    // FIRST of a sequence of symbols (with possible epsilon)
    std::set<std::string> firstOfSequence(const std::vector<std::string>& seq, int startIdx) const;

    bool isTerminal(const std::string& sym) const;
    bool isNonTerminal(const std::string& sym) const;
    bool isEpsilon(const std::string& sym) const;

    void display() const;
    void displayFirstFollow() const;

private:
    std::vector<std::string> tokenize(const std::string& line) const;
};

#endif
