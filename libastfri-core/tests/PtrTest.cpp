#include <astfri/Astfri.hpp>
#include <astfri/impl/tools/SumPtr.hpp>

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cstddef>
#include <tuple>
#include <type_traits>
#include <utility>

using namespace astfri;
using namespace astfri::tp;


namespace {


using IntOrFloat = SumPtr<IntLiteralExpr, FloatLiteralExpr>;
using IfaceOrClass = SumPtr<InterfaceType, ClassType>;
using Mixed = SumPtr<IntLiteralExpr, ClassDefStmt, IntType>;


// Nodes with static storage duration, so that their addresses are constant
// expressions and can be held by constexpr SumPtr objects.
IntLiteralExpr g_int_node;
FloatLiteralExpr g_float_node;

constexpr IntOrFloat g_const_empty;
constexpr IntOrFloat g_const_empty_2;
constexpr IntOrFloat g_const_int{&g_int_node};
constexpr IntOrFloat g_const_int_2{&g_int_node};
constexpr IntOrFloat g_const_float{&g_float_node};


// Detection helpers. They are concepts (templated entities), so an invalid
// expression yields false instead of a hard error.
template<typename S, typename T>
concept CanCastTo = requires(S s) { s.template as<T>(); };

template<typename S, typename T>
concept CanCheck = requires(const S s) { s.template is<T>(); };

template<typename S, typename T>
concept CanAssignPtr = requires(S s, T *p) { s = p; };


// A handful of nodes from different branches of the hierarchy.
using SampleNodes = std::tuple<
    IntLiteralExpr,
    BinOpExpr,
    IfExpr,
    LocalVarDefStmt,
    ClassDefStmt,
    IfStmt,
    ForEachStmt,
    IntType,
    ClassType,
    InterfaceType,
    LambdaType>;


} // namespace


TEST_CASE( "`SumPtr` helper concepts", "[sum-ptr]" ) {

    SECTION( "IsASTNode" ) {
        STATIC_REQUIRE( IsASTNode<ASTNode> );
        STATIC_REQUIRE( IsASTNode<Expr> );
        STATIC_REQUIRE( IsASTNode<IntLiteralExpr> );
        STATIC_REQUIRE( IsASTNode<ClassDefStmt> );
        STATIC_REQUIRE( IsASTNode<ClassType> );

        STATIC_REQUIRE_FALSE( IsASTNode<int> );
        STATIC_REQUIRE_FALSE( IsASTNode<int *> );
        STATIC_REQUIRE_FALSE( IsASTNode<std::tuple<int>> );
    }

    SECTION( "IsOneOf" ) {
        STATIC_REQUIRE( IsOneOf<int, int> );
        STATIC_REQUIRE( IsOneOf<int, char, int> );
        STATIC_REQUIRE( IsOneOf<int, int, char> );

        STATIC_REQUIRE_FALSE( IsOneOf<int> );
        STATIC_REQUIRE_FALSE( IsOneOf<int, char, long> );
        STATIC_REQUIRE_FALSE( IsOneOf<int, const int> );
    }

    SECTION( "IsOneOf is an exact match, not an is-a check" ) {
        STATIC_REQUIRE( IsOneOf<IntLiteralExpr, IntLiteralExpr, FloatLiteralExpr> );
        STATIC_REQUIRE_FALSE( IsOneOf<IntLiteralExpr, LiteralExpr> );
        STATIC_REQUIRE_FALSE( IsOneOf<IntLiteralExpr, Expr, ASTNode> );
    }
}


