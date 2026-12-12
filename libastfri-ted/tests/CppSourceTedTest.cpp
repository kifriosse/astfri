#include "TedTestUtils.hpp"

#include <astfri-cpp/ASTBuilder.hpp>

#include <catch2/catch_test_macros.hpp>

#include <sstream>
#include <string>

// int f(int x) { int y = x + 1; return y; } (14 nodes):
//
// TranslationUnit
//   FunctionDefStmt
//     IntType
//     ParamVarDefStmt
//       IntType
//     CompoundStmt
//       MultiVarDefStmt
//         LocalVarDefStmt
//           IntType
//           BinOpExpr
//             ParamVarRefExpr
//             IntLiteralExpr
//       ReturnStmt
//         LocalVarRefExpr

using namespace astfri::ted::test;

namespace {

astfri::TranslationUnit load_cpp(const std::string& source) {
    auto builder = astfri::cpp::ASTBuilder::create(astfri::cpp::Config::create_default());
    std::istringstream stream(source);
    return builder.load_file(stream);
}

const std::string original = R"(
    int f(int x) {
        int y = x + 1;
        return y;
    }
)";

} // namespace

TEST_CASE( "C++: renamed identifiers give TED 0", "[ted][cpp][rename]" ) {
    const std::string renamed = R"(
        int g(int p) {
            int q = p + 1;
            return q;
        }
    )";
    REQUIRE(compute_ted(load_cpp(original), load_cpp(renamed)) == 0);
}

TEST_CASE( "C++: changed literal costs 1", "[ted][cpp]" ) {
    const std::string changed = R"(
        int f(int x) {
            int y = x + 2;
            return y;
        }
    )";
    REQUIRE(compute_ted(load_cpp(original), load_cpp(changed)) == 1);
}

TEST_CASE( "C++: inserted dead code costs its node count", "[ted][cpp][deadcode]" ) {
    const std::string withDead = R"(
        int f(int x) {
            int y = x + 1;
            int dead = 0;
            return y;
        }
    )";
    // int dead = 0; gives MultiVarDefStmt, LocalVarDefStmt, IntType, IntLiteralExpr
    REQUIRE(compute_ted(load_cpp(original), load_cpp(withDead)) == 4);
}
