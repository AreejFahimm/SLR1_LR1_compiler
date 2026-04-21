#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <chrono>

#include "grammar.h"
#include "items.h"
#include "parsing_table.h"
#include "slr_parser.h"
#include "lr1_parser.h"
#include "tree.h"

// ─── Utility: tee stream (writes to cout AND a file) ─────────────────────────
class Tee : public std::streambuf {
public:
    Tee(std::streambuf* sb1, std::streambuf* sb2) : sb1(sb1), sb2(sb2) {}
protected:
    int overflow(int c) override {
        if (c == EOF) return !EOF;
        if (sb1->sputc(c) == EOF || sb2->sputc(c) == EOF) return EOF;
        return c;
    }
private:
    std::streambuf *sb1, *sb2;
};

// ─── Comparison ────────────────═══════════════════════════════════════════════
void compareParserStats(const SLRParser& slr, const LR1Parser& lr1,
                        std::ostream& out) {
    // FIX: Changed Unicode box-drawing characters to ASCII
    out << "\n+------------------------------------------------------------+\n";
    out << "|              Parser Comparison Summary                     |\n";
    out << "+------------------------------------------------------------+\n";
    out << "| Metric                   SLR(1)          LR(1)             |\n";
    out << "+------------------------------------------------------------+\n";

    int slrStates = (int)slr.itemSets.lr0States.size();
    int lr1States = (int)lr1.itemSets.lr1States.size();
    int slrConf   = (int)slr.table.conflicts.size();
    int lr1Conf   = (int)lr1.table.conflicts.size();

    out << "| States                   " << slrStates
        << std::string(16 - std::to_string(slrStates).size(), ' ')
        << lr1States
        << std::string(16 - std::to_string(lr1States).size(), ' ') << "|\n";

    out << "| Conflicts                " << slrConf
        << std::string(16 - std::to_string(slrConf).size(), ' ')
        << lr1Conf
        << std::string(16 - std::to_string(lr1Conf).size(), ' ') << "|\n";

    out << "+------------------------------------------------------------+\n";

    if (slrConf > 0 && lr1Conf == 0) {
        out << "|  LR(1) resolves conflicts that SLR(1) cannot handle!       |\n";
    } else if (slrConf == 0 && lr1Conf == 0) {
        out << "|  Both parsers handle this grammar without conflicts.       |\n";
    } else if (slrConf > 0 && lr1Conf > 0) {
        out << "|  Both parsers have conflicts (grammar may be ambiguous).   |\n";
    }

    out << "|  LR(1) uses more states but is more powerful.              |\n";
    out << "+------------------------------------------------------------+\n";
}

// ─── Usage ─────────────────══════════════════════════════════════════════════
void printUsage(const char* prog) {
    std::cout << "\nUsage:\n";
    std::cout << "  " << prog << " --slr  <grammar_file> [input_file]\n";
    std::cout << "  " << prog << " --lr1  <grammar_file> [input_file]\n";
    std::cout << "  " << prog << " --both <grammar_file> [input_file]\n";
    std::cout << "\nExamples:\n";
    std::cout << "  " << prog << " --slr  input/grammar1.txt input/input_valid.txt\n";
    std::cout << "  " << prog << " --lr1  input/grammar_with_conflict.txt\n";
    std::cout << "  " << prog << " --both input/grammar1.txt input/input_valid.txt\n";
    std::cout << "\nOptions:\n";
    std::cout << "  --slr   Run only SLR(1) parser\n";
    std::cout << "  --lr1   Run only LR(1) parser\n";
    std::cout << "  --both  Run both parsers and compare\n";
    std::cout << "\nIf no input file is given, you can type strings interactively.\n\n";
}

// ─── Interactive mode ───────────────═════════════════════════════════════════
template<typename Parser>
void interactiveMode(Parser& parser, const std::string& parserName,
                     std::ostream& traceOut, std::ostream& treeOut) {
    std::cout << "\n[" << parserName << "] Interactive parsing mode.\n";
    std::cout << "Type input strings (one per line). Press Ctrl+D / Ctrl+Z to exit.\n\n";

    std::string line;
    while (std::cout << "> " && std::getline(std::cin, line)) {
        if (line.empty()) continue;
        ParseTree tree;
        parser.parse(line, traceOut, tree);
        treeOut << "\n--- Parse Tree for: \"" << line << "\" ---\n";
        if (tree.root) tree.print(treeOut);
        else treeOut << "(No tree)\n";
    }
}

