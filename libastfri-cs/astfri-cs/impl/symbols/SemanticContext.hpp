#ifndef CSHARP_SEMANTIC_CONTEXT_HPP
#define CSHARP_SEMANTIC_CONTEXT_HPP

#include <astfri-cs/impl/CSFwd.hpp>
#include <astfri-cs/impl/data/AccessType.hpp>
#include <astfri-cs/impl/data/Metadata.hpp>
#include <astfri-cs/impl/symbols/SymbolTable.hpp>

#include <unordered_map>
#include <vector>

namespace astfri {
// Forward declarations
struct VarDefStmt;
struct LocalVarDefStmt;
struct Stmt;
struct UserTypeDefStmt;
} // namespace astfri

namespace astfri::csharp {

/**
 * @brief Context for tracking scopes for resolving variable references and
 * local functions
 */
struct ScopeContext {
    // TODO scope type to diffenciate between local function scope lambda scope and block scope
    std::vector<std::vector<Stmt*>> m_scopeStack{};
    IdentifierMap<ParamVarDefStmt*> m_params{};
    IdentifierMap<LocalVarDefStmt*> m_localVars{};
    IdentifierMap<FuncMetadata> m_functions{};
    IdentifierMap<LabelStmt*> m_gotoLabels{};
};

/**
 * @brief Context for semantics. Contains symbol table and contexts
 * @note Class contains reference to SymbolTable. SymbolTable's lifetime
 * must exceed or be same as SemanticContext's lifetime.
 */
class SemanticContext {
private:
    ScopeContext m_scopeContext{};
    std::optional<TypeBinding> m_typeContext{};
    std::vector<Type*> m_retTypeContext{};
    SymbolTable& m_symbTable;

public:
    explicit SemanticContext(SymbolTable& symbTable);

    auto get_type_metadata() const;

    void enter_type(TypeBinding& tb);
    void enter_scope();

    void reg_return(Type* returnType);
    void reg_local_var(LocalVarDefStmt* varDef);
    void reg_param(ParamVarDefStmt* varDef);
    void reg_local_func(FuncMetadata funcMeta);

    void leave_type();
    void leave_scope();
    void unregister_return_type();

    std::optional<TypeBinding> current_type() const;
    Type* current_return_type() const;
    VarDefStmt* find_var(std::string_view name, access::Qualifier qualifier) const;
    const FuncMetadata* find_func(std::string_view funcName) const;
    const MethodMetadata* find_method(const MethodId& methodId, ScopedType* owner) const;
    MemberVarMetadata* find_memb_var(std::string_view name, ScopedType* owner) const;
    InvocationType find_invoc_type(const InvocationId& id, access::Qualifier quelifier) const;
};

} // namespace astfri::csharp

#include <astfri-cs/impl/SemanticContext.inl>

#endif // CSHARP_SEMANTIC_CONTEXT_HPP