TEST_CASE( "`SumPtr` construction", "[sum-ptr]" ) {

    SECTION( "can be constructed from a pointer to each allowed type" ) {
        IntLiteralExpr int_node;
        FloatLiteralExpr float_node;

        IntOrFloat a{&int_node};
        IntOrFloat b{&float_node};

        REQUIRE( a.as<IntLiteralExpr>() == &int_node );
        REQUIRE( b.as<FloatLiteralExpr>() == &float_node );
    }

    SECTION( "converts implicitly from a pointer" ) {
        ClassType node;
        SumPtr<InterfaceType, ClassType> p = &node;

        REQUIRE( p.is<ClassType>() );
        STATIC_REQUIRE( std::is_convertible_v<ClassType *, SumPtr<InterfaceType, ClassType>> );
        STATIC_REQUIRE( std::is_convertible_v<InterfaceType *, SumPtr<InterfaceType, ClassType>> );
    }

    SECTION( "a null pointer throws" ) {
        using IntOrFloat = SumPtr<IntLiteralExpr, FloatLiteralExpr>;

        IntLiteralExpr *null_ptr = nullptr;

        REQUIRE_THROWS_AS( IntOrFloat{null_ptr}, UninitializedException );
    }

    SECTION( "a default constructed pointer is uninitialized" ) {
        const SumPtr<IntLiteralExpr, FloatLiteralExpr> p;

        REQUIRE_THROWS_AS( p.as<IntLiteralExpr>(), UninitializedException );
        REQUIRE_THROWS_AS( p.as<FloatLiteralExpr>(), UninitializedException );
        REQUIRE_THROWS_AS( p.is<IntLiteralExpr>(), UninitializedException );
        REQUIRE_THROWS_AS( p.is<FloatLiteralExpr>(), UninitializedException );
    }

    SECTION( "uninitialized pointer throws also through a const reference" ) {
        const SumPtr<IntLiteralExpr, FloatLiteralExpr> p;

        REQUIRE_THROWS_AS( p.as<IntLiteralExpr>(), UninitializedException );
        REQUIRE_THROWS_AS( p.is<IntLiteralExpr>(), UninitializedException );
    }

    SECTION( "pointers of types outside the allowed set are rejected" ) {
        using IntOrFloat = SumPtr<IntLiteralExpr, FloatLiteralExpr>;
        using IfaceOrClass = SumPtr<InterfaceType, ClassType>;

        STATIC_REQUIRE_FALSE( std::is_constructible<IntOrFloat, IntType *>::value );
        STATIC_REQUIRE_FALSE( std::is_constructible<IntOrFloat, ClassDefStmt *>::value );
        STATIC_REQUIRE_FALSE( std::is_constructible<IntOrFloat, ASTNode *>::value );
        STATIC_REQUIRE_FALSE( std::is_constructible<IfaceOrClass, IntType *>::value );
        STATIC_REQUIRE_FALSE( std::is_constructible<IntOrFloat, int *>::value );
    }

    SECTION( "nullptr literal and const pointers are rejected" ) {
        STATIC_REQUIRE_FALSE( std::is_constructible_v<IntOrFloat, std::nullptr_t> );
        STATIC_REQUIRE_FALSE( std::is_constructible_v<IntOrFloat, const IntLiteralExpr *> );
    }

    SECTION( "only the exact type is accepted, not types derived from it" ) {
        STATIC_REQUIRE( std::is_constructible_v<SumPtr<Expr>, Expr *> );
        STATIC_REQUIRE_FALSE( std::is_constructible_v<SumPtr<Expr>, BinOpExpr *> );
    }
}


