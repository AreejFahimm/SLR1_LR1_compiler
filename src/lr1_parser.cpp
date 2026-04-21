#include "lr1_parser.h"
#include <sstream>
#include <iomanip>
#include <fstream>
#include <chrono>

bool LR1Parser::build(const std::string& grammarFile) {
    if (!grammar.readFromFile(grammarFile)) return false;

    grammar.augment();
    grammar.computeFirst();
    grammar.computeFollow();

    auto t1 = std::chrono::high_resolution_clock::now();
    itemSets.buildLR1();
    auto t2 = std::chrono::high_resolution_clock::now();

    table.buildLR1(itemSets);
    auto t3 = std::chrono::high_resolution_clock::now();

    double buildItems = std::chrono::duration<double,std::milli>(t2-t1).count();
    double buildTable = std::chrono::duration<double,std::milli>(t3-t2).count();

    std::cout << "[LR1] States built: " << itemSets.lr1States.size()
              << " | Item build time: " << buildItems << " ms"
              << " | Table build time: " << buildTable << " ms\n";

    return true;
}

std::vector<std::string> LR1Parser::tokenize(const std::string& input) const {
    std::vector<std::string> tokens;
    std::istringstream iss(input);
    std::string tok;
    while (iss >> tok) tokens.push_back(tok);
    tokens.push_back("$");
    return tokens;
}

bool LR1Parser::parse(const std::string& inputStr, std::ostream& out, ParseTree& tree) {
    auto tokens = tokenize(inputStr);
    int ip = 0;

    ParserStack stack;
    stack.push(0, "");

    out << "\n--- Parsing: \"" << inputStr << "\" ---\n";

    const int stepW   = 6;
    const int stackW  = 35;
    const int inputW  = 30;
    const int actionW = 25;

    out << std::left
        << std::setw(stepW)   << "Step"
        << std::setw(stackW)  << "Stack"
        << std::setw(inputW)  << "Input"
        << std::setw(actionW) << "Action"
        << "\n";
    out << std::string(stepW + stackW + inputW + actionW, '-') << "\n";

    int step = 1;
    bool accepted = false;
    bool error    = false;

    while (!error) {
        int s = stack.topState();
        const std::string& a = tokens[ip];

        std::string remaining;
        for (int i = ip; i < (int)tokens.size(); i++) {
            if (i > ip) remaining += " ";
            remaining += tokens[i];
        }

        Action act;
        auto stateIt = table.action.find(s);
        if (stateIt != table.action.end()) {
            auto symIt = stateIt->second.find(a);
            if (symIt != stateIt->second.end()) act = symIt->second;
        }

        std::string stackStr = stack.toString();
        if (stackStr.size() > (size_t)stackW - 2) stackStr = stackStr.substr(0, stackW - 5) + "...";
        std::string actionStr;

        if (act.type == ActionType::SHIFT) {
            actionStr = "Shift " + std::to_string(act.value);
            out << std::left
                << std::setw(stepW)   << step
                << std::setw(stackW)  << stackStr
                << std::setw(inputW)  << remaining
                << std::setw(actionW) << actionStr << "\n";

            auto node = std::make_shared<TreeNode>(a, true);
            stack.push(act.value, a, node);
            ip++;

        } else if (act.type == ActionType::REDUCE) {
            const auto& prod = grammar.productions[act.value];
            actionStr = "Reduce by (" + std::to_string(act.value) + ") "
                      + prod.lhs + " -> ";
            if (prod.rhs.empty()) actionStr += "epsilon";
            else for (int i = 0; i < (int)prod.rhs.size(); i++) {
                if (i) actionStr += " ";
                actionStr += prod.rhs[i];
            }

            out << std::left
                << std::setw(stepW)   << step
                << std::setw(stackW)  << stackStr
                << std::setw(inputW)  << remaining
                << std::setw(actionW) << actionStr << "\n";

            auto parent = std::make_shared<TreeNode>(prod.lhs, false);

            int popCount = (int)prod.rhs.size();
            if (!prod.rhs.empty()) {
                int startIdx = (int)stack.data.size() - popCount;
                for (int i = startIdx; i < (int)stack.data.size(); i++) {
                    if (stack.data[i].node)
                        parent->children.push_back(stack.data[i].node);
                    else
                        parent->children.push_back(
                            std::make_shared<TreeNode>(stack.data[i].symbol, true));
                }
                stack.pop(popCount);
            } else {
                parent->children.push_back(std::make_shared<TreeNode>("ε", true));
            }

            int t = stack.topState();
            auto gotoIt = table.gotoTable.find(t);
            if (gotoIt == table.gotoTable.end() ||
                !gotoIt->second.count(prod.lhs)) {
                out << "ERROR: No GOTO entry for state " << t
                    << " on " << prod.lhs << "\n";
                error = true;
                break;
            }
            int nextState = gotoIt->second.at(prod.lhs);
            stack.push(nextState, prod.lhs, parent);

        } else if (act.type == ActionType::ACCEPT) {
            actionStr = "ACCEPT";
            out << std::left
                << std::setw(stepW)   << step
                << std::setw(stackW)  << stackStr
                << std::setw(inputW)  << remaining
                << std::setw(actionW) << actionStr << "\n";
            accepted = true;
            tree.root = stack.top().node;
            break;

        } else {
            actionStr = "ERROR: unexpected '" + a + "'";
            out << std::left
                << std::setw(stepW)   << step
                << std::setw(stackW)  << stackStr
                << std::setw(inputW)  << remaining
                << std::setw(actionW) << actionStr << "\n";
            error = true;
        }
        step++;
    }

    out << "\nResult: " << (accepted ? "String ACCEPTED" : "String REJECTED (syntax error)") << "\n";
    return accepted;
}

void LR1Parser::parseFile(const std::string& inputFile,
                          std::ostream& traceOut,
                          std::ostream& treeOut) {
    std::ifstream fin(inputFile);
    if (!fin.is_open()) {
        std::cerr << "Cannot open input file: " << inputFile << "\n";
        return;
    }

    std::string line;
    int count = 0;
    while (std::getline(fin, line)) {
        if (line.empty() || line[0] == '#') continue;
        count++;
        ParseTree tree;
        bool ok = parse(line, traceOut, tree);
        treeOut << "\n--- Parse Tree for: \"" << line << "\" ---\n";
        if (ok) {
            tree.print(treeOut);
        } else {
            treeOut << "(No tree - string rejected)\n";
        }
    }
    if (count == 0) {
        traceOut << "(No input strings found in file)\n";
    }
}

void LR1Parser::displayAll(std::ostream& out) const {
    grammar.display();
    grammar.displayFirstFollow();
    itemSets.displayLR1(out);
    table.display(out);
    table.displayConflicts(out);
}
