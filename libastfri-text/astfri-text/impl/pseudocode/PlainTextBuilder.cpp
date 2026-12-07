#include <astfri-text/impl/pseudocode/PseudocodeObjects.hpp>

using namespace astfri::text;

#pragma region 3.1 GENERAL
// 3.1 GENERAL

void PlainTextBuilder::write_unknown_type()
{
    write(m_config.unknownTypeWord);
}

void PlainTextBuilder::write_unknown_expr()
{
    write(m_config.unknownExprWord);
}

void PlainTextBuilder::write_unknown_stmt()
{
    write(m_config.unknownStmtWord);
}
#pragma endregion

#pragma region 3.2 SYMBOLS
// 3.2 SYMBOLS
// 3.2.1 OPERATORS

void PlainTextBuilder::write_operator(std::string_view op)
{
    write(op);
}

void PlainTextBuilder::write_left_bracket(std::string_view br)
{
    write(br);
}

void PlainTextBuilder::write_right_bracket(std::string_view br)
{
    write(br);
}

void PlainTextBuilder::write_pointer_operator()
{
    write(m_config.pointerWord);
}

void PlainTextBuilder::write_assign_operator()
{
    write(m_config.assignWord);
}

void PlainTextBuilder::write_modulo_operator()
{
    write(m_config.moduloWord);
}

void PlainTextBuilder::write_address_operator()
{
    write(m_config.addressWord);
}

void PlainTextBuilder::write_deref_operator()
{
    write(m_config.derefWord);
}

// 3.2.2 SEPARATORS

void PlainTextBuilder::write_separator(std::string_view sep)
{
    write(sep);
}

void PlainTextBuilder::write_semicolon_separator()
{
    write(m_config.semicolonWord);
}
#pragma endregion

#pragma region 3.3 VALUES
// 3.3 VALUES

void PlainTextBuilder::write_bool_val(bool const& val)
{
    if (val)
    {
        write(m_config.trueWord);
    }
    else
    {
        write(m_config.falseWord);
    }
}

void PlainTextBuilder::write_null_val()
{
    write(m_config.nullWord);
}

void PlainTextBuilder::write_int_val(int const& val)
{
    write(std::to_string(val));
}

void PlainTextBuilder::write_float_val(float const& val)
{
    write(std::to_string(val));
}

void PlainTextBuilder::write_char_val(char const& val)
{
    write(std::to_string(val));
}

void PlainTextBuilder::write_string_val(std::string_view val)
{
    write(val);
}
#pragma endregion

#pragma region 3.4 REFERENCE_NAMES
// 3.4 REFERENCE_NAMES

void PlainTextBuilder::write_template_name(std::string_view name)
{
    write(name);
}

void PlainTextBuilder::write_class_name(std::string_view name)
{
    write(name);
}

void PlainTextBuilder::write_interface_name(std::string_view name)
{
    write(name);
}

void PlainTextBuilder::write_method_name(std::string_view name)
{
    write(name);
}

void PlainTextBuilder::write_function_name(std::string_view name)
{
    write(name);
}

void PlainTextBuilder::write_global_var_name(std::string_view name)
{
    write(name);
}

void PlainTextBuilder::write_member_var_name(std::string_view name)
{
    write(name);
}

void PlainTextBuilder::write_local_var_name(std::string_view name)
{
    write(name);
}

void PlainTextBuilder::write_param_var_name(std::string_view name)
{
    write(name);
}
#pragma endregion

#pragma region 3.5 SYSTEM_EXPRESSIONS
// 3.5 SYSTEM_EXPRESSIONS
// 3.5.1 ACCESS_MODIFIERS

void PlainTextBuilder::write_public_word()
{
    write(m_config.publicWord);
}

void PlainTextBuilder::write_protected_word()
{
    write(m_config.protectedWord);
}

void PlainTextBuilder::write_private_word()
{
    write(m_config.privateWord);
}

void PlainTextBuilder::write_internal_word()
{
    write(m_config.internalWord);
}

void PlainTextBuilder::write_attributes_word()
{
    write(m_config.attributesWord);
}

void PlainTextBuilder::write_constructors_word()
{
    write(m_config.constructorsWord);
}

void PlainTextBuilder::write_destructors_word()
{
    write(m_config.destructorsWord);
}

void PlainTextBuilder::write_methods_word()
{
    write(m_config.methodsWord);
}

// 3.5.2 DATA_TYPES

void PlainTextBuilder::write_dynamic_type_word()
{
    write(m_config.dynamicTypeWord);
}

