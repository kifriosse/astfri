#include <astfri-ted/Ted.hpp>
#include <astfri-ted/impl/index/TedIndexBuilder.hpp>
#include <astfri-ted/impl/distance/ZhangShasha.hpp>

#include <utility>

namespace astfri::ted {

double TedResult::similarity() const {
    // TODO works only on default 1, 1, 1 costs
    return 1.0 - (static_cast<double>(distance) / (nodeCount1 + nodeCount2));
}

Ted::Ted(Config config) : m_config(std::move(config)), m_comparator(this->m_config.attributes) { }

Ted Ted::create(Config config) {
    return Ted(std::move(config));
}

std::string_view Ted::version() {
    return ASTFRI_VERSION;
}


TedResult Ted::compare(const astfri::ASTNode& tree1, const astfri::ASTNode& tree2) const {
    TedIndex tedIndex1 = TedIndexBuilder::build(tree1);
    TedIndex tedIndex2 = TedIndexBuilder::build(tree2);

    ZhangShasha zhangShasha(tedIndex1, tedIndex2, this->m_config.costs, this->m_comparator);

    return {.distance = zhangShasha.calculate_treedistance(), 
            .nodeCount1 = tedIndex1.node_count(),
            .nodeCount2 = tedIndex2.node_count()};
}

} // namespace astfri::ted
