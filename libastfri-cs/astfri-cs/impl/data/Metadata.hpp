#ifndef CSHARP_METADATA_HPP
#define CSHARP_METADATA_HPP

#include <astfri-cs/impl/CSFwd.hpp>
#include <astfri-cs/impl/data/Identifiers.hpp>
#include <astfri-cs/impl/data/SourceFile.hpp>
#include <astfri-cs/impl/symbols/SymbolTree.hpp>

#include <tree_sitter/api.h>

#include <unordered_map>

namespace astfri {

// forward declarations
struct MemberVarDefStmt;
struct ParamVarDefStmt;
struct FunctionDefStmt;
struct MethodDefStmt;
struct UserTypeDefStmt;

} // namespace astfri

namespace astfri::csharp {

/**
 * @brief Metadata about member variable
 */
struct MemberVarMetadata {
    MemberVarDefStmt* m_varDef{nullptr};
    TSNode m_nVar{};
    TSNode m_nInit{}; // right side of assignment
    // todo maybe add flag for static variable
};

/**
 * @brief Metadata about method parameter
 */
struct ParamMetadata {
    ParamVarDefStmt* m_paramDef{nullptr};
    TSNode m_nParam{};
    TSNode m_nInit{}; // right side of assignment
};

/**
 * @brief Metadata about function
 */
struct FuncMetadata {
    std::vector<ParamMetadata> m_params{};
    FunctionDefStmt* m_funcDef{nullptr};
    TSNode m_nFunc{};
};

/**
 * @brief Metadata about method
 */
struct MethodMetadata {
    std::vector<ParamMetadata> m_params{};
    MethodDefStmt* m_methodDef{nullptr};
    TSNode m_nMethod{};
};

/**
 * @brief Metadata about property
 */
struct PropertyNode {
    MemberVarMetadata m_backingField;
    MethodMetadata m_getter;
    MethodMetadata m_setter;
};

/**
 * @brief Location of type definition in source code
 */
struct TypeDefLoc {
    TSNode m_nType;
    SourceFile* m_src;
};

/**
 * @brief Metadata about user defined type
 */
class TypeMetadata {
private:
    std::unordered_map<MethodId, std::vector<MethodMetadata>> m_methods{};
    IdentifierMap<MemberVarMetadata> m_memberVars{};
    IdentifierMap<PropertyNode> m_properties{};
    std::vector<TypeDefLoc> m_defs{};
    TypeBinding m_tb;

public:
    explicit TypeMetadata(const TypeBinding& tb);
    void add_def(const TSNode& node, SourceFile* src);
    void add_def(TypeDefLoc defLocation);
    void add_method(MethodId id, MethodMetadata methodMetadata);
    bool add_property(std::string name, PropertyNode prop);
    bool add_memb_var(std::string name, const MemberVarMetadata& membVar);

    /**
     * @brief Returns span of locations of type definitions in source code.
     * @return span of type defintion locations for this type
     */
    std::span<const TypeDefLoc> defs();
    /**
     * @brief Finds method with given id. If there are multiple methods with the
     * same id, it will return nullptr.
     * @param id method id to search for
     * @return pointer to method metadata if there is exactly one method with
     * given id, nullptr otherwise
     */
    MethodMetadata* find_method(const MethodId& id);
    /**
     * @brief Finds member variable with given name.
     * @param name name of member variable to search for
     * @return pointer to member variable metadata if there is member variable
     * with given name, nullptr otherwise
     */
    MemberVarMetadata* find_memb_var(std::string_view name);
    /**
     * @brief Finds property with given name.
     * @param name name of property to search for
     * @return pointer to property node if there is property with given name,
     * nullptr otherwise
     */
    PropertyNode* find_property(std::string_view name);
    /**
     * @brief Returns reference to type binding of this type metadata
     * @return reference to type binding of this type metadata
     */
    TypeBinding& tb();
};

} // namespace astfri::csharp

#endif // #define CSHARP_METADATA_HPP