void PlainTextBuilder::write_int_type_word()
{
    write(m_config.intTypeWord);
}

void PlainTextBuilder::write_float_type_word()
{
    write(m_config.floatTypeWord);
}

void PlainTextBuilder::write_char_type_word()
{
    write(m_config.charTypeWord);
}

void PlainTextBuilder::write_bool_type_word()
{
    write(m_config.boolTypeWord);
}

void PlainTextBuilder::write_void_type_word()
{
    write(m_config.voidTypeWord);
}

void PlainTextBuilder::write_system_type(std::string_view name)
{
    write(name);
}

// 3.5.3 OBJECTS

void PlainTextBuilder::write_scope_word()
{
    write(m_config.scopeWord);
}

void PlainTextBuilder::write_template_word()
{
    write(m_config.templateWord);
}

void PlainTextBuilder::write_class_word()
{
    write(m_config.classWord);
}

void PlainTextBuilder::write_interface_word()
{
    write(m_config.interfaceWord);
}

void PlainTextBuilder::write_implement_word()
{
    write(m_config.implementWord);
}

void PlainTextBuilder::write_extend_word()
{
    write(m_config.extendWord);
}

void PlainTextBuilder::write_virtual_word()
{
    write(m_config.virtualWord);
}

void PlainTextBuilder::write_abstract_word()
{
    write(m_config.abstractWord);
}

void PlainTextBuilder::write_static_word()
{
    write(m_config.staticWord);
}

void PlainTextBuilder::write_override_word()
{
    write(m_config.overrideWord);
}

void PlainTextBuilder::write_this_word()
{
    write(m_config.thisWord);
}

// 3.5.4 CONDITIONS

void PlainTextBuilder::write_if_word()
{
    write(m_config.ifWord);
}

void PlainTextBuilder::write_elseif_word()
{
    write(m_config.elseifWord);
}

void PlainTextBuilder::write_else_word()
{
    write(m_config.elseWord);
}

void PlainTextBuilder::write_switch_word()
{
    write(m_config.switchWord);
}

void PlainTextBuilder::write_case_word()
{
    write(m_config.caseWord);
}

void PlainTextBuilder::write_default_word()
{
    write(m_config.defaultWord);
}

// 3.5.5 LOOPS

void PlainTextBuilder::write_do_word()
{
    write(m_config.doWord);
}

void PlainTextBuilder::write_while_word()
{
    write(m_config.whileWord);
}

void PlainTextBuilder::write_for_word()
{
    write(m_config.forWord);
}

void PlainTextBuilder::write_foreach_word()
{
    write(m_config.foreachWord);
}

// 3.5.6 OTHER

void PlainTextBuilder::write_return_word()
{
    write(m_config.returnWord);
}

void PlainTextBuilder::write_continue_word()
{
    write(m_config.continueWord);
}

void PlainTextBuilder::write_break_word()
{
    write(m_config.breakWord);
}

void PlainTextBuilder::write_try_word()
{
    write(m_config.tryWord);
}

void PlainTextBuilder::write_catch_word()
{
    write(m_config.catchWord);
}

void PlainTextBuilder::write_finally_word()
{
    write(m_config.finallyWord);
}

void PlainTextBuilder::write_throw_word()
{
    write(m_config.throwWord);
}

void PlainTextBuilder::write_new_word()
{
    write(m_config.newWord);
}

void PlainTextBuilder::write_delete_word()
{
    write(m_config.deleteWord);
}
#pragma endregion

#pragma region 3.6 SUPPORT_EXPRESSIONS
// 3.6 SUPPORT_EXPRESSIONS

void PlainTextBuilder::write_constructor_word()
{
    write(m_config.constructorWord);
}

void PlainTextBuilder::write_destructor_word()
{
    write(m_config.destructorWord);
}

void PlainTextBuilder::write_method_word()
{
    write(m_config.methodWord);
}

void PlainTextBuilder::write_function_word()
{
    write(m_config.functionWord);
}

void PlainTextBuilder::write_lambda_word()
{
    write(m_config.lambdaWord);
}

void PlainTextBuilder::write_call_word()
{
    write(m_config.callWord);
}

void PlainTextBuilder::write_define_word()
{
    write(m_config.defineWord);
}

void PlainTextBuilder::write_returns_word()
{
    write(m_config.returnsWord);
}

void PlainTextBuilder::write_repeat_word()
{
    write(m_config.repeatWord);
}
#pragma endregion