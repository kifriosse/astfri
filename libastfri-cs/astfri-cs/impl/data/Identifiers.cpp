#include <astfri-cs/impl/data/Identifiers.hpp>

namespace astfri::csharp {

bool MethodId::operator==(const MethodId& other) const {
    return m_name == other.m_name && m_paramCount == other.m_paramCount && m_isStatic == other.m_isStatic;
}

} // namespace astfri::csharp