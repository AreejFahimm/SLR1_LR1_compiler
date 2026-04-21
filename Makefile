CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2
SRCDIR   = src
OUTDIR   = output

SRCS = $(SRCDIR)/main.cpp \
       $(SRCDIR)/grammar.cpp \
       $(SRCDIR)/items.cpp \
       $(SRCDIR)/parsing_table.cpp \
       $(SRCDIR)/slr_parser.cpp \
       $(SRCDIR)/lr1_parser.cpp \
       $(SRCDIR)/stack.cpp \
       $(SRCDIR)/tree.cpp

TARGET = parser

.PHONY: all clean run-slr run-lr1 run-both

all: $(TARGET)

$(TARGET): $(SRCS)
	@mkdir -p $(OUTDIR)
	$(CXX) $(CXXFLAGS) -o $@ $^
	@echo "Build successful. Run with: ./$(TARGET) --help"

# ── Quick targets ──────────────────────────────────────────────────────────────
run-slr: all
	./$(TARGET) --slr input/grammar1.txt input/input_valid.txt

run-lr1: all
	./$(TARGET) --lr1 input/grammar1.txt input/input_valid.txt

run-both: all
	./$(TARGET) --both input/grammar1.txt input/input_valid.txt

run-conflict: all
	./$(TARGET) --both input/grammar_with_conflict.txt input/input_conflict_valid.txt

run-invalid: all
	./$(TARGET) --slr input/grammar1.txt input/input_invalid.txt

# Run all grammars
run-all: all
	@echo "=== Grammar 1 (SLR) ==="
	./$(TARGET) --both input/grammar1.txt input/input_valid.txt
	@echo ""
	@echo "=== Grammar 2 (LR1) ==="
	./$(TARGET) --both input/grammar2.txt input/input_valid.txt
	@echo ""
	@echo "=== Grammar 3 (Simple) ==="
	./$(TARGET) --both input/grammar3.txt input/input_valid.txt
	@echo ""
	@echo "=== Conflict Grammar ==="
	./$(TARGET) --both input/grammar_with_conflict.txt input/input_conflict_valid.txt

clean:
	rm -f $(TARGET)
	rm -f $(OUTDIR)/*.txt

valgrind: all
	valgrind --leak-check=full --error-exitcode=1 \
	  ./$(TARGET) --both input/grammar1.txt input/input_valid.txt
