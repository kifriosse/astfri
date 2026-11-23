#ifndef CSHARP_IDENTIFIERS_INL
#define CSHARP_IDENTIFIERS_INL

template<>
struct std::hash<astfri::csharp::MethodId> {
    using MethodId = astfri::csharp::MethodId;

    size_t operator()(const MethodId& id) const noexcept {
        size_t seed = std::hash<std::string_view>{}(id.m_name);
        astfri::csharp::util::hash_combine(seed, id.m_paramCount);
        astfri::csharp::util::hash_combine(seed, id.m_isStatic);
        return seed;
    }
};

#endif // CSHARP_IDENTIFIERS_INL