TEST_CASE( "`SumPtr::as`", "[sum-ptr]" ) {

    SECTION( "returns the held node when asked for its type" ) {
        IntLiteralExpr node;
        IntOrFloat p{&node};

        REQUIRE( p.as<IntLiteralExpr>() == &node );
    }

    SECTION( "returns nullptr for another allowed type" ) {
        IntLiteralExpr node;
        IntOrFloat p{&node};

        REQUIRE( p.as<FloatLiteralExpr>() == nullptr );
    }

    SECTION( "works for every position in the type list" ) {
        IntLiteralExpr int_node;
        ClassDefStmt class_node;
        IntType type_node;

        Mixed first{&int_node};
        Mixed second{&class_node};
        Mixed third{&type_node};

        REQUIRE( first.as<IntLiteralExpr>() == &int_node );
        REQUIRE( first.as<ClassDefStmt>() == nullptr );
        REQUIRE( first.as<IntType>() == nullptr );

        REQUIRE( second.as<IntLiteralExpr>() == nullptr );
        REQUIRE( second.as<ClassDefStmt>() == &class_node );
        REQUIRE( second.as<IntType>() == nullptr );

        REQUIRE( third.as<IntLiteralExpr>() == nullptr );
        REQUIRE( third.as<ClassDefStmt>() == nullptr );
        REQUIRE( third.as<IntType>() == &type_node );
    }

    SECTION( "similarly named types are not confused" ) {
        ClassType class_type;
        InterfaceType iface_type;
        IfaceOrClass a{&class_type};
        IfaceOrClass b{&iface_type};

        REQUIRE( a.as<ClassType>() == &class_type );
        REQUIRE( a.as<InterfaceType>() == nullptr );
        REQUIRE( b.as<InterfaceType>() == &iface_type );
        REQUIRE( b.as<ClassType>() == nullptr );
    }

    SECTION( "const overload returns a pointer to const" ) {
        IntLiteralExpr node;
        const IntOrFloat p{&node};

        STATIC_REQUIRE( std::is_same_v<
            decltype(p.as<IntLiteralExpr>()),
            const IntLiteralExpr *> );
        REQUIRE( p.as<IntLiteralExpr>() == &node );
        REQUIRE( p.as<FloatLiteralExpr>() == nullptr );
    }

    SECTION( "non-const overload returns a pointer to non-const" ) {
        IntLiteralExpr node;
        IntOrFloat p{&node};

        STATIC_REQUIRE( std::is_same_v<
            decltype(p.as<IntLiteralExpr>()),
            IntLiteralExpr *> );
    }

    SECTION( "types outside the allowed set cannot be queried" ) {
        STATIC_REQUIRE( CanCastTo<IntOrFloat, IntLiteralExpr> );
        STATIC_REQUIRE( CanCastTo<IntOrFloat, FloatLiteralExpr> );
        STATIC_REQUIRE_FALSE( CanCastTo<IntOrFloat, IntType> );
        STATIC_REQUIRE_FALSE( CanCastTo<IntOrFloat, Expr> );
        STATIC_REQUIRE_FALSE( CanCastTo<IntOrFloat, ASTNode> );
        STATIC_REQUIRE_FALSE( CanCastTo<const IntOrFloat, IntType> );
    }

    SECTION( "is exact -- a node held through a base pointer is not its base" ) {
        // Documents current behavior: `as` compares the real (childmost)
        // type tag, same as `astfri::as`.
        BinOpExpr node;
        Expr *expr_ptr = &node;
        SumPtr<Expr> p{expr_ptr};

        REQUIRE( p.as<Expr>() == nullptr );
        REQUIRE_FALSE( p.is<Expr>() );
    }
}


TEST_CASE( "`SumPtr::is`", "[sum-ptr]" ) {

    SECTION( "true for the held type, false for the others" ) {
        IntLiteralExpr node;
        IntOrFloat p{&node};

        REQUIRE( p.is<IntLiteralExpr>() );
        REQUIRE_FALSE( p.is<FloatLiteralExpr>() );
    }

    SECTION( "works for every position in the type list" ) {
        ClassDefStmt node;
        Mixed p{&node};

        REQUIRE_FALSE( p.is<IntLiteralExpr>() );
        REQUIRE( p.is<ClassDefStmt>() );
        REQUIRE_FALSE( p.is<IntType>() );
    }

    SECTION( "is consistent with `as`" ) {
        IntType node;
        Mixed p{&node};

        REQUIRE( p.is<IntLiteralExpr>() == (p.as<IntLiteralExpr>() != nullptr) );
        REQUIRE( p.is<ClassDefStmt>() == (p.as<ClassDefStmt>() != nullptr) );
        REQUIRE( p.is<IntType>() == (p.as<IntType>() != nullptr) );
    }

    SECTION( "types outside the allowed set cannot be queried" ) {
        STATIC_REQUIRE( CanCheck<IntOrFloat, IntLiteralExpr> );
        STATIC_REQUIRE_FALSE( CanCheck<IntOrFloat, IntType> );
        STATIC_REQUIRE_FALSE( CanCheck<IntOrFloat, Expr> );
    }
}


