#include <astfri/Astfri.hpp>

#include <astfri-cs/impl/CSFwd.hpp>
#include <astfri-cs/impl/dispatchers/SrcCodeTransformer.hpp>
#include <astfri-cs/impl/registries/Maps.hpp>
#include <astfri-cs/impl/util/AstfriUtil.hpp>
#include <astfri-cs/impl/util/TSUtil.hpp>

#include <tree_sitter/api.h>

#include <cstring>
#include <string_view>
#include <vector>

namespace astfri::csharp {

Stmt* SrcCodeTransformer::visit_block(SrcCodeTransformer* self, const TSNode& node) {
    self->m_semContext.enter_scope();
    auto discoverFunc = [self](const TSNode& current) -> void {
        if (! ts_node_is_named(current)
            || ts_node_symbol(current) != m_mapManager.get_symbol(NodeType::LocalFuncDecl))
            return;

        self->m_semContext.reg_local_func(
            util::make_func_metadata(current, self->src_str(), self->m_typeTrs)
        );
    };

    util::for_each_child_node(node, discoverFunc);

    std::vector<Stmt*> stmts;
    auto processBody = [self, &stmts](const TSNode& nCurrent) -> void {
        if (! ts_node_is_named(nCurrent))
            return;
        const StmtMapper mStmt = m_mapManager.get_stmt_mapper(nCurrent);
        stmts.push_back(mStmt(self, nCurrent));
    };
    util::for_each_child_node(node, processBody);

    self->m_semContext.leave_scope();

    return m_stmtFact.mk_compound(std::move(stmts));
}

Stmt* SrcCodeTransformer::visit_arrow_body(SrcCodeTransformer* self, const TSNode& node) {
    const TSNode nBody     = ts_node_named_child(node, 0);
    const ExprMapper mBody = m_mapManager.get_expr_mapper(nBody);
    Type* returnType       = self->m_semContext.current_return_type();
    Expr* expr             = mBody(self, nBody);
    Stmt* body;

    if (is<VoidType>(returnType))
        body = m_stmtFact.mk_expr(expr);
    else
        body = m_stmtFact.mk_return(expr);

    return m_stmtFact.mk_compound({body});
}

Stmt* SrcCodeTransformer::visit_while(SrcCodeTransformer* self, const TSNode& node) {
    return self->make_while_loop(node, true);
}

Stmt* SrcCodeTransformer::visit_do_while(SrcCodeTransformer* self, const TSNode& node) {
    return self->make_while_loop(node, false);
}

Stmt* SrcCodeTransformer::visit_for_loop(SrcCodeTransformer* self, const TSNode& node) {
    self->m_semContext.enter_scope();
    const TSNode nInit  = util::child_by_field_name(node, "initializer");
    const TSNode nCond  = util::child_by_field_name(node, "condition");
    const TSNode nStep  = util::child_by_field_name(node, "update");
    const TSNode nBody  = util::child_by_field_name(node, "body");
    const bool condNull = ts_node_is_null(nCond);
    const bool stepNull = ts_node_is_null(nStep);
    Stmt* init          = nullptr;
    Expr* cond          = nullptr;
    Stmt* step          = nullptr;

    if (! ts_node_is_null(nInit)) {
        if (m_mapManager.is_expr(nInit)) {
            const TSNode* nEnd = &nBody;
            if (! condNull)
                nEnd = &nCond;
            else if (! stepNull)
                nEnd = &nStep;

            init = m_stmtFact.mk_expr(self->expr_list_to_comma_op(nInit, nEnd));
        }
        else {
            init = self->visit_for_init_var_def(nInit);
        }
    }

    if (! condNull) {
        const ExprMapper mCond = m_mapManager.get_expr_mapper(nCond);
        cond                   = mCond(self, nCond);
    }

    if (! stepNull) {
        step = m_stmtFact.mk_expr(self->expr_list_to_comma_op(nStep, &nBody));
    }

    const StmtMapper mBody = m_mapManager.get_stmt_mapper(nBody);
    Stmt* body             = mBody(self, nBody);
    self->m_semContext.leave_scope();
    return m_stmtFact.mk_for(init, cond, step, body);
}

Stmt* SrcCodeTransformer::visit_for_each(SrcCodeTransformer* self, const TSNode& node) {
    const TSNode nType  = util::child_by_field_name(node, "type");
    const TSNode hLeft  = util::child_by_field_name(node, "left");
    const TSNode nRight = util::child_by_field_name(node, "right");
    const TSNode nBody  = util::child_by_field_name(node, "body");

    if (ts_node_is_null(nType)) {
        // todo handle deconstruction syntax
        return m_stmtFact.mk_unknown();
    }
    self->m_semContext.enter_scope();

    std::string name        = util::extract_text_str(hLeft, self->src_str());
    const ExprMapper mRight = m_mapManager.get_expr_mapper(nRight);
    const StmtMapper mBody  = m_mapManager.get_stmt_mapper(nBody);
    const TypeMapper th     = m_mapManager.get_type_mapper(nType);
    Type* type              = th(&self->m_typeTrs, nType);
    LocalVarDefStmt* left   = m_stmtFact.mk_local_var_def(std::move(name), type, nullptr);
    self->m_semContext.reg_local_var(left);
    Expr* right = mRight(self, nRight);
    Stmt* body  = mBody(self, nBody);
    self->m_semContext.leave_scope();
    return m_stmtFact.mk_for_each(left, right, body);
}

Stmt* SrcCodeTransformer::visit_if(SrcCodeTransformer* self, const TSNode& node) {
    static constexpr std::string_view falseSw = "alternative";

    std::vector<TSNode> nIfs;
    nIfs.push_back(node);
    TSNode nCurrent    = util::child_by_field_name(node, falseSw);
    const TSSymbol sIf = ts_node_symbol(node);
    TSSymbol sCurrent  = ts_node_is_null(nCurrent) ? 0 : ts_node_symbol(nCurrent);
    while (sCurrent == sIf) {
        nIfs.push_back(nCurrent);
        nCurrent = util::child_by_field_name(nCurrent, falseSw);
        if (ts_node_is_null(nCurrent))
            break;

        sCurrent = ts_node_symbol(nCurrent);
    }

    // handling of else in last node
    const TSNode nElse = util::child_by_field_name(nIfs.back(), falseSw);

    Stmt* currentElse  = nullptr;
    if (! ts_node_is_null(nElse)) {
        const StmtMapper mElse = m_mapManager.get_stmt_mapper(nElse);
        currentElse            = mElse(self, nElse);
    }

    while (! nIfs.empty()) {
        const TSNode ifNode = nIfs.back();
        nIfs.pop_back();
        const TSNode nTrue     = util::child_by_field_name(ifNode, "consequence");
        const TSNode nCond     = util::child_by_field_name(ifNode, "condition");
        const StmtMapper mTrue = m_mapManager.get_stmt_mapper(nTrue);
        const ExprMapper mCond = m_mapManager.get_expr_mapper(nCond);

        Stmt* trueStmt         = mTrue(self, nTrue);
        Expr* condExpr         = mCond(self, nCond);
        IfStmt* ifStmt         = m_stmtFact.mk_if(condExpr, trueStmt, currentElse);
        currentElse            = ifStmt;
    }

    return currentElse;
}

Stmt* SrcCodeTransformer::visit_try(SrcCodeTransformer* self, const TSNode& node) {
    if (ts_node_child_count(node) < 2)
        return m_stmtFact.mk_unknown();

    const TSNode nBody     = util::child_by_field_name(node, "body");
    const StmtMapper mBody = m_mapManager.get_stmt_mapper(nBody);

    Stmt* finally          = nullptr;
    std::vector<CatchStmt*> catchStmts;

    auto process = [&](const TSNode& current) -> void {
        if (ts_node_eq(current, nBody))
            return;

        const StmtMapper mCurrent = m_mapManager.get_stmt_mapper(current);
        Stmt* currentStmt         = mCurrent(self, current);
        if (is<CompoundStmt>(currentStmt))
            finally = currentStmt;
        else if (auto* catchStmt = as<CatchStmt>(currentStmt))
            catchStmts.push_back(catchStmt);
    };

    util::for_each_child_node(node, process);

    self->m_semContext.leave_scope();

    return m_stmtFact.mk_try(mBody(self, nBody), finally, std::move(catchStmts));
}

Stmt* SrcCodeTransformer::visit_catch(SrcCodeTransformer* self, const TSNode& node) {
    self->m_semContext.enter_scope();

    LocalVarDefStmt* catchVar = nullptr;
    Stmt* body                = nullptr;
    auto process              = [&](const TSNode& n_current) -> void {
        const StmtMapper mCurrent = m_mapManager.get_stmt_mapper(n_current);
        Stmt* currentStmt         = mCurrent(self, n_current);
        if (const auto var = as<LocalVarDefStmt>(currentStmt)) {
            catchVar = var;
            self->m_semContext.reg_local_var(catchVar);
        }
        else if (is<CompoundStmt>(currentStmt)) {
            body = currentStmt;
        }
    };
    util::for_each_child_node(node, process);

    self->m_semContext.leave_scope();
    return m_stmtFact.mk_catch(catchVar, body);
}

Stmt* SrcCodeTransformer::visit_finally(SrcCodeTransformer* self, const TSNode& node) {
    const TSNode nBody = ts_node_named_child(node, 0);
    return m_mapManager.get_stmt_mapper(nBody)(self, nBody);
}

Stmt* SrcCodeTransformer::visit_catch_decl(SrcCodeTransformer* self, const TSNode& node) {
    const TSNode nType  = util::child_by_field_name(node, "type");
    const TSNode nName  = util::child_by_field_name(node, "name");
    const TypeMapper tm = m_mapManager.get_type_mapper(nType);
    Type* type          = tm(&self->m_typeTrs, nType);
    std::string name
        = ts_node_is_null(nName) ? std::string{} : util::extract_text_str(nName, self->src_str());
    return m_stmtFact.mk_local_var_def(std::move(name), type, nullptr);
}

Stmt* SrcCodeTransformer::visit_switch(SrcCodeTransformer* self, const TSNode& node) {
    const TSNode nValue           = util::child_by_field_name(node, "value");
    const TSNode nSwitchBody      = util::child_by_field_name(node, "body");
    const ExprMapper mValue       = m_mapManager.get_expr_mapper(nValue);
    Expr* value                   = mValue(self, nValue);

    std::vector<Stmt*> switchBody = {};
    auto processCase              = [self, &switchBody](const TSNode& nCase) -> void {
        TSTreeCursor cursor = ts_tree_cursor_new(nCase);
        if (! ts_tree_cursor_goto_first_child(&cursor)) {
            ts_tree_cursor_delete(&cursor);
            return;
        }

        Expr* pattern = nullptr;
        TSNode nCurrent;
        do {
            nCurrent = ts_tree_cursor_current_node(&cursor);
            if (std::strcmp(ts_node_type(nCurrent), ":") == 0)
                break;
            if (! ts_node_is_named(nCurrent))
                continue;

            // todo handle more complex patterns
            const ExprMapper mParrent = m_mapManager.get_expr_mapper(nCurrent);
            pattern                   = mParrent(self, nCurrent);
        }
        while (ts_tree_cursor_goto_next_sibling(&cursor));

        if (pattern)
            switchBody.push_back(m_stmtFact.mk_case(pattern));
        else
            switchBody.push_back(m_stmtFact.mk_default_case());

        while (ts_tree_cursor_goto_next_sibling(&cursor)) {
            nCurrent = ts_tree_cursor_current_node(&cursor);
            if (! ts_node_is_named(nCurrent))
                continue;

            const StmtMapper mStmt = m_mapManager.get_stmt_mapper(nCurrent);
            Stmt* stmt             = mStmt(self, nCurrent);
            switchBody.push_back(stmt);
        }

        ts_tree_cursor_delete(&cursor);
    };

    auto process = [&processCase](const TSNode& nCurrent) -> void { processCase(nCurrent); };

    util::for_each_child_node(nSwitchBody, process);
    SwitchStmt* stmt = m_stmtFact.mk_switch(value, m_stmtFact.mk_compound(std::move(switchBody)));
    return stmt;
}

Stmt* SrcCodeTransformer::visit_expr_stmt(SrcCodeTransformer* self, const TSNode& node) {
    const TSNode nExpr     = ts_node_child(node, 0);
    const ExprMapper mExpr = m_mapManager.get_expr_mapper(nExpr);
    return m_stmtFact.mk_expr(mExpr(self, nExpr));
}

Stmt* SrcCodeTransformer::visit_continue(
    [[maybe_unused]] SrcCodeTransformer* self,
    [[maybe_unused]] const TSNode& node
) {
    return m_stmtFact.mk_continue();
}

Stmt* SrcCodeTransformer::visit_break(
    [[maybe_unused]] SrcCodeTransformer* self,
    [[maybe_unused]] const TSNode& node
) {
    return m_stmtFact.mk_break();
}

Stmt* SrcCodeTransformer::visit_return(SrcCodeTransformer* self, const TSNode& node) {
    Expr* expr = nullptr;
    if (ts_node_named_child_count(node) > 0) {
        const TSNode nExpr     = ts_node_named_child(node, 0);
        const ExprMapper mExpr = m_mapManager.get_expr_mapper(nExpr);
        expr                   = mExpr(self, nExpr);
    }
    return m_stmtFact.mk_return(expr);
}

Stmt* SrcCodeTransformer::visit_throw(SrcCodeTransformer* self, const TSNode& node) {
    Expr* expr = nullptr;
    if (ts_node_named_child_count(node) > 0) {
        const TSNode nExpr     = ts_node_named_child(node, 0);
        const ExprMapper mExpr = m_mapManager.get_expr_mapper(nExpr);
        expr                   = mExpr(self, nExpr);
    }
    return m_stmtFact.mk_throw(expr);
}

} // namespace astfri::csharp
