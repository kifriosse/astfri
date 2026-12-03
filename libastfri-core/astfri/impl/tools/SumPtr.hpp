#ifndef ASTFRI_IMPL_TYPES_PTR_HPP
#define ASTFRI_IMPL_TYPES_PTR_HPP

#include <astfri/impl/TypeInfo.hpp>

#include <concepts>


namespace astfri {


namespace tp {


/**
 * @brief Satisfied iff @c T is derived from @c ASTNode.
 */
template<typename T>
concept IsASTNode = std::derived_from<T, ASTNode>;


/**
 * @brief Satisfied iff @c T is the same type as at least one of @c Ts.
 */
template<typename T, typename... Ts>
concept IsOneOf = (std::same_as<T, Ts> || ...);



/**
 * @brief Non-owning pointer to a node of one of the types @c Ts.
 *
 * Sum type (tagged union) of pointers to @c ASTNode types. Internally holds
 * a plain @c ASTNode pointer, the real type of the pointed node is recovered
 * using its type tag. Once initialized, the pointer is never null: setting
 * it from nullptr throws. Querying a default constructed (uninitialized)
 * instance throws as well.
 *
 * @tparam Ts Node types that can be held. Each must derive from @c ASTNode.
 */
template<IsASTNode... Ts>
class SumPtr {
public:
    /**
     * @brief Creates uninitialized pointer.
     *
     * Calling @c as or @c is on an uninitialized pointer throws.
     */
    constexpr SumPtr();

    /**
     * @brief Creates pointer holding @p ptr.
     * @tparam T Type of the pointed node, must be one of @c Ts.
     * @param ptr Pointer to be held, must not be nullptr.
     * @throws UninitializedException if @p ptr is nullptr.
     */
    template<IsOneOf<Ts...> T>
    constexpr SumPtr(T *ptr);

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
    constexpr SumPtr &operator=(const SumPtr &other) = default;

    /**
     * @brief Default move assignment.
     * @param other Other to be moved (copied).
     */
    constexpr SumPtr &operator=(SumPtr &&other) = default;

    /**
     * @brief Replaces held pointer with @p ptr.
     * @tparam T Type of the pointed node, must be one of @c Ts.
     * @param ptr Pointer to be held, must not be nullptr.
     * @return Reference to this.
     * @throws UninitializedException if @p ptr is nullptr.
     */
    template<IsOneOf<Ts...> T>
    constexpr SumPtr &operator=(T *ptr);

    /**
     * @brief Returns held pointer casted to @c const @c T iff real type of
     * the node is @c T, otherwise returns nullptr.
     * @tparam T Type to cast to, must be one of @c Ts.
     * @return Held node as @c const @c T iff it is @c T, otherwise nullptr.
     * @throws UninitializedException if this pointer is uninitialized.
     */
    template<IsOneOf<Ts...> T>
    const T *as() const;

    /**
     * @brief Returns held pointer casted to @c T iff real type of the node
     * is @c T, otherwise returns nullptr.
     * @tparam T Type to cast to, must be one of @c Ts.
     * @return Held node as @c T iff it is @c T, otherwise nullptr.
     * @throws UninitializedException if this pointer is uninitialized.
     */
    template<IsOneOf<Ts...> T>
    T *as();

    /**
     * @brief Returns true if real type of the held node is @c T.
     * @tparam T Type to check, must be one of @c Ts.
     * @return true iff held node is @c T.
     * @throws UninitializedException if this pointer is uninitialized.
     */
    template<IsOneOf<Ts...> T>
    bool is() const;

    /**
     * @brief Compares held pointers.
     * @param other Other to be compared with.
     * @return true iff both hold the same node (or both are uninitialized).
     */
    constexpr bool operator==(const SumPtr &other) const;

    /**
     * @brief Compares held pointers.
     * @param other Other to be compared with.
     * @return true iff the held pointers differ.
     */
    constexpr bool operator!=(const SumPtr &other) const;

private:
    /**
     * @brief Throws if @p ptr is nullptr.
     * @param ptr Pointer to be checked.
     * @throws UninitializedException if @p ptr is nullptr.
     */
    static constexpr void check_null(ASTNode *ptr);

private:
    /**
     * Held pointer, nullptr iff uninitialized.
     */
    ASTNode *m_ptr;
};


} // namespace tp


} // namespace astfri


#include <astfri/impl/tools/SumPtr.inl>


#endif