TEST_CASE( "`SumPtr` assignment from a pointer", "[sum-ptr]" ) {

    SECTION( "replaces the held node with one of the same type" ) {
        IntLiteralExpr first;
        IntLiteralExpr second;
        IntOrFloat p{&first};

        p = &second;

        REQUIRE( p.as<IntLiteralExpr>() == &second );
        REQUIRE( p.as<IntLiteralExpr>() != &first );
    }

    SECTION( "can switch to a different alternative" ) {
        IntLiteralExpr int_node;
        FloatLiteralExpr float_node;
        IntOrFloat p{&int_node};

        p = &float_node;

        REQUIRE( p.is<FloatLiteralExpr>() );
        REQUIRE_FALSE( p.is<IntLiteralExpr>() );
        REQUIRE( p.as<FloatLiteralExpr>() == &float_node );
        REQUIRE( p.as<IntLiteralExpr>() == nullptr );
    }

    SECTION( "initializes a default constructed pointer" ) {
        IntLiteralExpr node;
        IntOrFloat p;

        p = &node;

        REQUIRE( p.is<IntLiteralExpr>() );
        REQUIRE( p.as<IntLiteralExpr>() == &node );
    }

    SECTION( "returns reference to itself" ) {
        IntLiteralExpr node;
        IntOrFloat p;

        IntOrFloat &result = (p = &node);

        REQUIRE( &result == &p );
    }

    SECTION( "a null pointer throws and leaves the old value untouched" ) {
        IntLiteralExpr node;
        IntLiteralExpr *null_ptr = nullptr;
        IntOrFloat p{&node};

        REQUIRE_THROWS_AS( p = null_ptr, UninitializedException );

        REQUIRE( p.as<IntLiteralExpr>() == &node );
    }

    SECTION( "a null pointer throws for an uninitialized target as well" ) {
        FloatLiteralExpr *null_ptr = nullptr;
        IntOrFloat p;

        REQUIRE_THROWS_AS( p = null_ptr, UninitializedException );
        REQUIRE_THROWS_AS( p.is<FloatLiteralExpr>(), UninitializedException );
    }

    SECTION( "pointers of types outside the allowed set are rejected" ) {
        STATIC_REQUIRE( CanAssignPtr<IntOrFloat, IntLiteralExpr> );
        STATIC_REQUIRE( CanAssignPtr<IntOrFloat, FloatLiteralExpr> );
        STATIC_REQUIRE_FALSE( CanAssignPtr<IntOrFloat, IntType> );
        STATIC_REQUIRE_FALSE( CanAssignPtr<IntOrFloat, ASTNode> );
        STATIC_REQUIRE_FALSE( std::is_assignable_v<IntOrFloat &, std::nullptr_t> );
    }
}


TEST_CASE( "`SumPtr` copy and move", "[sum-ptr]" ) {

    SECTION( "copy constructor holds the same node" ) {
        IntLiteralExpr node;
        IntOrFloat original{&node};

        IntOrFloat copy{original};

        REQUIRE( copy.as<IntLiteralExpr>() == &node );
        REQUIRE( original.as<IntLiteralExpr>() == &node );
        REQUIRE( copy == original );
    }

    SECTION( "copy assignment holds the same node" ) {
        IntLiteralExpr int_node;
        FloatLiteralExpr float_node;
        IntOrFloat original{&float_node};
        IntOrFloat target{&int_node};

        target = original;

        REQUIRE( target.is<FloatLiteralExpr>() );
        REQUIRE( target.as<FloatLiteralExpr>() == &float_node );
        REQUIRE( original.as<FloatLiteralExpr>() == &float_node );
        REQUIRE( target == original );
    }

    SECTION( "move constructor copies, source stays valid" ) {
        IntLiteralExpr node;
        IntOrFloat source{&node};

        IntOrFloat moved{std::move(source)};

        REQUIRE( moved.as<IntLiteralExpr>() == &node );
        REQUIRE( source.as<IntLiteralExpr>() == &node );
    }

    SECTION( "move assignment copies, source stays valid" ) {
        IntLiteralExpr int_node;
        FloatLiteralExpr float_node;
        IntOrFloat source{&float_node};
        IntOrFloat target{&int_node};

        target = std::move(source);

        REQUIRE( target.as<FloatLiteralExpr>() == &float_node );
        REQUIRE( source.as<FloatLiteralExpr>() == &float_node );
    }

    SECTION( "copying an uninitialized pointer gives an uninitialized pointer" ) {
        IntOrFloat empty;

        IntOrFloat copy{empty};

        REQUIRE_THROWS_AS( copy.is<IntLiteralExpr>(), UninitializedException );
        REQUIRE( copy == empty );
    }

    SECTION( "assigning an uninitialized pointer uninitializes the target" ) {
        IntLiteralExpr node;
        IntOrFloat empty;
        IntOrFloat target{&node};

        target = empty;

        REQUIRE_THROWS_AS( target.as<IntLiteralExpr>(), UninitializedException );
    }

    SECTION( "self assignment keeps the value" ) {
        IntLiteralExpr node;
        IntOrFloat p{&node};
        IntOrFloat &alias = p;

        p = alias;

        REQUIRE( p.as<IntLiteralExpr>() == &node );
    }

    SECTION( "type traits" ) {
        STATIC_REQUIRE( std::is_trivially_copyable_v<IntOrFloat> );
        STATIC_REQUIRE( std::is_nothrow_copy_constructible_v<IntOrFloat> );
        STATIC_REQUIRE( std::is_nothrow_move_constructible_v<IntOrFloat> );
        STATIC_REQUIRE( std::is_nothrow_copy_assignable_v<IntOrFloat> );
        STATIC_REQUIRE( std::is_nothrow_move_assignable_v<IntOrFloat> );
    }
}


