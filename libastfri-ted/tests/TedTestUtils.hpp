#ifndef ASTFRI_TED_TESTS_TED_TEST_UTILS_HPP
#define ASTFRI_TED_TESTS_TED_TEST_UTILS_HPP

#include <astfri-ted/Config.hpp>
#include <astfri-ted/ZhangShasha.hpp>
#include <astfri-ted/impl/NodeComparator.hpp>
#include <astfri-ted/impl/TedIndex.hpp>
#include <astfri-ted/impl/TedIndexBuilder.hpp>
#include <astfri/impl/ExprFactory.hpp>

#include <string>
#include <vector>

namespace astfri::ted::test {

// TedIndexBuilder + NodeComparator + ZhangShasha on two trees
inline int compute_ted(const ASTNode& a, const ASTNode& b, const Config& config = Config::create_default()) {
    const TedIndex indexA = TedIndexBuilder::build(a);
    const TedIndex indexB = TedIndexBuilder::build(b);
    NodeComparator comparator(config.attributes);
    ZhangShasha zs(indexA, indexB, config.costs, comparator);
    return zs.calculate_treedistance();
}

// generic tree node: function name is the label, args are the children
// f(d(a), e) = node("f", {node("d", {node("a")}), node("e")})
inline Expr* node(std::string label, std::vector<Expr*> children = {}) {
    return ExprFactory::get_instance().mk_function_call(std::move(label), std::move(children));
}

} // namespace astfri::ted::test

#endif
