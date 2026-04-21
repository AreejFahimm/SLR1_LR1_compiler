#ifndef SLR_PARSER_H
#define SLR_PARSER_H

#include "grammar.h"
#include "items.h"
#include "parsing_table.h"
#include "stack.h"
#include "tree.h"
#include <string>
#include <vector>
#include <iostream>

class SLRParser {
public:
    Grammar grammar;
    ItemSets itemSets;
    ParsingTable table;

    SLRParser() : itemSets(grammar), table(grammar, true) {}

    bool build(const std::string& grammarFile);

    // Parse a single string; returns true if accepted
    bool parse(const std::string& inputStr, std::ostream& traceOut, ParseTree& tree);

    // Parse from a file of input strings
    void parseFile(const std::string& inputFile, std::ostream& traceOut, std::ostream& treeOut);

    void displayAll(std::ostream& out) const;

private:
    std::vector<std::string> tokenize(const std::string& input) const;
};

#endif