// ─── Main ──────────────────────────══════════════════════════════════════════
int main(int argc, char* argv[]) {
    // FIX: Changed Unicode box-drawing characters to ASCII
    std::cout << "+-------------------------------------------+\n";
    std::cout << "|     Bottom-Up Parser (SLR/LR1) - CS4031   |\n";
    std::cout << "+-------------------------------------------+\n\n";

    if (argc < 3) {
        printUsage(argv[0]);
        return 1;
    }

    std::string mode(argv[1]);
    std::string grammarFile(argv[2]);
    std::string inputFile = (argc >= 4) ? argv[3] : "";

    bool doSLR  = (mode == "--slr"  || mode == "--both");
    bool doLR1  = (mode == "--lr1"  || mode == "--both");
    bool doBoth = (mode == "--both");

    if (!doSLR && !doLR1) {
        std::cerr << "Unknown mode: " << mode << "\n";
        printUsage(argv[0]);
        return 1;
    }

    // ── SLR ──
    if (doSLR) {
        // FIX: Changed Unicode box-drawing characters to ASCII
        std::cout << "\n+------------------------------+\n";
        std::cout << "|        SLR(1) Parser         |\n";
        std::cout << "+------------------------------+\n";

        SLRParser slrParser;
        if (!slrParser.build(grammarFile)) {
            std::cerr << "Failed to build SLR parser.\n";
            return 1;
        }

        // Output files
        std::ofstream slrItemsFile("output/slr_items.txt");
        std::ofstream slrTableFile("output/slr_parsing_table.txt");
        std::ofstream slrTraceFile("output/slr_trace.txt");
        std::ofstream slrTreeFile ("output/parse_trees.txt");

        slrParser.grammar.display();
        slrParser.grammar.displayFirstFollow();

        slrParser.itemSets.displayLR0(std::cout);
        slrParser.itemSets.displayLR0(slrItemsFile);

        slrParser.table.display(std::cout);
        slrParser.table.display(slrTableFile);
        slrParser.table.displayConflicts(std::cout);

        if (!inputFile.empty()) {
            slrParser.parseFile(inputFile, std::cout, std::cout);
            // Also write to files
            std::ofstream tf("output/slr_trace.txt");
            std::ofstream pf("output/parse_trees.txt");
            slrParser.parseFile(inputFile, tf, pf);
        } else {
            interactiveMode(slrParser, "SLR", std::cout, std::cout);
        }

        if (!doBoth) return 0;
    }

    // ── LR(1) ──
    if (doLR1) {
        // FIX: Changed Unicode box-drawing characters to ASCII
        std::cout << "\n+------------------------------+\n";
        std::cout << "|        LR(1) Parser          |\n";
        std::cout << "+------------------------------+\n";

        LR1Parser lr1Parser;
        if (!lr1Parser.build(grammarFile)) {
            std::cerr << "Failed to build LR(1) parser.\n";
            return 1;
        }

        std::ofstream lr1ItemsFile("output/lr1_items.txt");
        std::ofstream lr1TableFile("output/lr1_parsing_table.txt");

        lr1Parser.grammar.display();
        lr1Parser.grammar.displayFirstFollow();

        lr1Parser.itemSets.displayLR1(std::cout);
        lr1Parser.itemSets.displayLR1(lr1ItemsFile);

        lr1Parser.table.display(std::cout);
        lr1Parser.table.display(lr1TableFile);
        lr1Parser.table.displayConflicts(std::cout);

        if (!inputFile.empty()) {
            std::ofstream tf("output/lr1_trace.txt");
            std::ofstream pf("output/parse_trees.txt", std::ios::app);
            lr1Parser.parseFile(inputFile, std::cout, std::cout);
            lr1Parser.parseFile(inputFile, tf, pf);
        } else {
            interactiveMode(lr1Parser, "LR1", std::cout, std::cout);
        }

        if (!doBoth) return 0;
    }

    // ── Comparison (--both) ──
    if (doBoth) {
        SLRParser slrParser;
        LR1Parser lr1Parser;

        std::cout << "\n[Building SLR...]\n";
        if (!slrParser.build(grammarFile)) return 1;

        std::cout << "\n[Building LR(1)...]\n";
        if (!lr1Parser.build(grammarFile)) return 1;

        std::ofstream cmpFile("output/comparison.txt");
        compareParserStats(slrParser, lr1Parser, std::cout);
        compareParserStats(slrParser, lr1Parser, cmpFile);

        // Parse the same inputs with both
        if (!inputFile.empty()) {
            std::cout << "\n=== SLR(1) Parsing ===\n";
            std::ofstream slrTrace("output/slr_trace.txt");
            std::ofstream slrTree("output/parse_trees.txt");
            slrParser.parseFile(inputFile, std::cout, slrTree);
            slrParser.parseFile(inputFile, slrTrace, slrTree);

            std::cout << "\n=== LR(1) Parsing ===\n";
            std::ofstream lr1Trace("output/lr1_trace.txt");
            std::ofstream lr1Tree("output/parse_trees.txt", std::ios::app);
            lr1Parser.parseFile(inputFile, std::cout, lr1Tree);
            lr1Parser.parseFile(inputFile, lr1Trace, lr1Tree);
        }

        // Display tables
        std::ofstream slrTable("output/slr_parsing_table.txt");
        std::ofstream lr1Table("output/lr1_parsing_table.txt");
        std::ofstream slrItems("output/slr_items.txt");
        std::ofstream lr1Items("output/lr1_items.txt");
        std::ofstream augGram ("output/augmented_grammar.txt");

        slrParser.grammar.display();
        slrParser.itemSets.displayLR0(slrItems);
        slrParser.table.display(slrTable);

        lr1Parser.itemSets.displayLR1(lr1Items);
        lr1Parser.table.display(lr1Table);

        // Write augmented grammar
        slrParser.grammar.display();
        {
            std::streambuf* oldBuf = std::cout.rdbuf(augGram.rdbuf());
            slrParser.grammar.display();
            std::cout.rdbuf(oldBuf);
        }
    }

    std::cout << "\nAll output files written to output/ directory.\n";
    return 0;
}