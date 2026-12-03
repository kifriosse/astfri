#ifndef ASTFRI_IMPL_TYPES_PTR_HPP
#define ASTFRI_IMPL_TYPES_PTR_HPP

#include <astfri/impl/TypeInfo.hpp>

#include <concepts>


namespace astfri {


namespace tp {


template<typename T>
concept IsASTNode = std::derived_from<T, ASTNode>;



template<typename T, typename... Ts>
concept IsOneOf = (std::same_as<T, Ts> || ...);



/**
 * @brief TODO
 */
template<IsASTNode... Ts>
class SumPtr {
public:
    SumPtr();

    template<IsOneOf<Ts...> T>
    SumPtr(T *ptr);

    /**
     * @brief Default copy constructor.
     * @param other Other to be copied.
     */
    constexpr SumPtr(const SumPtr &other) = default;

    /**
     * @brief Default move constructor, practically does copy.
     * @param other Other to be moved.
     */
    constexpr SumPtr(SumPtr &&other) = default;

    /**
     * @brief Default copy assignment.
     * @param other Other to be copied.
     */
    SumPtr &operator=(const SumPtr &other) = default;

    /**
     * @brief Default move assignment.
     * @param other Other to be moved (copied).
     */
    SumPtr &operator=(SumPtr &&other) = default;

    template<IsOneOf<Ts...> T>
    SumPtr &operator=(T *ptr);

    template<IsOneOf<Ts...> T>
    const T *as() const;

    template<IsOneOf<Ts...> T>
    T *as();

    template<IsOneOf<Ts...> T>
    bool is() const;

    bool operator==(const SumPtr &other) const;

    bool operator!=(const SumPtr &other) const;

private:
    static void check_null(ASTNode *ptr);

private:
    ASTNode *m_ptr;
};


} // namespace tp


} // namespace astfri

#endif
