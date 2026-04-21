#ifndef LR1_PARSER_H
#define LR1_PARSER_H

#include "grammar.h"
#include "items.h"
#include "parsing_table.h"
#include "stack.h"
#include "tree.h"
#include <string>
#include <vector>
#include <iostream>

class LR1Parser {
public:
    Grammar grammar;
    ItemSets itemSets;
    ParsingTable table;

    LR1Parser() : itemSets(grammar), table(grammar, false) {}

    bool build(const std::string& grammarFile);

    bool parse(const std::string& inputStr, std::ostream& traceOut, ParseTree& tree);
    void parseFile(const std::string& inputFile, std::ostream& traceOut, std::ostream& treeOut);

    void displayAll(std::ostream& out) const;

private:
    std::vector<std::string> tokenize(const std::string& input) const;
};

#endif
