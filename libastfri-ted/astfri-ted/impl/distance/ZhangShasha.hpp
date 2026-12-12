#ifndef ASTFRI_TED_IMPL_DISTANCE_ZHANG_SHASHA_HPP
#define ASTFRI_TED_IMPL_DISTANCE_ZHANG_SHASHA_HPP

#include <astfri-ted/impl/index/TedIndex.hpp>
#include <astfri-ted/impl/Costs.hpp>
#include <astfri-ted/impl/distance/NodeComparator.hpp>

#include <vector>

namespace astfri::ted {
class ZhangShasha {
public:
    ZhangShasha(const TedIndex& tedIndex1,
        const TedIndex& tedIndex2,
        Costs costs,
        const NodeComparator& comparator);
    
    int calculate_treedistance();

private:
    bool are_nodes_equal(int i, int j) const;
    void calculate_treedistance(int i, int j);

private:
    const TedIndex& m_tedIndex1;
    const TedIndex& m_tedIndex2;
    const Costs m_costs;
    const NodeComparator& m_comparator;

    // treedistance matrix
    std::vector<std::vector<int>> m_td;

    // this forestdistance matrix is reused across calculations
    // every calculation uses only a sub-part of the matrix which it needs for efficiency
    //
    // 0th indexes mean forests with 0 nodes
    std::vector<std::vector<int>> m_fd;
};

} // namespace astfri::ted

#endif