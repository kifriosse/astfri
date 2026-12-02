#ifndef ASTFRI_IMPL_TYPES_PTR_HPP
#    include <astfri/impl/tools/Ptr.hpp>
#endif

#include <astfri/impl/tools/Exceptions.hpp>


namespace astfri {


namespace tp {


template<IsASTNode... Ts>
SumPtr<Ts...>::SumPtr() : m_ptr(nullptr) {
}

template<IsASTNode... Ts>
template<IsOneOf<Ts...> T>
SumPtr<Ts...>::SumPtr(T *ptr) : m_ptr(ptr) {
    check_null(ptr);
}

template<IsASTNode... Ts>
void SumPtr<Ts...>::check_null(ASTNode *ptr) {
    if (ptr == nullptr) {
        throw UninitializedException();
    }
}

template<IsASTNode... Ts>
template<IsOneOf<Ts...> T>
SumPtr<Ts...> &SumPtr<Ts...>::operator=(T *ptr) {
    check_null(ptr);
    m_ptr = ptr;
    return *this;
}

template<IsASTNode... Ts>
template<IsOneOf<Ts...> T>
const T *SumPtr<Ts...>::as() const {
    return as<T>(m_ptr);
}

template<IsASTNode... Ts>
template<IsOneOf<Ts...> T>
T *SumPtr<Ts...>::as() {
    return as<T>(m_ptr);
}

template<IsASTNode... Ts>
template<IsOneOf<Ts...> T>
bool SumPtr<Ts...>::is() const {
    return is<T>(m_ptr);
}

template<IsASTNode... Ts>
bool SumPtr<Ts...>::operator==(const SumPtr &other) const {
    return m_ptr == other.m_ptr;
}

template<IsASTNode... Ts>
bool SumPtr<Ts...>::operator!=(const SumPtr &other) const {
    return !(*this == other);
}


} // namespace tp


} // namespace astfri
