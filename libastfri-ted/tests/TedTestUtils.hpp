#ifndef ASTFRI_TED_TESTS_TED_TEST_UTILS_HPP
#define ASTFRI_TED_TESTS_TED_TEST_UTILS_HPP

#include <astfri-ted/Ted.hpp>
#include <astfri/impl/ExprFactory.hpp>

#include <string>
#include <utility>
#include <vector>

namespace astfri::ted::test {

inline int compute_ted(const ASTNode& a, const ASTNode& b, const Config& config = Config::create_default()) {
    return Ted::create(config).compare(a, b).distance;
}

// generic tree node: function name is the label, args are the children
// f(d(a), e) = node("f", {node("d", {node("a")}), node("e")})
inline Expr* node(std::string label, std::vector<Expr*> children = {}) {
    return ExprFactory::get_instance().mk_function_call(std::move(label), std::move(children));
}

} // namespace astfri::ted::test

#endif
