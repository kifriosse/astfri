#include <astfri-cs/impl/data/Metadata.hpp>

namespace astfri::csharp {

TypeMetadata::TypeMetadata(const TypeBinding& tb) :
    m_tb(tb) {
}

void TypeMetadata::add_def(const TSNode& node, SourceFile* src) {
    add_def(TypeDefLoc{.m_nType = node, .m_src = src});
}

void TypeMetadata::add_def(TypeDefLoc defLocation) {
    m_defs.emplace_back(defLocation);
}

void TypeMetadata::add_method(MethodId id, MethodMetadata methodMetadata) {
    auto [it, _] = m_methods.try_emplace(std::move(id));
    it->second.emplace_back(std::move(methodMetadata));
}

bool TypeMetadata::add_property(std::string name, PropertyNode prop) {
    auto [it, inserted] = m_properties.try_emplace(std::move(name));
    if (inserted) {
        it->second = std::move(prop);
    }
    return inserted;
}

bool TypeMetadata::add_memb_var(std::string name, const MemberVarMetadata& membVar) {
    auto [it, inserted] = m_memberVars.try_emplace(std::move(name));
    if (inserted) {
        it->second = membVar;
    }
    return inserted;
}

std::span<const TypeDefLoc> TypeMetadata::defs() {
    return m_defs;
}

MethodMetadata* TypeMetadata::find_method(const MethodId& id) {
    const auto it = m_methods.find(id);
    if (it != m_methods.end() && it->second.size() == 1) {
        return &it->second.front();
    }
    return nullptr;
}

MemberVarMetadata* TypeMetadata::find_memb_var(const std::string_view name) {
    const auto it = m_memberVars.find(name);
    if (it != m_memberVars.end()) {
        return &it->second;
    }
    return nullptr;
}

PropertyNode* TypeMetadata::find_property(const std::string_view name) {
    const auto it = m_properties.find(name);
    if (it != m_properties.end()) {
        return &it->second;
    }
    return nullptr;
}

TypeBinding& TypeMetadata::tb() {
    return m_tb;
}

} // namespace astfri::csharp