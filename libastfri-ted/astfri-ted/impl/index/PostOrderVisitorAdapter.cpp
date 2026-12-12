#include <astfri-ted/impl/index/PostOrderVisitorAdapter.hpp>

namespace astfri::ted {

// Types
void PostOrderVisitorAdapter::process(const DynamicType& /*node*/) { }
void PostOrderVisitorAdapter::process(const IntType& /*node*/) { }
void PostOrderVisitorAdapter::process(const FloatType& /*node*/) { }
void PostOrderVisitorAdapter::process(const CharType& /*node*/) { }
void PostOrderVisitorAdapter::process(const BoolType& /*node*/) { }
void PostOrderVisitorAdapter::process(const VoidType& /*node*/) { }
void PostOrderVisitorAdapter::process(const IndirectionType& /*node*/) { }
void PostOrderVisitorAdapter::process(const ClassType& /*node*/) { }
void PostOrderVisitorAdapter::process(const InterfaceType& /*node*/) { }
void PostOrderVisitorAdapter::process(const LambdaType& /*node*/) { }
void PostOrderVisitorAdapter::process(const IncompleteType& /*node*/) { }
void PostOrderVisitorAdapter::process(const DeducedType& /*node*/) { }
void PostOrderVisitorAdapter::process(const UnknownType& /*node*/) { }

// Expressions
void PostOrderVisitorAdapter::process(const IntLiteralExpr& /*node*/) { }
void PostOrderVisitorAdapter::process(const FloatLiteralExpr& /*node*/) { }
void PostOrderVisitorAdapter::process(const CharLiteralExpr& /*node*/) { }
void PostOrderVisitorAdapter::process(const StringLiteralExpr& /*node*/) { }
void PostOrderVisitorAdapter::process(const BoolLiteralExpr& /*node*/) { }
void PostOrderVisitorAdapter::process(const NullLiteralExpr& /*node*/) { }
void PostOrderVisitorAdapter::process(const IfExpr& /*node*/) { }
void PostOrderVisitorAdapter::process(const BinOpExpr& /*node*/) { }
void PostOrderVisitorAdapter::process(const UnaryOpExpr& /*node*/) { }
void PostOrderVisitorAdapter::process(const ParamVarRefExpr& /*node*/) { }
void PostOrderVisitorAdapter::process(const LocalVarRefExpr& /*node*/) { }
void PostOrderVisitorAdapter::process(const MemberVarRefExpr& /*node*/) { }
void PostOrderVisitorAdapter::process(const GlobalVarRefExpr& /*node*/) { }
void PostOrderVisitorAdapter::process(const ClassRefExpr& /*node*/) { }
void PostOrderVisitorAdapter::process(const FunctionCallExpr& /*node*/) { }
void PostOrderVisitorAdapter::process(const MethodCallExpr& /*node*/) { }
void PostOrderVisitorAdapter::process(const LambdaCallExpr& /*node*/) { }
void PostOrderVisitorAdapter::process(const LambdaExpr& /*node*/) { }
void PostOrderVisitorAdapter::process(const ThisExpr& /*node*/) { }
void PostOrderVisitorAdapter::process(const BaseExpr& /*node*/) { }
void PostOrderVisitorAdapter::process(const ConstructorCallExpr& /*node*/) { }
void PostOrderVisitorAdapter::process(const NewExpr& /*node*/) { }
void PostOrderVisitorAdapter::process(const DeleteExpr& /*node*/) { }
void PostOrderVisitorAdapter::process(const BracketExpr& /*node*/) { }
void PostOrderVisitorAdapter::process(const NamedParamExpr& /*node*/) { }
void PostOrderVisitorAdapter::process(const UnknownExpr& /*node*/) { }

// Statements
void PostOrderVisitorAdapter::process(const TranslationUnit& /*node*/) { }
void PostOrderVisitorAdapter::process(const CompoundStmt& /*node*/) { }
void PostOrderVisitorAdapter::process(const ReturnStmt& /*node*/) { }
void PostOrderVisitorAdapter::process(const ExprStmt& /*node*/) { }
void PostOrderVisitorAdapter::process(const IfStmt& /*node*/) { }
void PostOrderVisitorAdapter::process(const GotoLabelStmt& /*node*/) { }
void PostOrderVisitorAdapter::process(const GotoStmt& /*node*/) { }
void PostOrderVisitorAdapter::process(const CaseStmt& /*node*/) { }
void PostOrderVisitorAdapter::process(const DefaultCaseStmt& /*node*/) { }
void PostOrderVisitorAdapter::process(const SwitchStmt& /*node*/) { }
void PostOrderVisitorAdapter::process(const WhileStmt& /*node*/) { }
void PostOrderVisitorAdapter::process(const DoWhileStmt& /*node*/) { }
void PostOrderVisitorAdapter::process(const ForStmt& /*node*/) { }
void PostOrderVisitorAdapter::process(const ForEachStmt& /*node*/) { }
void PostOrderVisitorAdapter::process(const ThrowStmt& /*node*/) { }
void PostOrderVisitorAdapter::process(const CatchStmt& /*node*/) { }
void PostOrderVisitorAdapter::process(const TryStmt& /*node*/) { }
void PostOrderVisitorAdapter::process(const UnknownStmt& /*node*/) { }
void PostOrderVisitorAdapter::process(const LocalVarDefStmt& /*node*/) { }
void PostOrderVisitorAdapter::process(const ParamVarDefStmt& /*node*/) { }
void PostOrderVisitorAdapter::process(const MemberVarDefStmt& /*node*/) { }
void PostOrderVisitorAdapter::process(const GlobalVarDefStmt& /*node*/) { }
void PostOrderVisitorAdapter::process(const FunctionDefStmt& /*node*/) { }
void PostOrderVisitorAdapter::process(const MultiVarDefStmt& /*node*/) { }
void PostOrderVisitorAdapter::process(const MethodDefStmt& /*node*/) { }
void PostOrderVisitorAdapter::process(const BaseInitializerStmt& /*node*/) { }
void PostOrderVisitorAdapter::process(const SelfInitializerStmt& /*node*/) { }
void PostOrderVisitorAdapter::process(const MemberInitializerStmt& /*node*/) { }
void PostOrderVisitorAdapter::process(const ConstructorDefStmt& /*node*/) { }
void PostOrderVisitorAdapter::process(const DestructorDefStmt& /*node*/) { }
void PostOrderVisitorAdapter::process(const GenericParam& /*node*/) { }
void PostOrderVisitorAdapter::process(const InterfaceDefStmt& /*node*/) { }
void PostOrderVisitorAdapter::process(const ClassDefStmt& /*node*/) { }
void PostOrderVisitorAdapter::process(const ContinueStmt& /*node*/) { }
void PostOrderVisitorAdapter::process(const BreakStmt& /*node*/) { }

} // namespace astfri::ted
