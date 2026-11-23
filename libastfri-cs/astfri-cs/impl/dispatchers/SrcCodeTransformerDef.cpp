#include <astfri/Astfri.hpp>

#include <astfri-cs/impl/CSFwd.hpp>
#include <astfri-cs/impl/data/CSModifiers.hpp>
#include <astfri-cs/impl/dispatchers/SrcCodeTransformer.hpp>
#include <astfri-cs/impl/registries/Maps.hpp>
#include <astfri-cs/impl/util/AstfriUtil.hpp>
#include <astfri-cs/impl/util/TSUtil.hpp>

#include <tree_sitter/api.h>

#include <algorithm>
#include <string>
#include <string_view>
#include <vector>

namespace astfri::csharp {

Stmt* SrcCodeTransformer::visit_class_def(SrcCodeTransformer* self, const TSNode& node) {
    const std::string_view src       = self->src_str();
    const TSNode nClassName          = util::child_by_field_name(node, "name");
    const std::string_view className = util::extract_text(nClassName, src);
    const Scope scope                = util::mk_scope(node, *self->src());
    TypeBinding* tb                  = self->m_typeTrs.get_type(className, scope);
    ClassDefStmt* classDef           = as<ClassType>(tb->m_type)->def;

    self->m_semContext.enter_type(*tb);

    const TSNode nClassBody = util::child_by_field_name(node, "body");

    // if its partial class and doesn't have a body
    if (ts_node_is_null(nClassBody))
        return classDef;

    auto processMembers = [classDef, self](const TSNode& nMember) -> void {
        if (util::is_type_decl(nMember))
            return;

        const StmtMapper mMemb = m_mapManager.get_stmt_mapper(nMember);
        Stmt* membStmt         = mMemb(self, nMember);

        switch (membStmt->type()) {
        case ASTNodeType::MemberVarDefStmt:
            classDef->vars.push_back(as<MemberVarDefStmt>(membStmt));
            break;
        case ASTNodeType::ConstructorDefStmt:
            classDef->constructors.push_back(as<ConstructorDefStmt>(membStmt));
            break;
        case ASTNodeType::DestructorDefStmt:
            classDef->destructors.push_back(as<DestructorDefStmt>(membStmt));
            break;
        case ASTNodeType::MethodDefStmt:
            classDef->methods.push_back(as<MethodDefStmt>(membStmt));
            break;
        default:
            break;
        }
    };
    util::for_each_child_node(nClassBody, processMembers);

    self->m_semContext.leave_type();
    return classDef;
}

Stmt* SrcCodeTransformer::visit_interface_def(SrcCodeTransformer* self, const TSNode& node) {
    const std::string_view src      = self->src_str();
    const TSNode nIntfName          = util::child_by_field_name(node, "name");
    const std::string_view intfName = util::extract_text(nIntfName, src);
    const Scope scope               = util::mk_scope(node, *self->src());
    TypeBinding* tb                 = self->m_typeTrs.get_type(intfName, scope);
    auto* intfDef                   = as<InterfaceType>(tb->m_type)->def;

    self->m_semContext.enter_type(*tb);

    const TSNode nIntfBody      = util::child_by_field_name(node, "body");
    auto processInterfaceHeader = [&](const TSNode& current) -> bool {
        if (ts_node_eq(current, nIntfBody))
            return false;

        switch (m_mapManager.get_node_type(current)) {
        case NodeType::TypeParamList:
            intfDef->tparams = util::mk_generic_params(current, src);
            break;
        case NodeType::TypeParamConstrClause:
            // util::for_each_child_node(current, processGenericConstraints);
            break;
        default:
            break;
        }
        return true;
    };
    util::for_each_child_node(node, processInterfaceHeader);

    // if its partial interface and doesn't have a body
    if (ts_node_is_null(nIntfBody))
        return intfDef;

    auto processMembs = [intfDef, self](const TSNode& nMember) -> void {
        const StmtMapper mMemb = m_mapManager.get_stmt_mapper(nMember);
        Stmt* membStmt         = mMemb(self, nMember);

        if ([[maybe_unused]] const auto varDef = as<MemberVarDefStmt>(membStmt)) {
            // intfDef->vars_.push_back(varDef); // todo static variables
        }
        else if (const auto method = as<MethodDefStmt>(membStmt))
            intfDef->methods.push_back(method);
    };
    util::for_each_child_node(nIntfBody, processMembs);

    self->m_semContext.leave_type();
    return intfDef;
}

Stmt* SrcCodeTransformer::visit_memb_var_def(SrcCodeTransformer* self, const TSNode& node) {
    return self->visit_var_def_stmt(node, util::VarDefType::Member);
}

Stmt* SrcCodeTransformer::visit_local_var_def(SrcCodeTransformer* self, const TSNode& node) {
    return self->visit_var_def_stmt(node, util::VarDefType::Local);
}

Stmt* SrcCodeTransformer::visit_global_var_def_stmt(SrcCodeTransformer* self, const TSNode& node) {
    const TSNode nVarDef = ts_node_child(node, 0);
    return self->visit_var_def_stmt(nVarDef, util::VarDefType::Global);
}

Stmt* SrcCodeTransformer::visit_param_def(SrcCodeTransformer* self, const TSNode& node) {
    const TSNode nName     = util::child_by_field_name(node, "name");
    const TSNode nInit     = ts_node_next_named_sibling(nName);

    ParamVarDefStmt* param = util::mk_param_def(node, self->src_str(), self->m_typeTrs);
    if (! ts_node_is_null(nInit)) {
        const ExprMapper mInit = m_mapManager.get_expr_mapper(nInit);
        param->initializer     = mInit(self, nInit);
    }
    self->m_semContext.reg_param(param);
    return param;
}

Stmt* SrcCodeTransformer::visit_constr_def(SrcCodeTransformer* self, const TSNode& node) {
    const auto currentType = self->m_semContext.current_type();
    if (! currentType)
        return m_stmtFact.mk_unknown();
    // throw std::logic_error("Owner type not found");

    const auto currentClass = as<ClassType>(currentType->m_type);
    if (! currentClass)
        return m_stmtFact.mk_unknown();
    // throw std::logic_error(
    //     "Constructor can only be defined for class type"
    // );
    self->m_semContext.enter_scope();
    self->m_semContext.reg_return(m_typeFact.mk_void());
    ConstructorDefStmt* constrDef = m_stmtFact.mk_constructor_def();

    const TSNode nParamList       = util::child_by_field_name(node, "parameters");
    const TSNode nBody            = util::child_by_field_name(node, "body");
    const TSNode nInit            = ts_node_next_sibling(nParamList);

    constrDef->owner              = currentClass->def;
    constrDef->params             = self->make_param_list(nParamList, false);

    const CSModifiers modifs      = CSModifiers::parser_method_modifs(node, self->src_str());
    constrDef->access             = modifs.get_access_mod().value_or(AccessModifier::Private);

    const StmtMapper mBody        = m_mapManager.get_stmt_mapper(nBody);
    constrDef->body               = as<CompoundStmt>(mBody(self, nBody));

    if (! ts_node_is_null(nInit)) {
        const StmtMapper mBaseInit = m_mapManager.get_stmt_mapper(nInit);
        Stmt* initStmt             = mBaseInit(self, nInit);
        switch (initStmt->type()) {
        case ASTNodeType::BaseInitializerStmt:
            constrDef->baseInit.push_back(as<BaseInitializerStmt>(initStmt));
            break;
        case ASTNodeType::SelfInitializerStmt:
            constrDef->selfInitializers.push_back(as<SelfInitializerStmt>(initStmt));
            break;
        default:
            break;
        }
    }

    self->m_semContext.leave_scope();
    self->m_semContext.unregister_return_type();
    return constrDef;
}

Stmt* SrcCodeTransformer::visit_constr_init(SrcCodeTransformer* self, const TSNode& node) {
    constexpr std::string_view thisInitSw = "this";
    std::string_view src                  = util::extract_text(node, self->src_str());
    const auto bracketIt                  = std::ranges::find(src, '(');
    const auto thisIt = std::search(src.begin(), bracketIt, thisInitSw.begin(), thisInitSw.end());

    const TSNode nArgList   = ts_node_named_child(node, 0);
    std::vector<Expr*> args = self->visit_arg_list(nArgList);
    if (thisIt != bracketIt)
        return m_stmtFact.mk_self_initializer(std::move(args));

    const auto currentType = self->m_semContext.current_type();
    if (! currentType)
        return m_stmtFact.mk_unknown();
    // throw std::logic_error("Owner type not found");

    const auto* owner = as<ClassType>(currentType->m_type);
    // todo add records
    if (! owner)
        return m_stmtFact.mk_unknown();
    // throw std::logic_error(
    //     "Constructor can only be defined for class type"
    // );

    // todo fix this for Incomplete types
    const ClassDefStmt* ownerDef = owner->def;
    if (ownerDef->baseTypes.empty())
        return m_stmtFact.mk_unknown();
    ClassType* base = ownerDef->baseTypes.back();
    return m_stmtFact.mk_base_initializer(base, std::move(args));
}

Stmt* SrcCodeTransformer::visit_destr_def(SrcCodeTransformer* self, const TSNode& node) {
    self->m_semContext.reg_return(m_typeFact.mk_void());
    const TSNode nBody     = util::child_by_field_name(node, "body");
    const StmtMapper mBody = m_mapManager.get_stmt_mapper(nBody);
    Stmt* body             = mBody(self, nBody);
    const auto currentType = self->m_semContext.current_type();

    if (! currentType)
        // throw std::logic_error("Owner type not found");
        return m_stmtFact.mk_unknown();

    const auto* owner = as<ClassType>(currentType->m_type);
    if (! owner)
        // throw std::logic_error("Destructor can only be defined for class
        // type");
        return m_stmtFact.mk_unknown();

    self->m_semContext.unregister_return_type();
    return m_stmtFact.mk_destructor_def(owner->def, as<CompoundStmt>(body));
}

Stmt* SrcCodeTransformer::visit_method_def(SrcCodeTransformer* self, const TSNode& node) {
    const auto currentType = self->m_semContext.current_type();
    if (! currentType)
        return m_stmtFact.mk_unknown();
    // throw std::logic_error("Owner type not found");

    const TSNode nParams        = util::child_by_field_name(node, "parameters");
    const CSModifiers modifs    = CSModifiers::parser_method_modifs(node, self->src_str());
    const TSNode nName          = util::child_by_field_name(node, "name");
    const bool isVariadic       = util::has_variadic_param(nParams, nullptr);
    const size_t cNamedChildren = ts_node_named_child_count(nParams);
    const size_t cParam         = cNamedChildren - (isVariadic ? 1 : 0);

    const MethodId methodId{
        .m_name       = util::extract_text(nName, self->src_str()),
        .m_paramCount = cParam,
        .m_isStatic   = modifs.has(CSModifier::Static)
    };

    const MethodMetadata* methodMeta = self->m_semContext.find_method(methodId, currentType->m_type);

    // if method could be resolved
    if (methodMeta && methodMeta->m_methodDef) {
        auto& methodDef = methodMeta->m_methodDef;
        self->m_semContext.enter_scope();
        self->m_semContext.reg_return(methodDef->func->retType);

        for (auto& [paramDef, nParam, nInit] : methodMeta->m_params) {
            if (! ts_node_is_null(nInit)) {
                const ExprMapper mInit = m_mapManager.get_expr_mapper(nInit);
                paramDef->initializer  = mInit(self, nInit);
            }
            self->m_semContext.reg_param(paramDef);
            // util::print_child_nodes_types(param_node, self->get_src_code());
        }

        const TSNode nBody = util::child_by_field_name(methodMeta->m_nMethod, "body");
        if (! ts_node_is_null(nBody)) {
            const StmtMapper mBody = m_mapManager.get_stmt_mapper(nBody);
            methodDef->func->body  = as<CompoundStmt>(mBody(self, nBody));
        }

        self->m_semContext.leave_scope();

        return methodDef;
    }

    // if it wansn't able to resolve method
    MethodDefStmt* methodDef = m_stmtFact.mk_method_def();
    switch (currentType->m_type->type()) {
    case ASTNodeType::ClassType:
        methodDef->owner = as<ClassType>(currentType->m_type)->def;
        break;
    case ASTNodeType::InterfaceType:
        methodDef->owner = as<InterfaceType>(currentType->m_type)->def;
        break;
    default:
        return m_stmtFact.mk_unknown();
    }

    methodDef->func   = self->make_func_stmt(node, true);
    methodDef->access = modifs.get_access_mod().value_or(AccessModifier::Internal);
    return methodDef;
}

Stmt* SrcCodeTransformer::visit_func_stmt(SrcCodeTransformer* self, const TSNode& node) {
    const TSNode nName           = util::child_by_field_name(node, "name");
    const std::string_view name  = util::extract_text(nName, self->src_str());
    const FuncMetadata* funcMeta = self->m_semContext.find_func(name);
    if (! funcMeta)
        return m_stmtFact.mk_unknown();
    // throw std::logic_error("Local function \'" + name + "\' not found");

    if (! funcMeta->m_funcDef)
        return self->make_func_stmt(node, false);

    self->m_semContext.enter_scope();
    self->m_semContext.reg_return(funcMeta->m_funcDef->retType);
    for (const auto& paramMeta : funcMeta->m_params) {
        if (const TSNode nInit = paramMeta.m_nInit; ! ts_node_is_null(nInit)) {
            const ExprMapper mInit          = m_mapManager.get_expr_mapper(nInit);
            paramMeta.m_paramDef->initializer = mInit(self, nInit);
        }
        self->m_semContext.reg_param(paramMeta.m_paramDef);
    }

    const TSNode nBody      = util::child_by_field_name(node, "body");
    const StmtMapper mBody  = m_mapManager.get_stmt_mapper(nBody);
    funcMeta->m_funcDef->body = as<CompoundStmt>(mBody(self, nBody));
    self->m_semContext.leave_scope();
    self->m_semContext.unregister_return_type();
    return funcMeta->m_funcDef;
}

} // namespace astfri::csharp