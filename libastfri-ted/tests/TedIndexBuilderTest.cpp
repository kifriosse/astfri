#include "TedTestUtils.hpp"

#include <astfri-ted/impl/index/TedIndexBuilder.hpp>
#include <astfri/impl/ExprFactory.hpp>
#include <astfri/impl/StmtFactory.hpp>

#include <catch2/catch_test_macros.hpp>

#include <vector>

using namespace astfri::ted;
using namespace astfri::ted::test;

// Index 0 of nodes / l / keyroots is always a filler, the real data is 1-indexed.

TEST_CASE( "build on a single leaf", "[ted][index]" ) {
    astfri::Expr* a = node("a");
    const TedIndex index = TedIndexBuilder::build(*a);

    REQUIRE(index.node_count() == 1);
    REQUIRE(index.nodes[1] == a);
    REQUIRE(index.l == std::vector<int>{0, 1});
    REQUIRE(index.keyroots == std::vector<int>{0, 1});
}

TEST_CASE( "build on the Zhang-Shasha example tree f(d(a, c(b)), e)", "[ted][index]" ) {
    astfri::Expr* f = node("f", {node("d", {node("a"), node("c", {node("b")})}), node("e")});

    const TedIndex index = TedIndexBuilder::build(*f);

    // postorder: 1:a 2:b 3:c 4:d 5:e 6:f
    REQUIRE(index.node_count() == 6);
    REQUIRE(index.nodes[6] == f);
    REQUIRE(index.l == std::vector<int>{0, 1, 2, 2, 1, 5, 1});
    REQUIRE(index.keyroots == std::vector<int>{0, 3, 5, 6});
}

TEST_CASE( "build skips a missing else branch (nullptr is not a node)", "[ted][index]" ) {
    auto& ef = astfri::ExprFactory::get_instance();
    auto& sf = astfri::StmtFactory::get_instance();

    // if (a < 1) { return 2; }
    astfri::LocalVarRefExpr* a  = ef.mk_local_var_ref("a");
    astfri::IntLiteralExpr* one = ef.mk_int_literal(1);
    astfri::BinOpExpr* cond     = ef.mk_bin_on(a, astfri::BinOpType::Less, one);
    astfri::IntLiteralExpr* two = ef.mk_int_literal(2);
    astfri::ReturnStmt* ret     = sf.mk_return(two);
    astfri::CompoundStmt* block = sf.mk_compound({ret});
    astfri::IfStmt* ifStmt      = sf.mk_if(cond, block, nullptr);

    const TedIndex index = TedIndexBuilder::build(*ifStmt);

    // postorder: 1:a 2:1 3:< 4:2 5:return 6:{} 7:if
    REQUIRE(index.nodes == std::vector<const astfri::ASTNode*>{nullptr, a, one, cond, two, ret, block, ifStmt});
    REQUIRE(index.l == std::vector<int>{0, 1, 2, 1, 4, 4, 4, 1});
    REQUIRE(index.keyroots == std::vector<int>{0, 2, 6, 7});
}

TEST_CASE( "compute_keyroots without nodes returns only the filler", "[ted][index]" ) {
    REQUIRE(TedIndexBuilder::compute_keyroots({}) == std::vector<int>{0});
    REQUIRE(TedIndexBuilder::compute_keyroots({0}) == std::vector<int>{0});
}
