#include <astfri-text/impl/pseudocode/PseudocodeObjects.hpp>

using namespace astfri::text;

void PseudocodeVisitor::visit(const IntLiteralExpr& expr)
{
    m_builder.write_int_val(expr.val);
}

void PseudocodeVisitor::visit(const FloatLiteralExpr& expr)
{
    m_builder.write_float_val(expr.val);
}

void PseudocodeVisitor::visit(const CharLiteralExpr& expr)
{
    m_builder.write_char_val(expr.val);
}

void PseudocodeVisitor::visit(const StringLiteralExpr& expr)
{
    m_builder.write_string_val(expr.val);
}

void PseudocodeVisitor::visit(const BoolLiteralExpr& expr)
{
    m_builder.write_bool_val(expr.val);
}

void PseudocodeVisitor::visit(const NullLiteralExpr& /*expr*/)
{
    m_builder.write_null_val();
}

void PseudocodeVisitor::visit(const IfExpr& expr)
{
    m_builder.write_if_word();
    visit_condition(expr.cond);
    m_builder.write_space();
    m_builder.write_separator("?");
    m_builder.write_new_line();
    m_builder.increase_indentation();
    expr.iftrue->accept(*this);
    m_builder.write_space();
    m_builder.write_separator(":");
    m_builder.write_new_line();
    expr.iffalse->accept(*this);
    m_builder.decrease_indentation();
}

void PseudocodeVisitor::visit(const BinOpExpr& expr)
{
    expr.left->accept(*this);
    m_builder.write_space();
    switch (expr.op)
    {
        case BinOpType::UNINITIALIZED:
            m_builder.write_operator("?");
            break;
        case BinOpType::Assign:
            m_builder.write_assign_operator();
            break;
        case BinOpType::Add:
            m_builder.write_operator("+");
            break;
        case BinOpType::Subtract:
            m_builder.write_operator("-");
            break;
        case BinOpType::Multiply:
            m_builder.write_operator("*");
            break;
        case BinOpType::Divide:
            m_builder.write_operator("/");
            break;
        case BinOpType::FloorDivide:
            m_builder.write_operator("div");
            break;
        case BinOpType::Modulo:
            m_builder.write_modulo_operator();
            break;
        case BinOpType::Exponentiation:
            m_builder.write_operator("**");
            break;
        case BinOpType::Equal:
            m_builder.write_operator("==");
            break;
        case BinOpType::NotEqual:
            m_builder.write_operator("!=");
            break;
        case BinOpType::Less:
            m_builder.write_operator("<");
            break;
        case BinOpType::LessEqual:
            m_builder.write_operator("<=");
            break;
        case BinOpType::Greater:
            m_builder.write_operator(">");
            break;
        case BinOpType::GreaterEqual:
            m_builder.write_operator(">=");
            break;
        case BinOpType::LogicalAnd:
            m_builder.write_operator("&&");
            break;
        case BinOpType::LogicalOr:
            m_builder.write_operator("||");
            break;
        case BinOpType::BitShiftRight:
            m_builder.write_operator(">>");
            break;
        case BinOpType::BitShiftRightUnsigned:
            m_builder.write_operator(">>>");
            break;
        case BinOpType::BitShiftLeft:
            m_builder.write_operator("<<");
            break;
        case BinOpType::BitAnd:
            m_builder.write_operator("&");
            break;
        case BinOpType::BitOr:
            m_builder.write_operator("|");
            break;
        case BinOpType::BitXor:
            m_builder.write_operator("^");
            break;
        case BinOpType::Comma:
            m_builder.write_separator(",");
            break;
        case BinOpType::AddAssign:
            m_builder.write_operator("+=");
            break;
        case BinOpType::SubtractAssign:
            m_builder.write_operator("-=");
            break;
        case BinOpType::MultiplyAssign:
            m_builder.write_operator("*=");
            break;
        case BinOpType::DivideAssign:
            m_builder.write_operator("/=");
            break;
        case BinOpType::FloorDivideAssign:
            m_builder.write_operator("div=");
            break;
        case BinOpType::ModuloAssign:
            m_builder.write_modulo_operator();
            m_builder.write_operator("=");
            break;
        case BinOpType::ExponentiationAssign:
            m_builder.write_operator("**=");
            break;
        case BinOpType::BitShiftRightAssign:
            m_builder.write_operator(">>=");
            break;
        case BinOpType::BitShiftLeftAssign:
            m_builder.write_operator("<<=");
            break;
        case BinOpType::BitAndAssign:
            m_builder.write_operator("&=");
            break;
        case BinOpType::BitOrAssign:
            m_builder.write_operator("|=");
            break;
        case BinOpType::BitXorAssign:
            m_builder.write_operator("^=");
            break;
    }
    m_builder.write_space();
    expr.right->accept(*this);
}

