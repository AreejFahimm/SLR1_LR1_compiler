#include "grammar.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <stdexcept>

static std::string trim(const std::string& s) {
    size_t l = s.find_first_not_of(" \t\r\n");
    if (l == std::string::npos) return "";
    size_t r = s.find_last_not_of(" \t\r\n");
    return s.substr(l, r - l + 1);
}

std::vector<std::string> Grammar::tokenize(const std::string& line) const {
    std::vector<std::string> tokens;
    std::istringstream iss(line);
    std::string tok;
    while (iss >> tok) tokens.push_back(tok);
    return tokens;
}

bool Grammar::readFromFile(const std::string& filename) {
    std::ifstream fin(filename);
    if (!fin.is_open()) {
        std::cerr << "Error: Cannot open grammar file: " << filename << "\n";
        return false;
    }

    std::string line;
    bool firstProduction = true;

    while (std::getline(fin, line)) {
        line = trim(line);
        if (line.empty() || line[0] == '#') continue;

        // Find "->"
        size_t arrowPos = line.find("->");
        if (arrowPos == std::string::npos) continue;

        std::string lhs = trim(line.substr(0, arrowPos));
        std::string rhsPart = trim(line.substr(arrowPos + 2));

        if (lhs.empty()) continue;

        // Register the non-terminal
        nonTerminals.insert(lhs);

        if (firstProduction) {
            startSymbol = lhs;
            firstProduction = false;
        }

        // Split by '|'
        std::vector<std::string> alternatives;
        std::string cur;
        for (char c : rhsPart) {
            if (c == '|') {
                alternatives.push_back(trim(cur));
                cur.clear();
            } else {
                cur += c;
            }
        }
        alternatives.push_back(trim(cur));

        for (const std::string& alt : alternatives) {
            Production p;
            p.lhs = lhs;

            if (alt == "epsilon" || alt == "@") {
                // epsilon production - rhs stays empty
            } else {
                std::vector<std::string> syms = tokenize(alt);
                p.rhs = syms;
            }
            productions.push_back(p);
        }
    }

    fin.close();

    // Identify terminals: symbols that appear in RHS but are not non-terminals
    // We do a two-pass: first collect all RHS symbols, then determine
    for (const auto& p : productions) {
        for (const auto& sym : p.rhs) {
            if (nonTerminals.find(sym) == nonTerminals.end() &&
                sym != "epsilon" && sym != "@") {
                terminals.insert(sym);
            }
        }
    }

    // Add $ to terminals
    terminals.insert("$");

    return true;
}

void Grammar::augment() {
    // Create new start symbol: append "Prime" to avoid collision
    augStartSymbol = startSymbol + "Prime";
    // Make sure it doesn't already exist
    while (nonTerminals.count(augStartSymbol)) {
        augStartSymbol += "Prime";
    }

    Production augProd;
    augProd.lhs = augStartSymbol;
    augProd.rhs = {startSymbol};

    // Insert at front
    productions.insert(productions.begin(), augProd);
    nonTerminals.insert(augStartSymbol);
}

bool Grammar::isTerminal(const std::string& sym) const {
    return terminals.count(sym) > 0;
}

bool Grammar::isNonTerminal(const std::string& sym) const {
    return nonTerminals.count(sym) > 0;
}

bool Grammar::isEpsilon(const std::string& sym) const {
    return sym == "epsilon" || sym == "@";
}

