#ifndef CSHARP_IDENTIFIERS_HPP
#define CSHARP_IDENTIFIERS_HPP

// ReSharper disable once CppUnusedIncludeDirective
#include <astfri-cs/impl/util/Common.hpp>

// ReSharper disable once CppUnusedIncludeDirective
#include <functional>
#include <string_view>

namespace astfri::csharp {

/**
 * @brief Identifier for invocations - method call, local function call,
 * delegate call, etc.
 */
struct InvocationId {
    std::string_view m_name;
    size_t m_paramCount{0};
};

/**
 * @brief Identifier for method definitions
 */
struct MethodId {
    std::string_view m_name;
    size_t m_paramCount{0};
    bool m_isStatic;

    bool operator==(const MethodId& other) const;
};

} // namespace astfri::csharp

#include <astfri-cs/impl/data/Identifiers.inl>

#endif