TEST_CASE( "`SumPtr` comparison", "[sum-ptr]" ) {

    SECTION( "pointers to the same node are equal" ) {
        IntLiteralExpr node;
        IntOrFloat a{&node};
        IntOrFloat b{&node};

        REQUIRE( a == b );
        REQUIRE_FALSE( a != b );
    }

    SECTION( "pointers to different nodes of the same type are not equal" ) {
        IntLiteralExpr first;
        IntLiteralExpr second;
        IntOrFloat a{&first};
        IntOrFloat b{&second};

        REQUIRE( a != b );
        REQUIRE_FALSE( a == b );
    }

    SECTION( "pointers to nodes of different alternatives are not equal" ) {
        IntLiteralExpr int_node;
        FloatLiteralExpr float_node;
        IntOrFloat a{&int_node};
        IntOrFloat b{&float_node};

        REQUIRE( a != b );
        REQUIRE_FALSE( a == b );
    }

    SECTION( "uninitialized pointers are equal to each other" ) {
        IntOrFloat a;
        IntOrFloat b;

        REQUIRE( a == b );
        REQUIRE_FALSE( a != b );
    }

    SECTION( "uninitialized pointer differs from an initialized one" ) {
        IntLiteralExpr node;
        IntOrFloat empty;
        IntOrFloat full{&node};

        REQUIRE( empty != full );
        REQUIRE( full != empty );
        REQUIRE_FALSE( empty == full );
    }

    SECTION( "equality is reflexive and symmetric" ) {
        IntLiteralExpr node;
        IntOrFloat a{&node};
        IntOrFloat b{&node};

        REQUIRE( a == a );
        REQUIRE( (a == b) == (b == a) );
    }

    SECTION( "pointer updated by assignment compares equal to the new target" ) {
        IntLiteralExpr first;
        IntLiteralExpr second;
        IntOrFloat a{&first};
        IntOrFloat b{&second};

        REQUIRE( a != b );
        a = &second;
        REQUIRE( a == b );
    }
}


