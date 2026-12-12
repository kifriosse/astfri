#include <astfri-ted/impl/distance/ZhangShasha.hpp>

#include <algorithm>

namespace astfri::ted {

ZhangShasha::ZhangShasha(const TedIndex& tedIndex1, const TedIndex& tedIndex2, Costs costs, const NodeComparator& comparator) :
    m_tedIndex1(tedIndex1),
    m_tedIndex2(tedIndex2),
    m_costs(costs),
    m_comparator(comparator),
    m_td(tedIndex1.node_count() + 1,
               std::vector<int>(tedIndex2.node_count() + 1, 0)),

    m_fd(tedIndex1.node_count() + 1, // + 1 for empty trees
               std::vector<int>(tedIndex2.node_count() + 1, 0)) { }

int ZhangShasha::calculate_treedistance() {
    for (std::size_t i = 1; i < this->m_tedIndex1.keyroots.size(); ++i) {
        for (std::size_t j = 1; j < this->m_tedIndex2.keyroots.size(); ++j) {
            int keyrootI = this->m_tedIndex1.keyroots[i];
            int keyrootJ = this->m_tedIndex2.keyroots[j];

            this->calculate_treedistance(keyrootI, keyrootJ);
        }
    }

    return this->m_td[this->m_tedIndex1.node_count()][this->m_tedIndex2.node_count()];
}


bool ZhangShasha::are_nodes_equal(int i, int j) const {
    return this->m_comparator.equal(this->m_tedIndex1.nodes[i], this->m_tedIndex2.nodes[j]);
}

void ZhangShasha::calculate_treedistance(int i, int j) {
    const int li = this->m_tedIndex1.l[i];
    const int lj = this->m_tedIndex2.l[j];
    
    // base state
    this->m_fd[li - 1][lj - 1] = 0;

    // 0th row
    for (int j1 = lj; j1 <= j; ++j1) {
        this->m_fd[li - 1][j1] = this->m_fd[li - 1][j1 - 1] + this->m_costs.insert;
    }

    // 0th column
    for (int i1 = li; i1 <= i; ++i1) {
        this->m_fd[i1][lj - 1] = this->m_fd[i1 - 1][lj - 1] + this->m_costs.remove;
    }

    for (int i1 = li; i1 <= i; ++i1) {
        for (int j1 = lj; j1 <= j; ++j1) {
            
            // if equal, then we are still working iwith 2 trees
            if (this->m_tedIndex1.l[i1] == li && this->m_tedIndex2.l[j1] == lj) {
                this->m_fd[i1][j1] = std::min({
                    this->m_fd[i1 - 1][j1] + this->m_costs.remove,
                    this->m_fd[i1][j1 - 1] + this->m_costs.insert,

                    this->m_fd[i1 - 1][j1 - 1] +
                        (this->are_nodes_equal(i1, j1) ? 0 : this->m_costs.rename)
                });

                // because in this branch of code it's a tree we are working with and not forests,
                // save the actual tree distance, NOT the forest distance
                this->m_td[i1][j1] = this->m_fd[i1][j1];

            // forest
            } else {
                this->m_fd[i1][j1] = std::min({
                    // delete i1: its children just move one level up
                    // and become trees in the forest, nothing else changes
                    this->m_fd[i1 - 1][j1] + this->m_costs.remove,
                    this->m_fd[i1][j1 - 1] + this->m_costs.insert,
                    
                    // it is NOT enough to rename just one node
                    // renaming of one node would ignore the structure underneath it
                    //
                    // cost of how much it would take to transform such subtree is ALREADY calculated in treedistance matrix
                    this->m_fd[this->m_tedIndex1.l[i1] - 1][this->m_tedIndex2.l[j1] - 1] 
                        + this->m_td[i1][j1]
                });
            }

        }
    }
    
}


} // namespace astfri::ted