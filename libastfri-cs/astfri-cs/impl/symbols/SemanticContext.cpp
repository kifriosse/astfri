#include <astfri/Astfri.hpp>

#include <astfri-cs/impl/data/AccessType.hpp>
#include <astfri-cs/impl/data/Identifiers.hpp>
#include <astfri-cs/impl/data/Metadata.hpp>
#include <astfri-cs/impl/symbols/SemanticContext.hpp>
#include <astfri-cs/impl/util/AstfriUtil.hpp>
#include <astfri-cs/impl/util/Common.hpp>

#include <algorithm>
#include <string>

namespace astfri::csharp {

SemanticContext::SemanticContext(SymbolTable& symbTable) :
    m_symbTable(symbTable) {
}

void SemanticContext::enter_type(TypeBinding& tb) {
    m_typeContext = tb;
    enter_scope();
}

void SemanticContext::enter_scope() {
    m_scopeContext.m_scopeStack.emplace_back();
}

void SemanticContext::reg_local_var(LocalVarDefStmt* varDef) {
    m_scopeContext.m_scopeStack.back().push_back(varDef);
    m_scopeContext.m_localVars.emplace(varDef->name, varDef);
}

void SemanticContext::reg_param(ParamVarDefStmt* varDef) {
    m_scopeContext.m_scopeStack.back().push_back(varDef);
    m_scopeContext.m_params.emplace(varDef->name, varDef);
}

void SemanticContext::reg_local_func(FuncMetadata funcMeta) {
    const auto funcDef = funcMeta.m_funcDef;
    m_scopeContext.m_scopeStack.back().push_back(funcDef);
    m_scopeContext.m_functions.emplace(funcDef->name, std::move(funcMeta));
}

void SemanticContext::reg_return(Type* returnType) {
    m_retTypeContext.push_back(returnType);
}

void SemanticContext::leave_type() {
    m_typeContext = std::nullopt;
    leave_scope();
}

void SemanticContext::leave_scope() {
    if (m_scopeContext.m_scopeStack.empty())
        return;

    for (const auto scopeMemb : m_scopeContext.m_scopeStack.back()) {
        switch (scopeMemb->type()) {
        case ASTNodeType::LocalVarDefStmt:
            m_scopeContext.m_localVars.erase(as<LocalVarDefStmt>(scopeMemb)->name);
            break;
        case ASTNodeType::ParamVarDefStmt:
            m_scopeContext.m_params.erase(as<ParamVarDefStmt>(scopeMemb)->name);
            break;
        case ASTNodeType::FunctionDefStmt:
            m_scopeContext.m_functions.erase(as<FunctionDefStmt>(scopeMemb)->name);
            break;
        default:
            break;
        }
    }
    m_scopeContext.m_scopeStack.pop_back();
}

void SemanticContext::unregister_return_type() {
    if (! m_retTypeContext.empty())
        m_retTypeContext.pop_back();
}

std::optional<TypeBinding> SemanticContext::current_type() const {
    return m_typeContext;
}

Type* SemanticContext::current_return_type() const {
    return m_retTypeContext.empty() ? nullptr : m_retTypeContext.back();
}

VarDefStmt* SemanticContext::find_var(
    const std::string_view name,
    const access::Qualifier qualifier
) const {
    util::Overloaded overloaded{
        [&](const access::None&) -> VarDefStmt* {
            // local variables
            const auto itLocal = m_scopeContext.m_localVars.find(name);
            if (itLocal != m_scopeContext.m_localVars.end())
                return itLocal->second;

            // parameters
            const auto itParam = m_scopeContext.m_params.find(name);
            if (itParam != m_scopeContext.m_params.end())
                return itParam->second;

            // member variables - includes both static and instance members
            const auto currentType = current_type();

            if (! currentType)
                return nullptr;

            if (auto* typeMeta = m_symbTable.get_type_metadata(currentType->m_type)) {
                if (const auto* varMeta = typeMeta->find_memb_var(name))
                    return varMeta->m_varDef;
            }
            return nullptr;
        },
        [&](const access::Instance&) -> VarDefStmt* {
            auto currentType = as<ClassType>(current_type()->m_type);

            while (currentType) {
                if (const auto metadata = find_memb_var(name, currentType)) {
                    return metadata->m_varDef;
                }
                currentType = util::get_base(currentType);
            }
            // todo handle properties
            return nullptr;
        },
        [&](const access::Static& staticMemb) -> VarDefStmt* {
            const auto metadata = find_memb_var(name, staticMemb.m_owner);
            return metadata->m_varDef;
        },
        [&](const access::Base& base) -> VarDefStmt* {
            if (const auto metadata = find_memb_var(name, base.m_parent))
                return metadata->m_varDef;
            return nullptr;
        },
        [&](const access::Unknown&) -> VarDefStmt* { return nullptr; }
    };
    return std::visit(overloaded, qualifier);
}

const FuncMetadata* SemanticContext::find_func(const std::string_view funcName) const {
    auto& funcs       = m_scopeContext.m_functions;
    const auto itFunc = funcs.find(funcName);
    return itFunc == funcs.end() ? nullptr : &itFunc->second;
}

const MethodMetadata* SemanticContext::find_method(
    const MethodId& methodId,
    ScopedType* owner
) const {
    if (! owner)
        return nullptr;

    switch (owner->type()) {
    case ASTNodeType::ClassType: {
        auto* current = as<ClassType>(owner);
        while (current) {
            TypeMetadata* typeMeta = m_symbTable.get_type_metadata(current);
            if (! typeMeta)
                return nullptr;

            if (const auto* methodMeta = typeMeta->find_method(methodId))
                return methodMeta;

            current = util::get_base(current);
        }
    }
    case ASTNodeType::InterfaceType: {
        TypeMetadata* typeMeta = m_symbTable.get_type_metadata(owner);
        if (! typeMeta)
            return nullptr;

        if (const auto* methodMeta = typeMeta->find_method(methodId))
            return methodMeta;
    }
    default:
        return nullptr;
    }
}

MemberVarMetadata* SemanticContext::find_memb_var(
    const std::string_view name,
    ScopedType* owner
) const {
    if (! owner)
        return nullptr;

    switch (owner->type()) {
    case ASTNodeType::ClassType: {
        auto* current = as<ClassType>(owner);
        while (current) {
            TypeMetadata* typeMeta = m_symbTable.get_type_metadata(current);
            if (! typeMeta)
                return nullptr;

            if (auto* varMeta = typeMeta->find_memb_var(name))
                return varMeta;

            ClassDefStmt* def = current->def;
            current           = util::get_base(current);
        }
    }
    case ASTNodeType::InterfaceType: {
        TypeMetadata* typeMeta = m_symbTable.get_type_metadata(owner);
        return typeMeta ? typeMeta->find_memb_var(name) : nullptr;
    }
    default:
        return nullptr;
    }
}

InvocationType SemanticContext::find_invoc_type(
    const InvocationId& id,
    access::Qualifier quelifier
) const {
    // todo static variables
    if ([[maybe_unused]] VarDefStmt* varDef = find_var(id.m_name, quelifier)) {
        /* todo
         * this should probably be something else like a delegate invocation
         * since delegate variables dont have to be only lambdas
         */
        return InvocationType::Delegate;
    }

    MethodId methodId{.m_name = id.m_name, .m_paramCount = id.m_paramCount, .m_isStatic = false};

    util::Overloaded overloaded{
        [&](const access::None&) -> InvocationType {
            if ([[maybe_unused]] const FuncMetadata* metadata = find_func(id.m_name))
                return InvocationType::LocalFunc;

            const auto currentType = this->current_type();
            if ([[maybe_unused]] const MethodMetadata* metadata
                = find_method(methodId, currentType->m_type)) {
                return InvocationType::Method;
            }

            methodId.m_isStatic = true;
            if ([[maybe_unused]] const MethodMetadata* metadata
                = find_method(methodId, currentType->m_type)) {
                return InvocationType::StaticMethod;
            }

            return InvocationType::Unknown;
        },
        [&](const access::Instance&) -> InvocationType {
            const auto currentType = this->current_type();

            if ([[maybe_unused]] const MethodMetadata* metadata
                = find_method(methodId, currentType->m_type)) {
                return InvocationType::Method;
            }

            return InvocationType::Unknown;
        },
        [&](const access::Static& staticMemb) -> InvocationType {
            if ([[maybe_unused]] const MethodMetadata* metadata
                = find_method(methodId, staticMemb.m_owner))
                return InvocationType::StaticMethod;

            return InvocationType::Unknown;
        },
        [&](const access::Base& base) -> InvocationType {
            methodId.m_isStatic = true;
            if ([[maybe_unused]] const MethodMetadata* metadata =
                find_method(methodId, base.m_parent)) {
                return InvocationType::Method;
            }
            return InvocationType::Unknown;
        },
        [](const access::Unknown&) -> InvocationType {
            // todo this should be some universal invocation expression
            return InvocationType::Unknown;
        }
    };
    return std::visit(overloaded, quelifier);
}

} // namespace astfri::csharp
