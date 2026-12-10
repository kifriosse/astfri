#include "TedTestUtils.hpp"

#include <catch2/catch_test_macros.hpp>

// Zhang-Shasha on generic labeled ordered trees built with node(), see TedTestUtils.hpp.

using namespace astfri::ted;
using namespace astfri::ted::test;

namespace {

// default config, but node() labels (function names) are compared
Config labeled_config() {
    Config config = Config::create_default();
    config.attributes.functionCallName = true;
    return config;
}

} // namespace

TEST_CASE( "TED of two separately built identical trees is 0", "[ted][labeled]" ) {
    astfri::Expr* t1 = node("f", {node("d", {node("a"), node("c", {node("b")})}), node("e")});
    astfri::Expr* t2 = node("f", {node("d", {node("a"), node("c", {node("b")})}), node("e")});

    REQUIRE(t1 != t2);
    REQUIRE(compute_ted(*t1, *t2, labeled_config()) == 0);
}

TEST_CASE( "TED of two single nodes", "[ted][labeled]" ) {
    REQUIRE(compute_ted(*node("a"), *node("a"), labeled_config()) == 0);
    REQUIRE(compute_ted(*node("a"), *node("b"), labeled_config()) == 1); // rename
}

TEST_CASE( "TED deleting an inner node moves its children up, cost 1", "[ted][labeled]" ) {
    // f(g(a, b))  ->  f(a, b)
    astfri::Expr* t1 = node("f", {node("g", {node("a"), node("b")})});
    astfri::Expr* t2 = node("f", {node("a"), node("b")});

    REQUIRE(compute_ted(*t1, *t2, labeled_config()) == 1);
}

TEST_CASE( "TED uses insert / remove / rename costs from config", "[ted][labeled][costs]" ) {
    Config config = labeled_config();
    config.costs = {.remove = 1, .insert = 2, .rename = 5};

    REQUIRE(compute_ted(*node("a"), *node("f", {node("a")}), config) == 2); // 1 insert
    REQUIRE(compute_ted(*node("f", {node("a")}), *node("a"), config) == 1); // 1 remove
    REQUIRE(compute_ted(*node("a"), *node("b"), config) == 3);              // remove + insert < rename
}
