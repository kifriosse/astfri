#include <astfri/Astfri.hpp>

#include <astfri-cs/impl/symbols/SymbolTree.hpp>

#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <variant>

namespace astfri::csharp {

std::string ExternalMarker::take_name() {
    return std::move(m_qualifName);
}

Nms::Nms(const std::string_view name) :
    m_name(name) {
}

void Nms::add_static_using(SourceFile* src, const TypeBinding type) {
    if (src) {
        auto [it, inserted] = m_staticUsings.try_emplace(src);
        it->second.push_back(type);
    }
}

void Nms::add_alias(std::string aliasName, SourceFile* src, Alias alias) {
    if (src) {
        auto [idIt, _] = m_aliases.try_emplace(std::move(aliasName));
        idIt->second.try_emplace(src, alias);
    }
}

const Alias* Nms::find_alias(const std::string_view aliasName, SourceFile* src) const {
    if (src) {
        const auto alisesIt = m_aliases.find(aliasName);
        if (alisesIt != m_aliases.end()) {
            const auto aliasIt = alisesIt->second.find(src);
            if (aliasIt != alisesIt->second.end())
                return &aliasIt->second;
        }
    }
    return nullptr;
}

std::span<const TypeBinding> Nms::get_static_usings(SourceFile* src) const {
    if (src) {
        const auto it = m_staticUsings.find(src);
        if (it != m_staticUsings.end())
            return it->second;
    }
    return {};
}

std::string_view Nms::get_name() const {
    return m_name;
}

ScopeNode::ScopeNode(NodeData content, ScopeNode* parent) :
    m_data(std::move(content)),
    m_parent(parent) {
    if (auto* b = std::get_if<TypeBinding>(&m_data))
        b->m_treeNode = this;
}

ScopeNode* ScopeNode::parent() const {
    return m_parent;
}

ScopeNode* ScopeNode::find_child(const std::string_view childName) const {
    const auto it = m_children.find(childName);
    return it != m_children.end() ? it->second.get() : nullptr;
}

ScopeNode* ScopeNode::add_child(const std::string_view name, NodeData content) {
    auto [it, inserted] = m_children.try_emplace(std::string(name));
    if (inserted) {
        it->second = std::make_unique<ScopeNode>(std::move(content), this);
    }
    return it->second.get();
}

ScopeNode::NodeData& ScopeNode::data() {
    return m_data;
}

SymbolTree::SymbolTree() :
    m_root(std::make_unique<ScopeNode>(Nms({}))) {
}

ScopeNode* SymbolTree::root() const {
    return m_root.get();
}

ScopeNode* SymbolTree::add_scope(const Scope& scope) {
    ScopeNode* current = root();
    for (const std::string& str : scope.names) {
        current = current->add_child(str, Nms(str));
    }
    return current;
}

ScopeNode* SymbolTree::add_type(const Scope& scope, const TypeBinding& tb) {
    ScopeNode* last = add_scope(scope);
    return last->add_child(tb.m_type->name, tb);
}

ScopeNode* SymbolTree::add_primitive(std::string name, CSPrimitiveType primitive) {
    static const Scope systemScope = mk_scope("System");
    ScopeNode* last                = add_scope(systemScope);
    return last->add_child(std::move(name), primitive);
}

ScopeNode* SymbolTree::find_node(const Scope& scope) const {
    return find_node({}, scope);
}

ScopeNode* SymbolTree::find_node(const Scope& start, const Scope& end) const {
    ScopeNode* current = m_root.get();
    auto process       = [&current](const Scope& scope) -> bool {
        for (const std::string_view qualif : scope.names) {
            ScopeNode* child = current->find_child(qualif);
            if (! child)
                return false;

            current = child;
        }
        return true;
    };

    if (! process(start) || ! process(end))
        return nullptr;

    return current;
}

TypeBinding* type_from_alias(const Alias& alias) {
    if (const auto* nodeHandle = std::get_if<ScopeNode*>(&alias)) {
        ScopeNode* node = *nodeHandle;
        if (auto* binding = node->is_a<TypeBinding>()) {
            return binding;
        }
    }
    return nullptr;
}

} // namespace astfri::csharp