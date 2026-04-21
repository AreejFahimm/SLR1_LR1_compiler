#ifndef TREE_H
#define TREE_H

#include <string>
#include <vector>
#include <memory>
#include <iostream>

struct TreeNode {
    std::string symbol;
    std::vector<std::shared_ptr<TreeNode>> children;
    bool isLeaf;

    TreeNode(const std::string& sym, bool leaf = false)
        : symbol(sym), isLeaf(leaf) {}
};

class ParseTree {
public:
    std::shared_ptr<TreeNode> root;

    void print(std::ostream& out) const;
    void printNode(std::ostream& out, const std::shared_ptr<TreeNode>& node,
                   const std::string& prefix, bool isLast) const;
};

#endif