void PseudocodeVisitor::visit(const UnaryOpExpr& expr)
{
    switch (expr.op)
    {
        case UnaryOpType::UNINITIALIZED:
            m_builder.write_operator("?");
            expr.arg->accept(*this);
            break;
        case UnaryOpType::LogicalNot:
            m_builder.write_operator("!");
            expr.arg->accept(*this);
            break;
        case UnaryOpType::Minus:
            m_builder.write_operator("-");
            expr.arg->accept(*this);
            break;
        case UnaryOpType::Plus:
            expr.arg->accept(*this);
            break;
        case UnaryOpType::Dereference:
            m_builder.write_deref_operator();
            expr.arg->accept(*this);
            break;
        case UnaryOpType::AddressOf:
            m_builder.write_address_operator();
            expr.arg->accept(*this);
            break;
        case UnaryOpType::PreIncrement:
            m_builder.write_operator("++");
            expr.arg->accept(*this);
            break;
        case UnaryOpType::PostIncrement:
            expr.arg->accept(*this);
            m_builder.write_operator("++");
            break;
        case UnaryOpType::PreDecrement:
            m_builder.write_operator("--");
            expr.arg->accept(*this);
            break;
        case UnaryOpType::PostDecrement:
            expr.arg->accept(*this);
            m_builder.write_operator("--");
            break;
        case UnaryOpType::BitFlip:
            m_builder.write_operator("~");
            expr.arg->accept(*this);
            break;
    }
}

void PseudocodeVisitor::visit(const ParamVarRefExpr& expr)
{
    m_builder.write_param_var_name(expr.param);
}

void PseudocodeVisitor::visit(const LocalVarRefExpr& expr)
{
    m_builder.write_local_var_name(expr.var);
}

void PseudocodeVisitor::visit(const MemberVarRefExpr& expr)
{
    if (expr.owner)
    {
        expr.owner->accept(*this);
        m_builder.write_separator(".");
    }
    m_builder.write_member_var_name(expr.member);
}

void PseudocodeVisitor::visit(const GlobalVarRefExpr& expr)
{
    m_builder.write_global_var_name(expr.global);
}

void PseudocodeVisitor::visit(const ClassRefExpr& expr)
{
    m_builder.write_class_name(expr.name);
}

void PseudocodeVisitor::visit(const FunctionCallExpr& expr)
{
    m_builder.write_call_word();
    m_builder.write_function_name(expr.name);
    visit_args(expr.args);
}

void PseudocodeVisitor::visit(const MethodCallExpr& expr)
{
    if (!m_isMethodCall)
    {
        m_isMethodCall = true;
        m_builder.write_call_word();
    }
    if (expr.owner)
    {
        expr.owner->accept(*this);
    }
    else
    {
        m_builder.write_this_word();
    }
    m_builder.write_separator(".");
    m_isMethodCall = false;
    m_builder.write_method_name(expr.name);
    visit_args(expr.args);
}

void PseudocodeVisitor::visit(const LambdaCallExpr& expr)
{
    m_builder.write_call_word();
    expr.lambda->accept(*this);
    visit_args(expr.args);
}

void PseudocodeVisitor::visit(const LambdaExpr& expr)
{
    m_builder.write_lambda_word();
    visit_params(expr.params);
    visit_block(expr.body, m_config.functionBlockBracketNewLine);
}

void PseudocodeVisitor::visit(const ThisExpr& /*expr*/)
{
    m_builder.write_this_word();
}

void PseudocodeVisitor::visit(const BaseExpr& /*expr*/)
{
    m_builder.write("super"); // super / base?
}

void PseudocodeVisitor::visit(const ConstructorCallExpr& expr)
{
    if (!m_isConstructorCall)
    {
        m_builder.write_call_word();
        m_builder.write_constructor_word();
        m_builder.write_space();
    }
    m_isConstructorCall = true;
    expr.type->accept(*this);
    m_isConstructorCall = false;
    visit_args(expr.args);
}

void PseudocodeVisitor::visit(const NewExpr& expr)
{
    m_builder.write_new_word();
    m_isConstructorCall = true;
    expr.init->accept(*this);
    m_isConstructorCall = false;
}

void PseudocodeVisitor::visit(const DeleteExpr& expr)
{
    m_builder.write_delete_word();
    expr.arg->accept(*this);
}

void PseudocodeVisitor::visit(const BracketExpr& expr)
{
    m_builder.write_left_bracket("(");
    expr.expr->accept(*this);
    m_builder.write_right_bracket(")");
}

void PseudocodeVisitor::visit(const NamedParamExpr& /*expr*/)
{
}

void PseudocodeVisitor::visit(const UnknownExpr& /*expr*/)
{
    m_builder.write_unknown_expr();
}