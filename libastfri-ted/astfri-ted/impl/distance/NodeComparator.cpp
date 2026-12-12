#include <astfri-ted/impl/distance/NodeComparator.hpp>
#include <astfri/impl/ASTNodeType.hpp>
#include <astfri/impl/ExprDef.hpp>
#include <astfri/impl/StmtDef.hpp>
#include <astfri/impl/TypeDef.hpp>

#include <stdexcept>

namespace astfri::ted {

NodeComparator::NodeComparator(const AttributeConfig& config) : m_config(config) {}

template<typename T>
std::string NodeComparator::name_of(const T* node) {
    return node == nullptr ? "" : node->name;
}

template<typename T>
bool NodeComparator::attr_equal(bool enabled, const T& a, const T& b) {
    return enabled ? a == b : true;
}

template<typename T> 
bool NodeComparator::equal_as(const astfri::ASTNode* a, const astfri::ASTNode* b) const {
    // both are of type T now as checked previously in: equal()
    return this->equal_attributes(*static_cast<const T*>(a), *static_cast<const T*>(b));
}



bool NodeComparator::equal(const astfri::ASTNode* a, const astfri::ASTNode* b) const {
    if (a == nullptr || b == nullptr)
        throw std::logic_error("NodeComparator::equal: a or b are nullptr");

    if (a == b) return true;

    // after this we know they are same type, so equal_as can do static_cast
    if (a->type() != b->type()) return false;

    switch (a->type()) {
        // expr
        case ASTNodeType::IntLiteralExpr:           return this->equal_as<IntLiteralExpr>(a, b);
        case ASTNodeType::FloatLiteralExpr:         return this->equal_as<FloatLiteralExpr>(a, b);
        case ASTNodeType::CharLiteralExpr:          return this->equal_as<CharLiteralExpr>(a, b);
        case ASTNodeType::StringLiteralExpr:        return this->equal_as<StringLiteralExpr>(a, b);
        case ASTNodeType::BoolLiteralExpr:          return this->equal_as<BoolLiteralExpr>(a, b);
        case ASTNodeType::BinOpExpr:                return this->equal_as<BinOpExpr>(a, b);
        case ASTNodeType::UnaryOpExpr:              return this->equal_as<UnaryOpExpr>(a, b);
        case ASTNodeType::ParamVarRefExpr:          return this->equal_as<ParamVarRefExpr>(a, b);
        case ASTNodeType::LocalVarRefExpr:          return this->equal_as<LocalVarRefExpr>(a, b);
        case ASTNodeType::MemberVarRefExpr:         return this->equal_as<MemberVarRefExpr>(a, b);
        case ASTNodeType::GlobalVarRefExpr:         return this->equal_as<GlobalVarRefExpr>(a, b);
        case ASTNodeType::ClassRefExpr:             return this->equal_as<ClassRefExpr>(a, b);
        case ASTNodeType::FunctionCallExpr:         return this->equal_as<FunctionCallExpr>(a, b);
        case ASTNodeType::MethodCallExpr:           return this->equal_as<MethodCallExpr>(a, b);
        case ASTNodeType::NamedParamExpr:           return this->equal_as<NamedParamExpr>(a, b);

        // stmt
        case ASTNodeType::LocalVarDefStmt:          return this->equal_as<LocalVarDefStmt>(a, b);
        case ASTNodeType::ParamVarDefStmt:          return this->equal_as<ParamVarDefStmt>(a, b);
        case ASTNodeType::MemberVarDefStmt:         return this->equal_as<MemberVarDefStmt>(a, b);
        case ASTNodeType::GlobalVarDefStmt:         return this->equal_as<GlobalVarDefStmt>(a, b);
        case ASTNodeType::FunctionDefStmt:          return this->equal_as<FunctionDefStmt>(a, b);
        case ASTNodeType::MethodDefStmt:            return this->equal_as<MethodDefStmt>(a, b);
        case ASTNodeType::ConstructorDefStmt:       return this->equal_as<ConstructorDefStmt>(a, b);
        case ASTNodeType::GenericParam:             return this->equal_as<GenericParam>(a, b);
        case ASTNodeType::ClassDefStmt:             return this->equal_as<ClassDefStmt>(a, b);
        case ASTNodeType::InterfaceDefStmt:         return this->equal_as<InterfaceDefStmt>(a, b);
        case ASTNodeType::BaseInitializerStmt:      return this->equal_as<BaseInitializerStmt>(a, b);
        case ASTNodeType::MemberInitializerStmt:    return this->equal_as<MemberInitializerStmt>(a, b);
        case ASTNodeType::GotoLabelStmt:            return this->equal_as<GotoLabelStmt>(a, b);

        // type
        case ASTNodeType::ClassType:                return this->equal_as<ClassType>(a, b);
        case ASTNodeType::InterfaceType:            return this->equal_as<InterfaceType>(a, b);
        case ASTNodeType::LambdaType:               return this->equal_as<LambdaType>(a, b);
        case ASTNodeType::IncompleteType:           return this->equal_as<IncompleteType>(a, b);

        // node has no value as of itself and only has node children, which will be compared later in postorder
        case ASTNodeType::IfExpr:
        case ASTNodeType::ConstructorCallExpr:
        case ASTNodeType::NewExpr:
        case ASTNodeType::DeleteExpr:
        case ASTNodeType::BracketExpr:
        case ASTNodeType::MultiVarDefStmt:
        case ASTNodeType::SelfInitializerStmt:
        case ASTNodeType::CompoundStmt:
        case ASTNodeType::ReturnStmt:
        case ASTNodeType::ExprStmt:
        case ASTNodeType::IfStmt:
        case ASTNodeType::CaseStmt:
        case ASTNodeType::SwitchStmt:
        case ASTNodeType::WhileStmt:
        case ASTNodeType::DoWhileStmt:
        case ASTNodeType::ForStmt:
        case ASTNodeType::ForEachStmt:
        case ASTNodeType::ThrowStmt:
        case ASTNodeType::CatchStmt:
        case ASTNodeType::TryStmt:
        case ASTNodeType::TranslationUnit:
        case ASTNodeType::IndirectionType:
        case ASTNodeType::DeducedType:
        case ASTNodeType::DestructorDefStmt:

        case ASTNodeType::LambdaCallExpr:   // lambda not visited as part of a bug in core
        case ASTNodeType::LambdaExpr:       // type -> LambdaType::def points back to lambda
            return true;

        // has no values
        case ASTNodeType::NullLiteralExpr:
        case ASTNodeType::ThisExpr:
        case ASTNodeType::BaseExpr:
        case ASTNodeType::UnknownExpr:
        case ASTNodeType::DefaultCaseStmt:
        case ASTNodeType::GotoStmt:         // label je odkaz na GotoLabelStmt
        case ASTNodeType::ContinueStmt:
        case ASTNodeType::BreakStmt:
        case ASTNodeType::UnknownStmt:
        case ASTNodeType::DynamicType:
        case ASTNodeType::IntType:
        case ASTNodeType::FloatType:
        case ASTNodeType::CharType:
        case ASTNodeType::BoolType:
        case ASTNodeType::VoidType:
        case ASTNodeType::UnknownType:
            return true;

        // never actually used in real ast
        case ASTNodeType::UNINITIALIZED:
        case ASTNodeType::ASTNode:
        case ASTNodeType::Expr:
        case ASTNodeType::LiteralExpr:
        case ASTNodeType::Stmt:
        case ASTNodeType::VarDefStmt:
        case ASTNodeType::UserTypeDefStmt:
        case ASTNodeType::LabelStmt:
        case ASTNodeType::Type:
        case ASTNodeType::ScopedType:
        case ASTNodeType::NO_TYPE:
        case ASTNodeType::COUNT:
            break;
    }

    throw std::logic_error("NodeComparator::equal: invalid ASTNodeType");
}



// Expr

bool NodeComparator::equal_attributes(const IntLiteralExpr& a, const IntLiteralExpr& b) const {
    return attr_equal(this->m_config.intLiteralVal, a.val, b.val);
}

bool NodeComparator::equal_attributes(const FloatLiteralExpr& a, const FloatLiteralExpr& b) const {
    return attr_equal(this->m_config.floatLiteralVal, a.val, b.val);
}

bool NodeComparator::equal_attributes(const CharLiteralExpr& a, const CharLiteralExpr& b) const {
    return attr_equal(this->m_config.charLiteralVal, a.val, b.val);
}

bool NodeComparator::equal_attributes(const StringLiteralExpr& a, const StringLiteralExpr& b) const {
    return attr_equal(this->m_config.stringLiteralVal, a.val, b.val);
}

bool NodeComparator::equal_attributes(const BoolLiteralExpr& a, const BoolLiteralExpr& b) const {
    return attr_equal(this->m_config.boolLiteralVal, a.val, b.val);
}

bool NodeComparator::equal_attributes(const BinOpExpr& a, const BinOpExpr& b) const {
    return attr_equal(this->m_config.binOpOperator, a.op, b.op);
}

bool NodeComparator::equal_attributes(const UnaryOpExpr& a, const UnaryOpExpr& b) const {
    return attr_equal(this->m_config.unaryOpOperator, a.op, b.op);
}

bool NodeComparator::equal_attributes(const ParamVarRefExpr& a, const ParamVarRefExpr& b) const {
    return attr_equal(this->m_config.paramVarRefName, a.param, b.param);
}

bool NodeComparator::equal_attributes(const LocalVarRefExpr& a, const LocalVarRefExpr& b) const {
    return attr_equal(this->m_config.localVarRefName, a.var, b.var);
}

bool NodeComparator::equal_attributes(const MemberVarRefExpr& a, const MemberVarRefExpr& b) const {
    return attr_equal(this->m_config.memberVarRefName, a.member, b.member);
}

bool NodeComparator::equal_attributes(const GlobalVarRefExpr& a, const GlobalVarRefExpr& b) const {
    return attr_equal(this->m_config.globalVarRefName, a.global, b.global);
}

bool NodeComparator::equal_attributes(const ClassRefExpr& a, const ClassRefExpr& b) const {
    return attr_equal(this->m_config.classRefName, a.name, b.name);
}

bool NodeComparator::equal_attributes(const FunctionCallExpr& a, const FunctionCallExpr& b) const {
    return attr_equal(this->m_config.functionCallName, a.name, b.name);
}

bool NodeComparator::equal_attributes(const MethodCallExpr& a, const MethodCallExpr& b) const {
    return attr_equal(this->m_config.methodCallName, a.name, b.name);
}

bool NodeComparator::equal_attributes(const NamedParamExpr& a, const NamedParamExpr& b) const {
    return attr_equal(this->m_config.namedParamName, a.name, b.name);
}

// Stmt

bool NodeComparator::equal_attributes(const LocalVarDefStmt& a, const LocalVarDefStmt& b) const {
    return attr_equal(this->m_config.localVarDefName, a.name, b.name);
}

bool NodeComparator::equal_attributes(const ParamVarDefStmt& a, const ParamVarDefStmt& b) const {
    return attr_equal(this->m_config.paramVarDefName, a.name, b.name);
}

bool NodeComparator::equal_attributes(const MemberVarDefStmt& a, const MemberVarDefStmt& b) const {
    return attr_equal(this->m_config.memberVarDefName, a.name, b.name)
        && attr_equal(this->m_config.memberVarDefAccess, a.access, b.access)
        && attr_equal(this->m_config.memberVarDefStaticity, a.staticity, b.staticity);
}

bool NodeComparator::equal_attributes(const GlobalVarDefStmt& a, const GlobalVarDefStmt& b) const {
    return attr_equal(this->m_config.globalVarDefName, a.name, b.name);
}

bool NodeComparator::equal_attributes(const FunctionDefStmt& a, const FunctionDefStmt& b) const {
    return attr_equal(this->m_config.functionDefName, a.name, b.name);
}

bool NodeComparator::equal_attributes(const MethodDefStmt& a, const MethodDefStmt& b) const {
    return attr_equal(this->m_config.methodDefAccess, a.access, b.access)
        && attr_equal(this->m_config.methodDefVirtuality, a.virtuality, b.virtuality)
        && attr_equal(this->m_config.methodDefStaticity, a.staticity, b.staticity);
}

bool NodeComparator::equal_attributes(const ConstructorDefStmt& a, const ConstructorDefStmt& b) const {
    return attr_equal(this->m_config.constructorDefAccess, a.access, b.access);
}

bool NodeComparator::equal_attributes(const GenericParam& a, const GenericParam& b) const {
    return attr_equal(this->m_config.genericParamName, a.name, b.name)
        && attr_equal(this->m_config.genericParamConstraint, a.constraint, b.constraint);
}

bool NodeComparator::equal_attributes(const ClassDefStmt& a, const ClassDefStmt& b) const {
    return attr_equal(this->m_config.classDefName, name_of(a.type), name_of(b.type));
}

bool NodeComparator::equal_attributes(const InterfaceDefStmt& a, const InterfaceDefStmt& b) const {
    return attr_equal(this->m_config.interfaceDefName, name_of(a.type), name_of(b.type));
}

bool NodeComparator::equal_attributes(const BaseInitializerStmt& a, const BaseInitializerStmt& b) const {
    // TODO ak bude type dietatom v strome, toto by meno pocitalo dvakrat
    return attr_equal(this->m_config.baseInitializerName, name_of(a.type), name_of(b.type));
}

bool NodeComparator::equal_attributes(const MemberInitializerStmt& a, const MemberInitializerStmt& b) const {
    return attr_equal(this->m_config.memberInitializerName, name_of(a.member), name_of(b.member));
}

bool NodeComparator::equal_attributes(const GotoLabelStmt& a, const GotoLabelStmt& b) const {
    return attr_equal(this->m_config.gotoLabelName, a.name, b.name);
}

// Type

bool NodeComparator::equal_attributes(const ClassType& a, const ClassType& b) const {
    return attr_equal(this->m_config.classTypeName, a.name, b.name)
        && attr_equal(this->m_config.classTypeScope, a.scope.names, b.scope.names);
}

bool NodeComparator::equal_attributes(const InterfaceType& a, const InterfaceType& b) const {
    return attr_equal(this->m_config.interfaceTypeName, a.name, b.name)
        && attr_equal(this->m_config.interfaceTypeScope, a.scope.names, b.scope.names);
}

bool NodeComparator::equal_attributes(const LambdaType& a, const LambdaType& b) const {
    return attr_equal(this->m_config.lambdaTypeName, a.name, b.name);
}

bool NodeComparator::equal_attributes(const IncompleteType& a, const IncompleteType& b) const {
    return attr_equal(this->m_config.incompleteTypeName, a.name, b.name);
}

} // namespace astfri::ted