void Grammar::computeFirst() {
    // Initialize FIRST sets
    for (const auto& nt : nonTerminals) firstSets[nt] = {};
    for (const auto& t  : terminals)   firstSets[t]  = {t};

    bool changed = true;
    while (changed) {
        changed = false;
        for (const auto& p : productions) {
            auto& fs = firstSets[p.lhs];
            size_t before = fs.size();

            if (p.rhs.empty()) {
                // epsilon production
                if (!fs.count("epsilon")) { fs.insert("epsilon"); }
            } else {
                // Add FIRST of each symbol until we hit one without epsilon
                bool allHaveEpsilon = true;
                for (const auto& sym : p.rhs) {
                    const auto& symFirst = firstSets[sym];
                    for (const auto& f : symFirst) {
                        if (f != "epsilon") fs.insert(f);
                    }
                    if (!symFirst.count("epsilon")) {
                        allHaveEpsilon = false;
                        break;
                    }
                }
                if (allHaveEpsilon) fs.insert("epsilon");
            }

            if (fs.size() != before) changed = true;
        }
    }
}

std::set<std::string> Grammar::firstOfSequence(const std::vector<std::string>& seq, int startIdx) const {
    std::set<std::string> result;
    bool allEpsilon = true;

    for (int i = startIdx; i < (int)seq.size(); i++) {
        const std::string& sym = seq[i];
        auto it = firstSets.find(sym);
        if (it == firstSets.end()) {
            // Unknown symbol - treat as terminal
            result.insert(sym);
            allEpsilon = false;
            break;
        }
        const auto& sf = it->second;
        for (const auto& f : sf) {
            if (f != "epsilon") result.insert(f);
        }
        if (!sf.count("epsilon")) {
            allEpsilon = false;
            break;
        }
    }
    if (allEpsilon) result.insert("epsilon");
    return result;
}

void Grammar::computeFollow() {
    for (const auto& nt : nonTerminals) followSets[nt] = {};

    // FOLLOW(start augmented) contains $
    followSets[augStartSymbol].insert("$");

    bool changed = true;
    while (changed) {
        changed = false;
        for (const auto& p : productions) {
            for (int i = 0; i < (int)p.rhs.size(); i++) {
                const std::string& sym = p.rhs[i];
                if (!isNonTerminal(sym)) continue;

                auto& fs = followSets[sym];
                size_t before = fs.size();

                // FIRST of the rest of the production
                auto firstRest = firstOfSequence(p.rhs, i + 1);

                for (const auto& f : firstRest) {
                    if (f != "epsilon") fs.insert(f);
                }

                // If rest can derive epsilon, add FOLLOW(lhs)
                if (firstRest.count("epsilon")) {
                    const auto& lhsFollow = followSets[p.lhs];
                    fs.insert(lhsFollow.begin(), lhsFollow.end());
                }

                if (fs.size() != before) changed = true;
            }
        }
    }
}

void Grammar::display() const {
    std::cout << "\n=== Grammar ===\n";
    std::cout << "Start Symbol: " << augStartSymbol << "\n\n";
    for (int i = 0; i < (int)productions.size(); i++) {
        const auto& p = productions[i];
        std::cout << "  (" << i << ") " << p.lhs << " -> ";
        if (p.rhs.empty()) std::cout << "epsilon";
        else for (int j = 0; j < (int)p.rhs.size(); j++) {
            if (j) std::cout << " ";
            std::cout << p.rhs[j];
        }
        std::cout << "\n";
    }

    std::cout << "\nTerminals: { ";
    for (const auto& t : terminals) std::cout << t << " ";
    std::cout << "}\n";

    std::cout << "Non-Terminals: { ";
    for (const auto& nt : nonTerminals) std::cout << nt << " ";
    std::cout << "}\n";
}

void Grammar::displayFirstFollow() const {
    std::cout << "\n=== FIRST Sets ===\n";
    for (const auto& nt : nonTerminals) {
        std::cout << "  FIRST(" << nt << ") = { ";
        const auto& fs = firstSets.at(nt);
        for (const auto& f : fs) std::cout << f << " ";
        std::cout << "}\n";
    }

    std::cout << "\n=== FOLLOW Sets ===\n";
    for (const auto& nt : nonTerminals) {
        std::cout << "  FOLLOW(" << nt << ") = { ";
        const auto& fs = followSets.at(nt);
        for (const auto& f : fs) std::cout << f << " ";
        std::cout << "}\n";
    }
}
