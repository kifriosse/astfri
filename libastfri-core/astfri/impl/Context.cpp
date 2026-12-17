#include "Context.hpp"


namespace astfri {


ExprFactory &Context::exprs() {
    return m_exprs;
}

StmtFactory &Context::stmts() {
    return m_stmts;
}

TypeFactory &Context::types() {
    return m_types;
}


} // namespace astfri
