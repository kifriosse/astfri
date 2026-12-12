#ifndef ASTFRI_TED_TED_HPP
#define ASTFRI_TED_TED_HPP

#include <astfri-ted/Config.hpp>
#include <astfri-ted/impl/distance/NodeComparator.hpp>
#include <astfri/impl/ASTNode.hpp>
#include <astfri/impl/Concepts.hpp>

#include <string_view>

namespace astfri::ted {

struct TedResult {
    int distance;
    int nodeCount1;
    int nodeCount2;

    double similarity() const;
};

class Ted {
public:
    static Ted create(Config config);
    static std::string_view version();

    Ted() = delete;
    Ted(const Ted& other) = delete;
    Ted(Ted&& other) = delete;
    Ted& operator=(const Ted& other) = delete;
    Ted& operator=(Ted&& other) = delete;

    TedResult compare(const astfri::ASTNode& tree1, const astfri::ASTNode& tree2) const;

private:
    explicit Ted(Config config); 

private:
    Config m_config;
    NodeComparator m_comparator;
};

static_assert(astfri::detail::IsLib<Ted, Config>);

} // namespace astfri::ted


#endif