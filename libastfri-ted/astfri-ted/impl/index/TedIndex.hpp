#ifndef ASTFRI_TED_IMPL_INDEX_TED_INDEX_HPP
#define ASTFRI_TED_IMPL_INDEX_TED_INDEX_HPP

#include <astfri/impl/ASTNode.hpp>

#include <vector>

namespace astfri::ted {

struct TedIndex {
    std::vector<const astfri::ASTNode*> nodes; // 1 - indexed

    // postorder assigned number of the leftmost leaf in sub-tree of the node i
    std::vector<int> l; // 1 - indexed
    
    // these must be in increasing order as to have the smaller subtrees be already calculated
    // in treedist matrix 
    std::vector<int> keyroots; // 1 - indexed

    int node_count() const;
};

} // namespace astfri::ted

#endif
