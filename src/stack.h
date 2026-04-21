#ifndef STACK_H
#define STACK_H

#include "tree.h"
#include <vector>
#include <string>
#include <memory>

struct StackEntry {
    int state;
    std::string symbol;   // symbol on top of state
    std::shared_ptr<TreeNode> node; // for parse tree
};

class ParserStack {
public:
    std::vector<StackEntry> data;

    void push(int state, const std::string& sym, std::shared_ptr<TreeNode> node = nullptr);
    void pop(int count);

    int topState() const;
    std::string toString() const; // for tracing

    bool empty() const { return data.empty(); }
    size_t size() const { return data.size(); }
    const StackEntry& top() const { return data.back(); }
};

#endif
