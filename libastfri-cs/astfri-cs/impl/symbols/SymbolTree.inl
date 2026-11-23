#ifndef CSHARP_SYMBOL_TREE_INL
#define CSHARP_SYMBOL_TREE_INL

namespace astfri::csharp {

template<typename T>
requires requires(ScopeNode::NodeData v) { std::get_if<T>(&v); }
T* ScopeNode::is_a() {
    return std::get_if<T>(&m_data);
}

template<typename T>
requires requires(ScopeNode::NodeData v) { std::get_if<T>(&v); }
T& ScopeNode::data() {
    return std::get<T>(m_data);
}

} // namespace astfri::csharp

#endif // CSHARP_SYMBOL_TREE_INL