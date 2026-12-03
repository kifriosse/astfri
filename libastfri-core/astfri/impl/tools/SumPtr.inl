#ifndef ASTFRI_IMPL_TYPES_PTR_HPP
#    include <astfri/impl/tools/SumPtr.hpp>
#endif

#include <astfri/impl/tools/Exceptions.hpp>


namespace astfri {


namespace tp {


template<IsASTNode... Ts>
constexpr SumPtr<Ts...>::SumPtr() : m_ptr(nullptr) {
}

template<IsASTNode... Ts>
template<IsOneOf<Ts...> T>
constexpr SumPtr<Ts...>::SumPtr(T *ptr) : m_ptr(ptr) {
    check_null(ptr);
}

template<IsASTNode... Ts>
constexpr void SumPtr<Ts...>::check_null(ASTNode *ptr) {
    if (ptr == nullptr) {
        throw UninitializedException();
    }
}

template<IsASTNode... Ts>
template<IsOneOf<Ts...> T>
constexpr SumPtr<Ts...> &SumPtr<Ts...>::operator=(T *ptr) {
    check_null(ptr);
    m_ptr = ptr;
    return *this;
}

// as() and is() are not constexpr: they rely on astfri::as / astfri::is,
// which read the runtime type tag through non-constexpr ASTNode::type().
// we should settle this somehow...

template<IsASTNode... Ts>
template<IsOneOf<Ts...> T>
const T *SumPtr<Ts...>::as() const {
    check_null(m_ptr);
    return ::astfri::as<T>(m_ptr);
}

template<IsASTNode... Ts>
template<IsOneOf<Ts...> T>
T *SumPtr<Ts...>::as() {
    check_null(m_ptr);
    return ::astfri::as<T>(m_ptr);
}

template<IsASTNode... Ts>
template<IsOneOf<Ts...> T>
bool SumPtr<Ts...>::is() const {
    check_null(m_ptr);
    return ::astfri::is<T>(m_ptr);
}

template<IsASTNode... Ts>
constexpr bool SumPtr<Ts...>::operator==(const SumPtr &other) const {
    return m_ptr == other.m_ptr;
}

template<IsASTNode... Ts>
constexpr bool SumPtr<Ts...>::operator!=(const SumPtr &other) const {
    return !(*this == other);
}


} // namespace tp


} // namespace astfri
