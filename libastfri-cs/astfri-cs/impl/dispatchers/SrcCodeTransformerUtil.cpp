#include <astfri/Astfri.hpp>

#include <astfri-cs/impl/CSFwd.hpp>
#include <astfri-cs/impl/data/CSModifiers.hpp>
#include <astfri-cs/impl/dispatchers/SrcCodeTransformer.hpp>
#include <astfri-cs/impl/registries/Maps.hpp>
#include <astfri-cs/impl/registries/QueryRegistry.hpp>
#include <astfri-cs/impl/util/TSUtil.hpp>

#include <tree_sitter/api.h>

#include <queue>
#include <stdexcept>
#include <string>
#include <string_view>

namespace astfri::csharp {

Stmt* SrcCodeTransformer::visit_var_def_stmt(const TSNode& node, const util::VarDefType defType) {
    TSNode nVarDecl{};

    [[maybe_unused]] CSModifiers modifs = CSModifiers::parse_var_modifs(node, src_str(), &nVarDecl);

    const TSNode nType                  = util::child_by_field_name(nVarDecl, "type");
    const TypeMapper tm                 = m_mapManager.get_type_mapper(nType);
    Type* type                          = tm(&m_typeTrs, nType);

    std::vector<VarDefStmt*> varDefs;
    auto process = [&](const TSQueryMatch& match) {
        for (uint32_t i = 0; i < match.capture_count; ++i) {
            const TSNode nVarDecltotr = match.captures[i].node;
            TSNode n_varName          = ts_node_named_child(nVarDecltotr, 0);
            TSNode nInit              = ts_node_named_child(nVarDecltotr, 1);
            std::string_view name     = util::extract_text(n_varName, src_str());
            Expr* init                = nullptr;
            if (! ts_node_is_null(nInit)) {
                const ExprMapper mInit = m_mapManager.get_expr_mapper(nInit);
                init                   = mInit(this, nInit);
            }

            VarDefStmt* varDef = nullptr;
            switch (defType) {
            case util::VarDefType::Member: {
                const MemberVarMetadata* varMeta
                    = m_semContext.find_memb_var(name, m_semContext.current_type()->m_type);

                varDef              = varMeta->m_varDef;
                varDef->initializer = init;
                break;
            }
            case util::VarDefType::Local:
                // todo handle const
                varDef = m_stmtFact.mk_local_var_def(std::string(name), type, init);
                m_semContext.reg_local_var(as<LocalVarDefStmt>(varDef));
                break;
            case util::VarDefType::Global:
                // todo handle const
                varDef = m_stmtFact.mk_global_var_def(std::string(name), type, init);
                break;
            }

            if (varDef) {
                // var_def->name_ = var_name;
                varDefs.push_back(varDef);
            }
        }
    };
    util::for_each_match(node, maps::QueryType::VarDecltor, process);

    if (varDefs.size() > 1)
        return m_stmtFact.mk_def(std::move(varDefs));

    return varDefs.front();
}

Stmt* SrcCodeTransformer::make_while_loop(const TSNode& node, const bool is_while) {
    const TSNode nCond     = util::child_by_field_name(node, "condition");
    const TSNode nBody     = util::child_by_field_name(node, "body");
    const ExprMapper mCond = m_mapManager.get_expr_mapper(nCond);
    const StmtMapper mBody = m_mapManager.get_stmt_mapper(nBody);
    Expr* cond             = mCond(this, nCond);
    Stmt* body             = mBody(this, nBody);

    if (is_while)
        return m_stmtFact.mk_while(cond, body);
    return m_stmtFact.mk_do_while(cond, body);
}

FunctionDefStmt* SrcCodeTransformer::make_func_stmt(const TSNode& node, const bool isMethod) {
    m_semContext.enter_scope();

    FunctionDefStmt* funcDef = m_stmtFact.mk_function_def();
    const TSNode nRetType    = util::child_by_field_name(node, isMethod ? "returns" : "type");
    const TSNode nName       = util::child_by_field_name(node, "name");
    const TSNode nParam      = util::child_by_field_name(node, "parameters");
    const TSNode nBody       = util::child_by_field_name(node, "body");

    // todo handle generic parameters
    const TypeMapper tm    = m_mapManager.get_type_mapper(nRetType);
    const StmtMapper mBody = m_mapManager.get_stmt_mapper(nBody);
    Type* retType          = tm(&m_typeTrs, nRetType);

    m_semContext.reg_return(retType);

    funcDef->retType = retType;
    funcDef->name    = util::extract_text(nName, src_str());
    funcDef->params  = make_param_list(nParam, false);
    funcDef->body    = as<CompoundStmt>(mBody(this, nBody));

    m_semContext.leave_scope();
    m_semContext.unregister_return_type();
    return funcDef;
}

Expr* SrcCodeTransformer::expr_list_to_comma_op(const TSNode& nStart, const TSNode* nEnd) {
    std::queue<Expr*> exprs;
    TSNode nNext = nStart;
    while (! ts_node_is_null(nNext)) {
        TSNode nCurrent = nNext;
        nNext           = ts_node_next_sibling(nCurrent);
        if (nEnd && ts_node_eq(nCurrent, *nEnd))
            break;

        if (! ts_node_is_named(nCurrent))
            continue;

        const ExprMapper mExpr = m_mapManager.get_expr_mapper(nCurrent);
        exprs.push(mExpr(this, nCurrent));
    }

    if (exprs.empty())
        return nullptr;

    Expr* initExpr = exprs.front();
    exprs.pop();

    while (! exprs.empty()) {
        Expr* right = exprs.front();
        exprs.pop();
        initExpr = m_exprFact.mk_bin_on(initExpr, BinOpType::Comma, right);
    }
    return initExpr;
}

std::vector<ParamVarDefStmt*> SrcCodeTransformer::make_param_list(
    const TSNode& node,
    const bool makeShallow
) {
    std::vector<ParamVarDefStmt*> params;
    auto collector = [&](const TSNode& current) {
        const TSNode nName  = util::child_by_field_name(current, "name");
        const TSNode nType  = util::child_by_field_name(current, "type");
        const TSNode nInit  = ts_node_next_named_sibling(nName);
        std::string name    = util::extract_text_str(nName, src_str());
        const TypeMapper tm = m_mapManager.get_type_mapper(nType);
        Type* type          = tm(&m_typeTrs, nType);
        Expr* init          = nullptr;
        if (! makeShallow && ! ts_node_is_null(nInit)) {
            const ExprMapper mInit = m_mapManager.get_expr_mapper(nInit);
            init                   = mInit(this, nInit);
        }
        ParamVarDefStmt* paramDef = m_stmtFact.mk_param_var_def(std::move(name), type, init);
        this->m_semContext.reg_param(paramDef);
        params.push_back(paramDef);
    };
    util::process_param_list(node, std::move(collector));
    return params;
}

std::vector<Expr*> SrcCodeTransformer::visit_arg_list(const TSNode& node) {
    std::vector<Expr*> exprs;
    auto process = [this, &exprs](const TSNode& current) -> void {
        const TSNode nChild    = ts_node_child(current, 0);
        const ExprMapper mExpr = m_mapManager.get_expr_mapper(nChild);
        exprs.emplace_back(mExpr(this, nChild));
    };
    util::for_each_child_node(node, process);
    return exprs;
}

Stmt* SrcCodeTransformer::visit_for_init_var_def(const TSNode& node) {
    std::vector<VarDefStmt*> varDefs;
    const TSNode nType  = util::child_by_field_name(node, "type");
    const TypeMapper tm = m_mapManager.get_type_mapper(nType);

    auto proces         = [&](const TSQueryMatch& match) {
        for (uint32_t i = 0; i < match.capture_count; ++i) {
            const TSNode nDecltor   = match.captures[i].node;
            TSNode nName            = ts_node_named_child(nDecltor, 0);
            TSNode nRight           = ts_node_named_child(nDecltor, 1);
            const ExprMapper mRight = m_mapManager.get_expr_mapper(nRight);
            LocalVarDefStmt* varDef = m_stmtFact.mk_local_var_def(
                util::extract_text_str(nName, src_str()),
                tm(&m_typeTrs, nType),
                mRight(this, nRight)
            );
            varDefs.push_back(varDef);
            m_semContext.reg_local_var(varDef);
        }
    };
    util::for_each_match(node, maps::QueryType::VarDecltor, proces);

    if (varDefs.size() > 1)
        return m_stmtFact.mk_def(std::move(varDefs));
    return varDefs.front();
}

std::string_view SrcCodeTransformer::src_str() const {
    return m_currentSrc ? m_currentSrc->m_srcStr
                       : throw std::logic_error("Current source code is not set");
}

SourceFile* SrcCodeTransformer::src() const {
    return m_currentSrc ? m_currentSrc : throw std::logic_error("Current source code is not set");
}

} // namespace astfri::csharp