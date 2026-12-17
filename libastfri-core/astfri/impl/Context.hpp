#ifndef ASTFRI_IMPL_CONTEXT_HPP
#define ASTFRI_IMPL_CONTEXT_HPP

#include "ExprFactory.hpp"
#include "TypeFactory.hpp"
#include "StmtFactory.hpp"


namespace astfri {


class Context {
public:
    ExprFactory &exprs();
    StmtFactory &stmts();
    TypeFactory &types();

private:
    ExprFactory m_exprs;
    StmtFactory m_stmts;
    TypeFactory m_types;
};


} // namespace astfri

#endif
