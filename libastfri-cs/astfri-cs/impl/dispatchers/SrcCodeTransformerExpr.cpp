#include <astfri/Astfri.hpp>

#include <astfri-cs/impl/CSFwd.hpp>
#include <astfri-cs/impl/data/AccessType.hpp>
#include <astfri-cs/impl/data/Identifiers.hpp>
#include <astfri-cs/impl/dispatchers/SrcCodeTransformer.hpp>
#include <astfri-cs/impl/registries/Maps.hpp>
#include <astfri-cs/impl/util/Common.hpp>
#include <astfri-cs/impl/util/TSUtil.hpp>
#include <astfri-cs/impl/util/Utils.hpp>

#include <tree_sitter/api.h>

#include <charconv>
#include <iostream>
#include <stdexcept>
#include <string>

namespace astfri::csharp {

Expr* SrcCodeTransformer::visit_int_lit(SrcCodeTransformer* self, const TSNode& node) {
    std::string rawStr = util::extract_text_str(node, self->src_str());
    std::erase(rawStr, '_');

    const size_t len = rawStr.length();
    const std::string_view prefix(rawStr.data(), std::min<size_t>(2, len));

    std::string_view sv = rawStr;
    int base            = 10;
    if (prefix == "0x")
        base = 16;
    else if (prefix == "0b")
        base = 2;

    if (base != 10)
        sv.remove_prefix(2);

    const util::IntSuffix suffixType
        = util::get_suffix_type(sv.substr(len >= 2 ? len - 2 : 0, std::min<size_t>(2, len)));

    switch (suffixType) {
    case util::IntSuffix::U:
    case util::IntSuffix::L: {
        sv.remove_suffix(1);
        break;
    }
    case util::IntSuffix::UL: {
        sv.remove_suffix(2);
        break;
    }
    default:
        break;
    }

    int val         = 0;
    auto [ptr, err] = std::from_chars(sv.data(), sv.data() + rawStr.size(), val, base);
    if (err != std::error_code{})
        return m_exprFact.mk_unknown();

    if (suffixType == util::IntSuffix::None || suffixType == util::IntSuffix::U) {
        // todo add handeling of unsigned integers
        return m_exprFact.mk_int_literal(val);
    }

    // todo handeling of long and unsigned long
    // throw std::logic_error("This integer type is not implemented");
    return m_exprFact.mk_unknown();
}

Expr* SrcCodeTransformer::visit_float_lit(SrcCodeTransformer* self, const TSNode& node) {
    std::string rawStr = util::extract_text_str(node, self->src_str());
    const char suffix  = static_cast<char>(std::tolower(rawStr[rawStr.length() - 1]));

    std::erase(rawStr, '_');
    const bool doubleSuffix = suffix == 'd';
    if (! std::isalpha(suffix) || doubleSuffix) {
        if (doubleSuffix)
            rawStr.pop_back();

        // todo handle double
        // throw std::logic_error(
        //     "Handling of double floating point numbers is not implemented"
        // );
        return m_exprFact.mk_unknown();
    }

    rawStr.pop_back();
    switch (suffix) {
    case 'f':
        return m_exprFact.mk_float_literal(std::stof(rawStr));
    case 'm':
        // decimal - 128-bit precision integer - uses base 10, not base 2
        // todo handle decimal
        // throw std::logic_error("Handling of Decimal literal not
        // implemented");
        return m_exprFact.mk_unknown();
    default:
        // throw std::logic_error(
        //     "Suffix \"" + std::to_string(suffix) + "\" Not Implemented"
        // );
        return m_exprFact.mk_unknown();
    }
}

Expr* SrcCodeTransformer::visit_bool_lit(SrcCodeTransformer* self, const TSNode& node) {
    const std::string_view boolStr = util::extract_text(node, self->src_str());
    return m_exprFact.mk_bool_literal(boolStr == "true");
}

Expr* SrcCodeTransformer::visit_char_lit(SrcCodeTransformer* self, const TSNode& node) {
    const TSNode nChar             = ts_node_named_child(node, 0);
    const std::string_view charStr = util::extract_text(nChar, self->src_str());
    if (charStr.length() > 1) {
        // todo handle 16-bit unicode characters
        // throw std::logic_error("Unicode characters not implemented");
        return m_exprFact.mk_unknown();
    }
    return m_exprFact.mk_char_literal(charStr[0]);
}

Expr* SrcCodeTransformer::visit_str_lit(SrcCodeTransformer* self, const TSNode& node) {
    std::string str{};
    if (ts_node_child_count(node) >= 3) {
        const TSNode nStr = ts_node_named_child(node, 0);
        str               = util::extract_text(nStr, self->src_str());
    }
    return m_exprFact.mk_string_literal(str);
}

Expr* SrcCodeTransformer::visit_null_lit(
    [[maybe_unused]] SrcCodeTransformer* self,
    [[maybe_unused]] const TSNode& node
) {
    return m_exprFact.mk_null_literal();
}

Expr* SrcCodeTransformer::visit_this_expr(
    [[maybe_unused]] SrcCodeTransformer* self,
    [[maybe_unused]] const TSNode& node
) {
    return m_exprFact.mk_this();
}

Expr* SrcCodeTransformer::visit_base_expr(
    [[maybe_unused]] SrcCodeTransformer* self,
    [[maybe_unused]] const TSNode& node
) {
    return m_exprFact.mk_base();
}

Expr* SrcCodeTransformer::visit_verbatim_str_lit(SrcCodeTransformer* self, const TSNode& node) {
    const std::string_view verbStr = util::extract_text(node, self->src_str());
    return m_exprFact.mk_string_literal(
        util::escape_string(verbStr.substr(2, verbStr.size() - 3), true)
    );
}

Expr* SrcCodeTransformer::visit_raw_str_lit(SrcCodeTransformer* self, const TSNode& node) {
    const TSNode nContent          = ts_node_named_child(node, 1);
    const std::string_view content = util::extract_text(nContent, self->src_str());
    return m_exprFact.mk_string_literal(util::escape_string(content, false));
}

Expr* SrcCodeTransformer::visit_interpolated_str_lit(
    [[maybe_unused]] SrcCodeTransformer* self,
    [[maybe_unused]] const TSNode& node
) {
    // throw std::logic_error("Interpolated string literal not implemented");
    return m_exprFact.mk_unknown();
}

Expr* SrcCodeTransformer::visit_identifier(SrcCodeTransformer* self, const TSNode& node) {
    const std::string_view name = util::extract_text(node, self->src_str());
    Stmt* defStmt               = self->m_semContext.find_var(name, access::None{});
    if (! defStmt)
        return m_exprFact.mk_unknown();

    switch (defStmt->type()) {
    case ASTNodeType::MemberVarDefStmt: {
        const auto* membVar = as<MemberVarDefStmt>(defStmt);
        if (membVar->staticity == Staticity::NonStatic)
            return m_exprFact.mk_member_var_ref(m_exprFact.mk_this(), std::string(name));

        if (const auto currentType = self->m_semContext.current_type())
            return m_exprFact.mk_member_var_ref(
                m_exprFact.mk_class_ref(currentType->m_type->name),
                std::string(name)
            );
        return m_exprFact.mk_unknown();
    }
    case ASTNodeType::ParamVarDefStmt:
        return m_exprFact.mk_param_var_ref(std::string(name));
    case ASTNodeType::LocalVarDefStmt:
        return m_exprFact.mk_local_var_ref(std::string(name));
    default:
        return m_exprFact.mk_unknown();
    }
}

Expr* SrcCodeTransformer::visit_memb_access(SrcCodeTransformer* self, const TSNode& node) {
    const TSNode nLeft          = util::child_by_field_name(node, "expression");
    const TSNode nRight         = util::child_by_field_name(node, "name");
    const ExprMapper mLeft      = m_mapManager.get_expr_mapper(nLeft);
    const std::string_view name = util::extract_text(nRight, self->src_str());
    Expr* left                  = mLeft(self, nLeft);

    access::Qualifier qualif;

    switch (left->type()) {
    case ASTNodeType::BaseExpr:
        qualif = access::Base{};
        break;
    case ASTNodeType::ThisExpr:
        qualif = access::Instance{};
        break;
    // case ASTNodeType::ClassRefExpr:
    //     qualif = access::Static{};
    //     break;
    case ASTNodeType::UnknownExpr:
        return left;
    default:
        break;
    }

    // todo for future use
    if ([[maybe_unused]] const auto varDef = self->m_semContext.find_var(name, qualif)) {
        return m_exprFact.mk_member_var_ref(left, std::string(name));
    }
    // todo generic member access
    return m_exprFact.mk_unknown();
}

Expr* SrcCodeTransformer::visit_invoc(SrcCodeTransformer* self, const TSNode& node) {
    const TSNode nFunc         = util::child_by_field_name(node, "function");
    const TSNode nArgList      = util::child_by_field_name(node, "arguments");
    std::vector<Expr*> argList = self->visit_arg_list(nArgList);
    switch (m_mapManager.get_node_type(nFunc)) {
    // if it doesn't have a left side - it is not a member access node in tree sitter
    case NodeType::Identifier: {
        const std::string_view name = util::extract_text(nFunc, self->src_str());
        InvocationId id{
            .m_name       = name,
            .m_paramCount = argList.size(),
        };
        const InvocationType invocType
            = self->m_semContext.find_invoc_type(std::move(id), access::None{});

        // name = util::extract_text(n_func, self->src_str());
        switch (invocType) {
        case InvocationType::LocalFunc:
            return m_exprFact.mk_function_call(std::string(name), std::move(argList));
        case InvocationType::Delegate: {
            const ExprMapper mLeft = m_mapManager.get_expr_mapper(nFunc);
            Expr* left             = mLeft(self, nFunc);
            return m_exprFact.mk_lambda_call(left, std::move(argList));
        }
        case InvocationType::Method:
            return m_exprFact
                .mk_method_call(m_exprFact.mk_this(), std::string(name), std::move(argList));
        case InvocationType::StaticMethod: {
            const auto current = self->m_semContext.current_type();
            // todo add static method call handling
            return m_exprFact.mk_method_call(
                m_exprFact.mk_class_ref(current->m_type->name),
                std::string(name),
                std::move(argList)
            );
        }
        default:
            return m_exprFact.mk_unknown();
        }
    }
    // accessing a member of some variable - also includes `this`
    case NodeType::MemberAccess: {
        const TSNode nName          = util::child_by_field_name(nFunc, "name");
        const TSNode nLeft          = util::child_by_field_name(nFunc, "expression");
        const ExprMapper mLeft      = m_mapManager.get_expr_mapper(nLeft);
        Expr* left                  = mLeft(self, nLeft);
        const std::string_view name = util::extract_text(nName, self->src_str());
        // it's a member of an instance - method or delegate type attribute
        access::Qualifier qualif;
        switch (left->type()) {
        case ASTNodeType::BaseExpr:
            qualif = access::Base{};
            break;
        case ASTNodeType::ThisExpr:
            qualif = access::Instance{};
            break;
        // case ASTNodeType::ClassRefExpr:
        //     qualif = access::Static{};
        //     break;
        // todo accessing of static members left side is a Usertype Reference
        default:
            return m_exprFact.mk_unknown();
        }

        InvocationId id{
            .m_name       = name,
            .m_paramCount = argList.size(),
        };

        switch (self->m_semContext.find_invoc_type(std::move(id), qualif)) {
        case InvocationType::Delegate:
            return m_exprFact.mk_lambda_call(
                m_exprFact.mk_member_var_ref(left, std::string(name)),
                std::move(argList)
            );
        case InvocationType::Method:
            return m_exprFact.mk_method_call(left, std::string(name), std::move(argList));
        default:
            // todo placeholder
            return m_exprFact.mk_unknown();
        }
    }
    default:
        TSNode nLambda;
        TSNode nDelegate;
        // left side is an anonymous lambda
        if (util::is_anonymous_lambda(nFunc, &nLambda, &nDelegate)) {
            // todo add lambda parsing
            return m_exprFact.mk_lambda_call(m_exprFact.mk_unknown(), std::move(argList));
        }
        return m_exprFact.mk_unknown();
    }
}

Expr* SrcCodeTransformer::visit_prefix_unary_opr(SrcCodeTransformer* self, const TSNode& node) {
    const TSNode nOp    = ts_node_child(node, 0);
    const TSNode nRight = ts_node_child(node, 1);
    // std::erase_if(op, isspace);

    const auto res = m_mapManager.get_prefix_unary_op(nOp);
    if (! res)
        // throw std::runtime_error("Operation \"" + op + "\" is not
        // implemented");
        return m_exprFact.mk_unknown();

    const UnaryOpType opType = *res;
    const ExprMapper mRight  = m_mapManager.get_expr_mapper(nRight);
    Expr* right              = mRight(self, nRight);
    return m_exprFact.mk_unary_op(opType, right);
}

Expr* SrcCodeTransformer::visit_postfix_unary_opr(SrcCodeTransformer* self, const TSNode& node) {
    const TSNode nLeft     = ts_node_child(node, 0);
    const ExprMapper mLeft = m_mapManager.get_expr_mapper(nLeft);
    Expr* left             = mLeft(self, nLeft);

    switch (m_mapManager.get_node_type(ts_node_child(node, 1))) {
    case NodeType::IncrementOp:
        return m_exprFact.mk_unary_op(UnaryOpType::PostIncrement, left);
    case NodeType::DecrementOp:
        return m_exprFact.mk_unary_op(UnaryOpType::PostDecrement, left);
    // not a logical not operator, but a null-forgiving operator
    // which is represented with exclamation mark same as logical not operator
    case NodeType::LogicalNotOp:
        return left;
    default:
        return m_exprFact.mk_unknown();
    }
}

Expr* SrcCodeTransformer::visit_ref_expr(SrcCodeTransformer* self, const TSNode& node) {
    const TSNode nExpr = ts_node_named_child(node, 0);
    Expr* expr         = m_mapManager.get_expr_mapper(nExpr)(self, nExpr);
    return m_exprFact.mk_unary_op(UnaryOpType::AddressOf, expr);
}

Expr* SrcCodeTransformer::visit_binary_opr(SrcCodeTransformer* self, const TSNode& node) {
    const TSNode nLeft      = ts_node_child(node, 0);
    const TSNode nOp        = ts_node_child(node, 1);
    const TSNode nRight     = ts_node_child(node, 2);
    const ExprMapper mLeft  = m_mapManager.get_expr_mapper(nLeft);
    const ExprMapper mRight = m_mapManager.get_expr_mapper(nRight);

    if (const auto opOpt = m_mapManager.get_bin_op(nOp))
        return m_exprFact.mk_bin_on(mLeft(self, nLeft), *opOpt, mRight(self, nRight));

    const std::string_view op = util::extract_text(nOp, self->src_str());
    // `a ?? b` same as `a != null ? a : b`
    Expr* left      = mLeft(self, nLeft);
    BinOpExpr* cond = m_exprFact.mk_bin_on(left, BinOpType::NotEqual, m_exprFact.mk_null_literal());
    IfExpr* ternary = m_exprFact.mk_if(cond, left, mRight(self, nRight));
    if (op == "\?\?") {
        return ternary;
    }
    if (op == "\?\?=") {
        // `a ??= b` is the same as `a = a ?? b` which is the same as `a = a
        // != null ? a : b`
        return m_exprFact.mk_bin_on(left, BinOpType::Assign, ternary);
    }

    // throw std::runtime_error("Operation \"" + op + "\" is not
    // implemented");
    return m_exprFact.mk_unknown();
}

Expr* SrcCodeTransformer::visit_ternary_expr(SrcCodeTransformer* self, const TSNode& node) {
    const TSNode nCode      = ts_node_named_child(node, 0);
    const TSNode nTrue      = ts_node_named_child(node, 1);
    const TSNode nFalse     = ts_node_named_child(node, 2);

    const ExprMapper mCond  = m_mapManager.get_expr_mapper(nCode);
    const ExprMapper mtrue  = m_mapManager.get_expr_mapper(nTrue);
    const ExprMapper mfalse = m_mapManager.get_expr_mapper(nFalse);

    return m_exprFact.mk_if(mCond(self, nCode), mtrue(self, nTrue), mfalse(self, nFalse));
}

Expr* SrcCodeTransformer::visit_parenthesized_expr(SrcCodeTransformer* self, const TSNode& node) {
    const TSNode nExpr     = ts_node_named_child(node, 0);
    const ExprMapper mExpr = m_mapManager.get_expr_mapper(nExpr);
    return m_exprFact.mk_bracket(mExpr(self, nExpr));
}

Expr* SrcCodeTransformer::visit_const_pattern(SrcCodeTransformer* self, const TSNode& node) {
    const TSNode nInside = ts_node_child(node, 0);
    return m_mapManager.get_expr_mapper(nInside)(self, nInside);
}

} // namespace astfri::csharp