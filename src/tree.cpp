#include "tree.h"

void ParseTree::printNode(std::ostream& out,
                          const std::shared_ptr<TreeNode>& node,
                          const std::string& prefix,
                          bool isLast) const {
    if (!node) return;

    out << prefix;
    out << (isLast ? "`-- " : "|-- ");
    out << node->symbol << "\n";

    std::string childPrefix = prefix + (isLast ? "    " : "|   ");
    for (int i = 0; i < (int)node->children.size(); i++) {
        bool last = (i == (int)node->children.size() - 1);
        printNode(out, node->children[i], childPrefix, last);
    }
}

void ParseTree::print(std::ostream& out) const {
    if (!root) { out << "(empty tree)\n"; return; }
    out << root->symbol << "\n";
    for (int i = 0; i < (int)root->children.size(); i++) {
        bool last = (i == (int)root->children.size() - 1);
        printNode(out, root->children[i], "", last);
    }
}