TEST_CASE( "`SumPtr` is usable in constant expressions", "[sum-ptr]" ) {

    SECTION( "default construction" ) {
        STATIC_REQUIRE( g_const_empty == g_const_empty_2 );
        STATIC_REQUIRE( g_const_empty == IntOrFloat{} );
    }

    SECTION( "construction from a pointer to an object with static storage" ) {
        STATIC_REQUIRE( g_const_int == g_const_int_2 );
        STATIC_REQUIRE( g_const_int == IntOrFloat{&g_int_node} );
    }

    SECTION( "comparison" ) {
        STATIC_REQUIRE( g_const_int != g_const_float );
        STATIC_REQUIRE( g_const_int != g_const_empty );
        STATIC_REQUIRE_FALSE( g_const_int == g_const_float );
        STATIC_REQUIRE_FALSE( g_const_empty != g_const_empty_2 );
    }

    SECTION( "constexpr objects work at runtime too" ) {
        REQUIRE( g_const_int.as<IntLiteralExpr>() == &g_int_node );
        REQUIRE( g_const_int.is<IntLiteralExpr>() );
        REQUIRE_FALSE( g_const_int.is<FloatLiteralExpr>() );
        REQUIRE( g_const_float.as<FloatLiteralExpr>() == &g_float_node );
        REQUIRE_THROWS_AS( g_const_empty.is<IntLiteralExpr>(), UninitializedException );
    }
}


TEST_CASE( "`SumPtr` as a node member", "[sum-ptr]" ) {

    struct ClassLike {
        IfaceOrClass base;
    };

    // Dispatch in the same way as the intended usage.
    auto classify = [](const ClassLike &cl) {
        if (auto b = cl.base.as<ClassType>()) {
            return 1;
        } else if (auto b = cl.base.as<InterfaceType>()) {
            return 2;
        }
        return 0;
    };

    SECTION( "dispatches on the held type" ) {
        ClassType class_type;
        InterfaceType iface_type;

        ClassLike with_class{&class_type};
        ClassLike with_iface{&iface_type};

        REQUIRE( classify(with_class) == 1 );
        REQUIRE( classify(with_iface) == 2 );
    }

    SECTION( "a member can be reassigned" ) {
        ClassType class_type;
        InterfaceType iface_type;
        ClassLike cl{&class_type};

        REQUIRE( classify(cl) == 1 );
        cl.base = &iface_type;
        REQUIRE( classify(cl) == 2 );
    }

    SECTION( "the held node is reachable through the typed pointer" ) {
        ClassType class_type;
        ClassLike cl{&class_type};

        const ClassType *p = cl.base.as<ClassType>();

        REQUIRE( p == &class_type );
    }

    SECTION( "an uninitialized member throws on dispatch" ) {
        ClassLike cl;

        REQUIRE_THROWS_AS( classify(cl), UninitializedException );
    }
}


TEMPLATE_LIST_TEST_CASE(
    "`SumPtr` holds and recovers a single node type",
    "[sum-ptr]",
    SampleNodes
) {
    TestType node;
    SumPtr<TestType> p{&node};

    REQUIRE( p.template is<TestType>() );
    REQUIRE( p.template as<TestType>() == &node );

    const SumPtr<TestType> &cp = p;
    REQUIRE( cp.template is<TestType>() );
    REQUIRE( cp.template as<TestType>() == &node );
}


TEMPLATE_LIST_TEST_CASE(
    "`SumPtr` throws on null for every node type",
    "[sum-ptr]",
    SampleNodes
) {
    TestType *null_ptr = nullptr;

    REQUIRE_THROWS_AS( SumPtr<TestType>{null_ptr}, UninitializedException );
}


TEMPLATE_TEST_CASE(
    "`SumPtr` distinguishes the alternatives of a pair",
    "[sum-ptr]",
    (std::tuple<IntLiteralExpr, FloatLiteralExpr>),
    (std::tuple<IfExpr, IfStmt>),
    (std::tuple<ClassType, InterfaceType>),
    (std::tuple<ClassType, ClassDefStmt>),
    (std::tuple<InterfaceType, InterfaceDefStmt>),
    (std::tuple<BinOpExpr, IntType>),
    (std::tuple<LocalVarDefStmt, MemberVarDefStmt>)
) {
    using A = std::tuple_element_t<0, TestType>;
    using B = std::tuple_element_t<1, TestType>;

    A a;
    B b;
    SumPtr<A, B> p{&a};

    CHECK( p.template is<A>() );
    CHECK_FALSE( p.template is<B>() );
    CHECK( p.template as<A>() == &a );
    CHECK( p.template as<B>() == nullptr );

    p = &b;

    CHECK( p.template is<B>() );
    CHECK_FALSE( p.template is<A>() );
    CHECK( p.template as<B>() == &b );
    CHECK( p.template as<A>() == nullptr );
}
