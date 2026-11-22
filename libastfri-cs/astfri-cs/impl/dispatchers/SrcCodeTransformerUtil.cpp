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
    const TypeMapper tm                 = mapManager_.get_type_mapper(nType);
    Type* type                          = tm(&typeTrs_, nType);

    std::vector<VarDefStmt*> varDefs;
    auto process = [&](const TSQueryMatch& match) {
        for (uint32_t i = 0; i < match.capture_count; ++i) {
            const TSNode nVarDecltotr = match.captures[i].node;
            TSNode n_varName          = ts_node_named_child(nVarDecltotr, 0);
            TSNode nInit              = ts_node_named_child(nVarDecltotr, 1);
            std::string_view name     = util::extract_text(n_varName, src_str());
            Expr* init                = nullptr;
            if (! ts_node_is_null(nInit)) {
                const ExprMapper mInit = mapManager_.get_expr_mapper(nInit);
                init                   = mInit(this, nInit);
            }

            VarDefStmt* varDef = nullptr;
            switch (defType) {
            case util::VarDefType::Member: {
                const MemberVarMetadata* varMeta
                    = semContext_.find_memb_var(name, semContext_.current_type()->type);

                varDef              = varMeta->varDef;
                varDef->initializer = init;
                break;
            }
            case util::VarDefType::Local:
                // todo handle const
                varDef = stmtFact_.mk_local_var_def(std::string(name), type, init);
                semContext_.reg_local_var(as<LocalVarDefStmt>(varDef));
                break;
            case util::VarDefType::Global:
                // todo handle const
                varDef = stmtFact_.mk_global_var_def(std::string(name), type, init);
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
        return stmtFact_.mk_def(std::move(varDefs));

    return varDefs.front();
}

Stmt* SrcCodeTransformer::make_while_loop(const TSNode& node, const bool is_while) {
    const TSNode nCond     = util::child_by_field_name(node, "condition");
    const TSNode nBody     = util::child_by_field_name(node, "body");
    const ExprMapper mCond = mapManager_.get_expr_mapper(nCond);
    const StmtMapper mBody = mapManager_.get_stmt_mapper(nBody);
    Expr* cond             = mCond(this, nCond);
    Stmt* body             = mBody(this, nBody);

    if (is_while)
        return stmtFact_.mk_while(cond, body);
    return stmtFact_.mk_do_while(cond, body);
}

FunctionDefStmt* SrcCodeTransformer::make_func_stmt(const TSNode& node, const bool isMethod) {
    semContext_.enter_scope();

    FunctionDefStmt* funcDef = stmtFact_.mk_function_def();
    const TSNode nRetType    = util::child_by_field_name(node, isMethod ? "returns" : "type");
    const TSNode nName       = util::child_by_field_name(node, "name");
    const TSNode nParam      = util::child_by_field_name(node, "parameters");
    const TSNode nBody       = util::child_by_field_name(node, "body");

    // todo handle generic parameters
    const TypeMapper tm    = mapManager_.get_type_mapper(nRetType);
    const StmtMapper mBody = mapManager_.get_stmt_mapper(nBody);
    Type* retType          = tm(&typeTrs_, nRetType);

    semContext_.reg_return(retType);

    funcDef->retType = retType;
    funcDef->name    = util::extract_text(nName, src_str());
    funcDef->params  = make_param_list(nParam, false);
    funcDef->body    = as<CompoundStmt>(mBody(this, nBody));

    semContext_.leave_scope();
    semContext_.unregister_return_type();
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

        const ExprMapper mExpr = mapManager_.get_expr_mapper(nCurrent);
        exprs.push(mExpr(this, nCurrent));
    }

    if (exprs.empty())
        return nullptr;

    Expr* initExpr = exprs.front();
    exprs.pop();

    while (! exprs.empty()) {
        Expr* right = exprs.front();
        exprs.pop();
        initExpr = exprFact_.mk_bin_on(initExpr, BinOpType::Comma, right);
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
        const TypeMapper tm = mapManager_.get_type_mapper(nType);
        Type* type          = tm(&typeTrs_, nType);
        Expr* init          = nullptr;
        if (! makeShallow && ! ts_node_is_null(nInit)) {
            const ExprMapper mInit = mapManager_.get_expr_mapper(nInit);
            init                   = mInit(this, nInit);
        }
        ParamVarDefStmt* paramDef = stmtFact_.mk_param_var_def(std::move(name), type, init);
        this->semContext_.reg_param(paramDef);
        params.push_back(paramDef);
    };
    util::process_param_list(node, std::move(collector));
    return params;
}

std::vector<Expr*> SrcCodeTransformer::visit_arg_list(const TSNode& node) {
    std::vector<Expr*> exprs;
    auto process = [this, &exprs](const TSNode& current) -> void {
        const TSNode nChild    = ts_node_child(current, 0);
        const ExprMapper mExpr = mapManager_.get_expr_mapper(nChild);
        exprs.emplace_back(mExpr(this, nChild));
    };
    util::for_each_child_node(node, process);
    return exprs;
}

Stmt* SrcCodeTransformer::visit_for_init_var_def(const TSNode& node) {
    std::vector<VarDefStmt*> varDefs;
    const TSNode nType  = util::child_by_field_name(node, "type");
    const TypeMapper tm = mapManager_.get_type_mapper(nType);

    auto proces         = [&](const TSQueryMatch& match) {
        for (uint32_t i = 0; i < match.capture_count; ++i) {
            const TSNode nDecltor   = match.captures[i].node;
            TSNode nName            = ts_node_named_child(nDecltor, 0);
            TSNode nRight           = ts_node_named_child(nDecltor, 1);
            const ExprMapper mRight = mapManager_.get_expr_mapper(nRight);
            LocalVarDefStmt* varDef = stmtFact_.mk_local_var_def(
                util::extract_text_str(nName, src_str()),
                tm(&typeTrs_, nType),
                mRight(this, nRight)
            );
            varDefs.push_back(varDef);
            semContext_.reg_local_var(varDef);
        }
    };
    util::for_each_match(node, maps::QueryType::VarDecltor, proces);

    if (varDefs.size() > 1)
        return stmtFact_.mk_def(std::move(varDefs));
    return varDefs.front();
}

std::string_view SrcCodeTransformer::src_str() const {
    return currentSrc_ ? currentSrc_->srcStr
                       : throw std::logic_error("Current source code is not set");
}

SourceFile* SrcCodeTransformer::src() const {
    return currentSrc_ ? currentSrc_ : throw std::logic_error("Current source code is not set");
}

} // namespace astfri::csharp