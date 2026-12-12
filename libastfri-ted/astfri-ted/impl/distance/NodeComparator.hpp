#ifndef ASTFRI_TED_IMPL_DISTANCE_NODE_COMPARATOR_HPP
#define ASTFRI_TED_IMPL_DISTANCE_NODE_COMPARATOR_HPP

#include <astfri-ted/impl/AttributeConfig.hpp>
#include <astfri/impl/ASTNode.hpp>
#include <astfri/impl/ExprFwd.hpp>
#include <astfri/impl/StmtFwd.hpp>
#include <astfri/impl/TypeFwd.hpp>

#include <string>

namespace astfri::ted {

class NodeComparator {
public:
    explicit NodeComparator(const AttributeConfig& config);
    bool equal(const astfri::ASTNode* a, const astfri::ASTNode* b) const;

    
private:
    template<typename T>
    static std::string name_of(const T* node);

    // compares attributes if they are enabled in config with enabled flag
    template<typename T>
    static bool attr_equal(bool enabled, const T& a, const T& b);


    // compares 2 nodes using attr_equal after casting to T
    template<typename T> 
    bool equal_as(const astfri::ASTNode* a, const astfri::ASTNode* b) const;


    // Expr
    bool equal_attributes(const IntLiteralExpr& a, const IntLiteralExpr& b) const;
    bool equal_attributes(const FloatLiteralExpr& a, const FloatLiteralExpr& b) const;
    bool equal_attributes(const CharLiteralExpr& a, const CharLiteralExpr& b) const;
    bool equal_attributes(const StringLiteralExpr& a, const StringLiteralExpr& b) const;
    bool equal_attributes(const BoolLiteralExpr& a, const BoolLiteralExpr& b) const;
    bool equal_attributes(const BinOpExpr& a, const BinOpExpr& b) const;
    bool equal_attributes(const UnaryOpExpr& a, const UnaryOpExpr& b) const;
    bool equal_attributes(const ParamVarRefExpr& a, const ParamVarRefExpr& b) const;
    bool equal_attributes(const LocalVarRefExpr& a, const LocalVarRefExpr& b) const;
    bool equal_attributes(const MemberVarRefExpr& a, const MemberVarRefExpr& b) const;
    bool equal_attributes(const GlobalVarRefExpr& a, const GlobalVarRefExpr& b) const;
    bool equal_attributes(const ClassRefExpr& a, const ClassRefExpr& b) const;
    bool equal_attributes(const FunctionCallExpr& a, const FunctionCallExpr& b) const;
    bool equal_attributes(const MethodCallExpr& a, const MethodCallExpr& b) const;
    bool equal_attributes(const NamedParamExpr& a, const NamedParamExpr& b) const;

    // Stmt
    bool equal_attributes(const LocalVarDefStmt& a, const LocalVarDefStmt& b) const;
    bool equal_attributes(const ParamVarDefStmt& a, const ParamVarDefStmt& b) const;
    bool equal_attributes(const MemberVarDefStmt& a, const MemberVarDefStmt& b) const;
    bool equal_attributes(const GlobalVarDefStmt& a, const GlobalVarDefStmt& b) const;
    bool equal_attributes(const FunctionDefStmt& a, const FunctionDefStmt& b) const;
    bool equal_attributes(const MethodDefStmt& a, const MethodDefStmt& b) const;
    bool equal_attributes(const ConstructorDefStmt& a, const ConstructorDefStmt& b) const;
    bool equal_attributes(const GenericParam& a, const GenericParam& b) const;
    bool equal_attributes(const ClassDefStmt& a, const ClassDefStmt& b) const;
    bool equal_attributes(const InterfaceDefStmt& a, const InterfaceDefStmt& b) const;
    bool equal_attributes(const BaseInitializerStmt& a, const BaseInitializerStmt& b) const;
    bool equal_attributes(const MemberInitializerStmt& a, const MemberInitializerStmt& b) const;
    bool equal_attributes(const GotoLabelStmt& a, const GotoLabelStmt& b) const;

    // Type
    bool equal_attributes(const ClassType& a, const ClassType& b) const;
    bool equal_attributes(const InterfaceType& a, const InterfaceType& b) const;
    bool equal_attributes(const LambdaType& a, const LambdaType& b) const;
    bool equal_attributes(const IncompleteType& a, const IncompleteType& b) const;

private:
    const AttributeConfig m_config;
};

} // namespace astfri::ted

#endif