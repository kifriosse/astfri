#include <astfri-ted/impl/NodeComparator.hpp>
#include <stdexcept>

namespace astfri::ted {


NodeComparator::NodeComparator(const AttributeConfig& config) : m_config(config) {}

bool NodeComparator::equal(const NodeReference& a, const NodeReference& b) const {
    (void)a;
    (void)b;
    throw std::logic_error("equal: not implemented yet!");
}


bool NodeComparator::equal_expr(const astfri::Expr* a, const astfri::Expr* b) const {
    (void)a;
    (void)b;
    throw std::logic_error("equal_expr: not implemented yet!");

}
bool NodeComparator::equal_stmt(const astfri::Stmt* a, const astfri::Stmt* b) const {
    (void)a;
    (void)b;
    throw std::logic_error("equal_stmt: not implemented yet!");

}
bool NodeComparator::equal_type(const astfri::Type* a, const astfri::Type* b) const {
    (void)a;
    (void)b;
    throw std::logic_error("equal_type: not implemented yet!");

}

} // namespace astfri::ted
