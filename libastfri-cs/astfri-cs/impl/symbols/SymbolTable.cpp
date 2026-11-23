#include <astfri/Astfri.hpp>

#include <astfri-cs/impl/data/Metadata.hpp>
#include <astfri-cs/impl/symbols/SymbolTable.hpp>
#include <astfri-cs/impl/symbols/SymbolTree.hpp>

namespace astfri::csharp {

SymbolTable::SymbolTable(std::vector<ScopeNode*> implicitUsings) :
    m_globUsings(std::move(implicitUsings)) {
}

const SymbolTree& SymbolTable::symb_tree() {
    return m_symbTree;
}

void SymbolTable::add_glob_using(ScopeNode* node) {
    m_globUsings.push_back(node);
}

void SymbolTable::add_glob_static_using(const TypeBinding& type) {
    m_globStaticUsings.push_back(type);
}

void SymbolTable::add_glob_alias(std::string name, Alias&& alias) {
    m_globAliases.try_emplace(std::move(name), std::move(alias));
}

ScopeNode* SymbolTable::add_type(const TypeBinding& tb, const TSNode& node, SourceFile* src) {
    auto [it, inserted] = m_typeMetadata.try_emplace(tb.m_type, tb);
    if (inserted) {
        it->second.tb().m_treeNode = add_type(tb);
        m_types.push_back(tb.m_type);
    }
    it->second.add_def(node, src);
    return it->second.tb().m_treeNode;
}

ScopeNode* SymbolTable::add_type(const TypeBinding& tb) {
    return m_symbTree.add_type(tb.m_type->scope, tb);
}

ScopeNode* SymbolTable::add_primitive(std::string name, const CSPrimitiveType primitive) {
    return m_symbTree.add_primitive(std::move(name), primitive);
}

TypeMetadata* SymbolTable::get_type_metadata(ScopedType* def) {
    const auto it = m_typeMetadata.find(def);
    return it != m_typeMetadata.end() ? &it->second : nullptr;
}

std::span<const ScopeNode* const> SymbolTable::get_glob_usings() {
    return m_globUsings;
}

std::span<const TypeBinding> SymbolTable::get_glob_static_usings() {
    return m_globStaticUsings;
}

Alias* SymbolTable::get_glob_alias(const std::string_view name) {
    const auto it = m_globAliases.find(name);
    return it != m_globAliases.end() ? &it->second : nullptr;
}

} // namespace astfri::csharp
