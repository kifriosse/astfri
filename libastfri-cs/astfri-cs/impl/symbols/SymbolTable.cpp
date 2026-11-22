#include <astfri/Astfri.hpp>

#include <astfri-cs/impl/data/Metadata.hpp>
#include <astfri-cs/impl/symbols/SymbolTable.hpp>
#include <astfri-cs/impl/symbols/SymbolTree.hpp>

namespace astfri::csharp {

SymbolTable::SymbolTable(std::vector<ScopeNode*> implicitUsings) :
    globUsings_(std::move(implicitUsings)) {
}

const SymbolTree& SymbolTable::symb_tree() {
    return symbTree_;
}

void SymbolTable::add_glob_using(ScopeNode* node) {
    globUsings_.push_back(node);
}

void SymbolTable::add_glob_static_using(const TypeBinding& type) {
    globStaticUsings_.push_back(type);
}

void SymbolTable::add_glob_alias(std::string name, Alias&& alias) {
    globAliases_.try_emplace(std::move(name), std::move(alias));
}

ScopeNode* SymbolTable::add_type(const TypeBinding& tb, const TSNode& node, SourceFile* src) {
    auto [it, inserted] = typeMetadata_.try_emplace(tb.type, tb);
    if (inserted) {
        it->second.tb().treeNode = add_type(tb);
        types_.push_back(tb.type);
    }
    it->second.add_def(node, src);
    return it->second.tb().treeNode;
}

ScopeNode* SymbolTable::add_type(const TypeBinding& tb) {
    return symbTree_.add_type(tb.type->scope, tb);
}

ScopeNode* SymbolTable::add_primitive(std::string name, const CSPrimitiveType primitive) {
    return symbTree_.add_primitive(std::move(name), primitive);
}

TypeMetadata* SymbolTable::get_type_metadata(ScopedType* def) {
    const auto it = typeMetadata_.find(def);
    return it != typeMetadata_.end() ? &it->second : nullptr;
}

std::span<const ScopeNode* const> SymbolTable::get_glob_usings() {
    return globUsings_;
}

std::span<const TypeBinding> SymbolTable::get_glob_static_usings() {
    return globStaticUsings_;
}

Alias* SymbolTable::get_glob_alias(const std::string_view name) {
    const auto it = globAliases_.find(name);
    return it != globAliases_.end() ? &it->second : nullptr;
}

} // namespace astfri::csharp
