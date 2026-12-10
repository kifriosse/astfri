#include <astfri-ted/impl/TedIndexBuilder.hpp>
#include <astfri-ted/impl/TedIndex.hpp>
#include <astfri/impl/ASTNode.hpp>

#include <algorithm>
#include <vector>

namespace astfri::ted {

TedIndexVisitor::TedIndexVisitor(TedIndex& indexToFill) : 
    m_index(indexToFill), m_stack(), m_counter(0) {
        this->m_index.nodes.push_back(nullptr); // fill for 1-indexed
        this->m_index.l.push_back(0); // fill for 1-indexed
    }

void TedIndexVisitor::on_enter(const astfri::ASTNode& node) {
    (void)node;

    this->m_stack.push_back(this->m_counter + 1);
}

void TedIndexVisitor::on_exit(const astfri::ASTNode& node) {
    this->m_counter++;
    this->m_index.nodes.push_back(&node); 
    this->m_index.l.push_back(this->m_stack.back()); // leftmost
    this->m_stack.pop_back();
}


TedIndex TedIndexBuilder::build(const astfri::ASTNode& root) {
    TedIndex tedIndex;
    TedIndexVisitor tedIndexVisitor(tedIndex);

    // TODO const_cast not nice
    const_cast<astfri::ASTNode&>(root).accept(tedIndexVisitor); 
    tedIndex.keyroots = compute_keyroots(tedIndex.l);

    return tedIndex;
}

std::vector<int> TedIndexBuilder::compute_keyroots(const std::vector<int>& l) {
    std::vector<int> keyroots;
    std::vector<bool> seen(l.size(), false);

    // for every unique value in l
    // find the node with largest postorder number that has the same l uniq value

    // going from the opposite end ensures that we are getting the highest
    // values of postorder numbering first and then discarding the lower ones,
    for (int i = l.size() - 1; i >= 1; i--) {
        if (seen[l[i]])
            continue;

        seen[l[i]] = true; // index here is the leftmost node
        keyroots.push_back(i); //   here is the highest postorder number of node that has leftmost of l[i]
    }
    keyroots.push_back(0); // for 1 - indexed filler that will be at the start after reverse
    std::reverse(keyroots.begin(), keyroots.end());

    return keyroots;
}

} // namespace astfri::ted

