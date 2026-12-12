#ifndef ASTFRI_TED_IMPL_INDEX_POST_ORDER_VISITOR_ADAPTER_HPP
#define ASTFRI_TED_IMPL_INDEX_POST_ORDER_VISITOR_ADAPTER_HPP

#include <astfri/impl/Visitor.hpp>

namespace astfri::ted {

class PostOrderVisitorAdapter : public astfri::PostOrderVisitor {
protected:
    // Types
    void process(const DynamicType& /*node*/) override;
    void process(const IntType& /*node*/) override;
    void process(const FloatType& /*node*/) override;
    void process(const CharType& /*node*/) override;
    void process(const BoolType& /*node*/) override;
    void process(const VoidType& /*node*/) override;
    void process(const IndirectionType& /*node*/) override;
    void process(const ClassType& /*node*/) override;
    void process(const InterfaceType& /*node*/) override;
    void process(const LambdaType& /*node*/) override;
    void process(const IncompleteType& /*node*/) override;
    void process(const DeducedType& /*node*/) override;
    void process(const UnknownType& /*node*/) override;

    // Expressions
    void process(const IntLiteralExpr& /*node*/) override;
    void process(const FloatLiteralExpr& /*node*/) override;
    void process(const CharLiteralExpr& /*node*/) override;
    void process(const StringLiteralExpr& /*node*/) override;
    void process(const BoolLiteralExpr& /*node*/) override;
    void process(const NullLiteralExpr& /*node*/) override;
    void process(const IfExpr& /*node*/) override;
    void process(const BinOpExpr& /*node*/) override;
    void process(const UnaryOpExpr& /*node*/) override;
    void process(const ParamVarRefExpr& /*node*/) override;
    void process(const LocalVarRefExpr& /*node*/) override;
    void process(const MemberVarRefExpr& /*node*/) override;
    void process(const GlobalVarRefExpr& /*node*/) override;
    void process(const ClassRefExpr& /*node*/) override;
    void process(const FunctionCallExpr& /*node*/) override;
    void process(const MethodCallExpr& /*node*/) override;
    void process(const LambdaCallExpr& /*node*/) override;
    void process(const LambdaExpr& /*node*/) override;
    void process(const ThisExpr& /*node*/) override;
    void process(const BaseExpr& /*node*/) override;
    void process(const ConstructorCallExpr& /*node*/) override;
    void process(const NewExpr& /*node*/) override;
    void process(const DeleteExpr& /*node*/) override;
    void process(const BracketExpr& /*node*/) override;
    void process(const NamedParamExpr& /*node*/) override;
    void process(const UnknownExpr& /*node*/) override;

    // Statements
    void process(const TranslationUnit& /*node*/) override;
    void process(const CompoundStmt& /*node*/) override;
    void process(const ReturnStmt& /*node*/) override;
    void process(const ExprStmt& /*node*/) override;
    void process(const IfStmt& /*node*/) override;
    void process(const GotoLabelStmt& /*node*/) override;
    void process(const GotoStmt& /*node*/) override;
    void process(const CaseStmt& /*node*/) override;
    void process(const DefaultCaseStmt& /*node*/) override;
    void process(const SwitchStmt& /*node*/) override;
    void process(const WhileStmt& /*node*/) override;
    void process(const DoWhileStmt& /*node*/) override;
    void process(const ForStmt& /*node*/) override;
    void process(const ForEachStmt& /*node*/) override;
    void process(const ThrowStmt& /*node*/) override;
    void process(const CatchStmt& /*node*/) override;
    void process(const TryStmt& /*node*/) override;
    void process(const UnknownStmt& /*node*/) override;
    void process(const LocalVarDefStmt& /*node*/) override;
    void process(const ParamVarDefStmt& /*node*/) override;
    void process(const MemberVarDefStmt& /*node*/) override;
    void process(const GlobalVarDefStmt& /*node*/) override;
    void process(const FunctionDefStmt& /*node*/) override;
    void process(const MultiVarDefStmt& /*node*/) override;
    void process(const MethodDefStmt& /*node*/) override;
    void process(const BaseInitializerStmt& /*node*/) override;
    void process(const SelfInitializerStmt& /*node*/) override;
    void process(const MemberInitializerStmt& /*node*/) override;
    void process(const ConstructorDefStmt& /*node*/) override;
    void process(const DestructorDefStmt& /*node*/) override;
    void process(const GenericParam& /*node*/) override;
    void process(const InterfaceDefStmt& /*node*/) override;
    void process(const ClassDefStmt& /*node*/) override;
    void process(const ContinueStmt& /*node*/) override;
    void process(const BreakStmt& /*node*/) override;
};

} // namespace astfri::ted

#endif
