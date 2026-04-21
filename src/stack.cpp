#include "stack.h"
#include <sstream>

void ParserStack::push(int state, const std::string& sym, std::shared_ptr<TreeNode> node) {
    data.push_back({state, sym, node});
}

void ParserStack::pop(int count) {
    for (int i = 0; i < count && !data.empty(); i++) {
        data.pop_back();
    }
}

int ParserStack::topState() const {
    if (data.empty()) return 0;
    return data.back().state;
}

std::string ParserStack::toString() const {
    std::ostringstream oss;
    for (const auto& e : data) {
        oss << e.state;
        if (!e.symbol.empty()) oss << " " << e.symbol << " ";
    }
    return oss.str();
}
