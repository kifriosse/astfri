#ifndef ASTFRI_TED_IMPL_INDEX_TED_INDEX_BUILDER_HPP
#define ASTFRI_TED_IMPL_INDEX_TED_INDEX_BUILDER_HPP

#include <astfri-ted/impl/index/PostOrderVisitorAdapter.hpp>
#include <astfri-ted/impl/index/TedIndex.hpp>
#include <astfri/impl/ASTNode.hpp>

#include <vector>

namespace astfri::ted {

class TedIndexVisitor : public PostOrderVisitorAdapter {
public:
    explicit TedIndexVisitor(TedIndex& indexToFill);
protected:
    void on_enter(const astfri::ASTNode& node) override;  // push(counter + 1)
    void on_exit(const astfri::ASTNode& node) override;   // counter++, nodes.push_back(&node), l.push_back(pop)

private:
    TedIndex& m_index; // the structure to fill
    std::vector<int> m_stack; // holds the postorder numbers of leftmost leafs
    int m_counter;        // counter for postorder numbering
};



class TedIndexBuilder {
public:
    TedIndexBuilder() = delete;

    static TedIndex build(const astfri::ASTNode& root);

    static std::vector<int> compute_keyroots(const std::vector<int>& l);
};

} // namespace astfri::ted

#endif
