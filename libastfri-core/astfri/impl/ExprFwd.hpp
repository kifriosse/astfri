#ifndef ASTFRI_IMPL_EXPR_FWD_HPP
#define ASTFRI_IMPL_EXPR_FWD_HPP


namespace astfri {


struct Expr;
struct IntLiteralExpr;
struct FloatLiteralExpr;
struct CharLiteralExpr;
struct StringLiteralExpr;
struct BoolLiteralExpr;
struct NullLiteralExpr;
struct IfExpr;
struct BinOpExpr;
struct UnaryOpExpr;
struct ParamVarRefExpr;
struct LocalVarRefExpr;
struct MemberVarRefExpr;
struct GlobalVarRefExpr;
struct ClassRefExpr;
struct FunctionCallExpr;
struct MethodCallExpr;
struct LambdaCallExpr;
struct LambdaExpr;
struct ThisExpr;
struct BaseExpr;
struct ConstructorCallExpr;
struct NewExpr;
struct DeleteExpr;
struct BracketExpr;
struct NamedParamExpr;
struct UnknownExpr;

class ExprFactory;

enum class BinOpType;

enum class UnaryOpType;


} // namespace astfri

#endif
