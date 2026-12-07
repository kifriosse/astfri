#include <astfri-text/impl/pseudocode/PseudocodeObjects.hpp>

using namespace astfri::text;

#pragma region 3.1 GENERAL
// 3.1 GENERAL

void HtmlBuilder::write_unknown_type()
{
    use_unknown_phrase_style(m_config.unknownTypeWord);
}

void HtmlBuilder::write_unknown_expr()
{
    use_unknown_phrase_style(m_config.unknownExprWord);
}

void HtmlBuilder::write_unknown_stmt()
{
    use_unknown_phrase_style(m_config.unknownStmtWord);
}
#pragma endregion

#pragma region 3.2 SYMBOLS
// 3.2 SYMBOLS
// 3.2.1 OPERATORS

void HtmlBuilder::write_operator(std::string_view op)
{
    use_operator_style(op);
}

void HtmlBuilder::write_left_bracket(std::string_view br)
{
    if (m_config.shBrColors && m_maximumBracketIndex > 0)
    {
        std::string tmp;
        tmp.append("<span style=\"color:").append(m_config.brColors.at(m_currentBracketIndex));
        tmp.append("\">").append(br).append("</span>");
        ++m_currentBracketIndex;
        if (m_currentBracketIndex == m_maximumBracketIndex)
        {
            m_currentBracketIndex = 0;
        }
        use_operator_style(tmp);
    }
    else
    {
        use_operator_style(br);
    }
}

void HtmlBuilder::write_right_bracket(std::string_view br)
{
    if (m_config.shBrColors && m_maximumBracketIndex > 0)
    {
        if (m_currentBracketIndex == 0)
        {
            m_currentBracketIndex = m_maximumBracketIndex - 1;
        }
        else
        {
            --m_currentBracketIndex;
        }
        std::string tmp;
        tmp.append("<span style=\"color:").append(m_config.brColors.at(m_currentBracketIndex));
        tmp.append("\">").append(br).append("</span>");
        use_operator_style(tmp);
    }
    else
    {
        use_operator_style(br);
    }
}

void HtmlBuilder::write_pointer_operator()
{
    use_operator_style(m_config.pointerWord);
}

void HtmlBuilder::write_assign_operator()
{
    use_operator_style(m_config.assignWord);
}

void HtmlBuilder::write_modulo_operator()
{
    use_operator_style(m_config.moduloWord);
}

void HtmlBuilder::write_address_operator()
{
    use_operator_style(m_config.addressWord);
}

void HtmlBuilder::write_deref_operator()
{
    use_operator_style(m_config.derefWord);
}

// 3.2.2 SEPARATORS

void HtmlBuilder::write_separator(std::string_view sep)
{
    use_separator_style(sep);
}

void HtmlBuilder::write_semicolon_separator()
{
    use_separator_style(m_config.semicolonWord);
}
#pragma endregion

#pragma region 3.3 VALUES
// 3.3 VALUES

void HtmlBuilder::write_bool_val(bool const& val)
{
    if (val)
    {
        use_numeric_value_style(m_config.trueWord);
    }
    else
    {
        use_numeric_value_style(m_config.falseWord);
    }
}

void HtmlBuilder::write_null_val()
{
    use_numeric_value_style(m_config.nullWord);
}

void HtmlBuilder::write_int_val(int const& val)
{
    use_numeric_value_style(std::to_string(val));
}

void HtmlBuilder::write_float_val(float const& val)
{
    use_numeric_value_style(std::to_string(val));
}

void HtmlBuilder::write_char_val(char const& val)
{
    use_string_value_style(std::string(1, val));
}

void HtmlBuilder::write_string_val(std::string_view val)
{
    use_string_value_style(val);
}
#pragma endregion

#pragma region 3.4 REFERENCE_NAMES
// 3.4 REFERENCE_NAMES

void HtmlBuilder::write_template_name(std::string_view name)
{
    std::string s;
    s.append("<span class=\"template-name-style\">").append(name).append("</span>");
    use_ref_name_style(s);
}

void HtmlBuilder::write_class_name(std::string_view name)
{
    std::string s;
    s.append("<span class=\"class-name-style\">").append(name).append("</span>");
    use_ref_name_style(s);
}

void HtmlBuilder::write_interface_name(std::string_view name)
{
    std::string s;
    s.append("<span class=\"interface-name-style\">").append(name).append("</span>");
    use_ref_name_style(s);
}

void HtmlBuilder::write_method_name(std::string_view name)
{
    std::string s;
    s.append("<span class=\"method-name-style\">").append(name).append("</span>");
    use_ref_name_style(s);
}

void HtmlBuilder::write_function_name(std::string_view name)
{
    std::string s;
    s.append("<span class=\"function-name-style\">").append(name).append("</span>");
    use_ref_name_style(s);
}

void HtmlBuilder::write_global_var_name(std::string_view name)
{
    std::string s;
    s.append("<span class=\"global-var-name-style\">").append(name).append("</span>");
    use_var_ref_name_style(s);
}

void HtmlBuilder::write_member_var_name(std::string_view name)
{
    std::string s;
    s.append("<span class=\"member-var-name-style\">").append(name).append("</span>");
    use_var_ref_name_style(s);
}

void HtmlBuilder::write_local_var_name(std::string_view name)
{
    std::string s;
    s.append("<span class=\"local-var-name-style\">").append(name).append("</span>");
    use_var_ref_name_style(s);
}

void HtmlBuilder::write_param_var_name(std::string_view name)
{
    std::string s;
    s.append("<span class=\"param-var-name-style\">").append(name).append("</span>");
    use_var_ref_name_style(s);
}
#pragma endregion

#pragma region 3.5 SYSTEM_EXPRESSIONS
// 3.5 SYSTEM_EXPRESSIONS
// 3.5.1 ACCESS_MODIFIERS

void HtmlBuilder::write_public_word()
{
    use_access_mod_style(m_config.publicWord);
}

void HtmlBuilder::write_protected_word()
{
    use_access_mod_style(m_config.protectedWord);
}

void HtmlBuilder::write_private_word()
{
    use_access_mod_style(m_config.privateWord);
}

void HtmlBuilder::write_internal_word()
{
    use_access_mod_style(m_config.internalWord);
}

void HtmlBuilder::write_attributes_word()
{
    use_access_mod_style(m_config.attributesWord);
}

void HtmlBuilder::write_constructors_word()
{
    use_access_mod_style(m_config.constructorsWord);
}

void HtmlBuilder::write_destructors_word()
{
    use_access_mod_style(m_config.destructorsWord);
}

void HtmlBuilder::write_methods_word()
{
    use_access_mod_style(m_config.methodsWord);
}

// 3.5.2 DATA_TYPES

void HtmlBuilder::write_dynamic_type_word()
{
    use_system_type_style(m_config.dynamicTypeWord);
}

void HtmlBuilder::write_int_type_word()
{
    use_numeric_type_style(m_config.intTypeWord);
}

void HtmlBuilder::write_float_type_word()
{
    use_numeric_type_style( m_config.floatTypeWord);
}

void HtmlBuilder::write_char_type_word()
{
    use_string_type_style(m_config.charTypeWord);
}

void HtmlBuilder::write_bool_type_word()
{
    use_numeric_type_style(m_config.boolTypeWord);
}

void HtmlBuilder::write_void_type_word()
{
    use_numeric_type_style(m_config.voidTypeWord);
}

void HtmlBuilder::write_system_type(std::string_view name)
{
    use_system_type_style(name);
}

// 3.5.3 OBJECTS

void HtmlBuilder::write_scope_word()
{
    use_object_phrase_style(m_config.scopeWord);
}

void HtmlBuilder::write_template_word()
{
    use_object_phrase_style(m_config.templateWord);
}

void HtmlBuilder::write_class_word()
{
    use_object_phrase_style(m_config.classWord);
}

void HtmlBuilder::write_interface_word()
{
    use_object_phrase_style(m_config.interfaceWord);
}

void HtmlBuilder::write_implement_word()
{
    use_object_phrase_style(m_config.implementWord);
}

void HtmlBuilder::write_extend_word()
{
    use_object_phrase_style(m_config.extendWord);
}

void HtmlBuilder::write_virtual_word()
{
    use_object_phrase_style(m_config.virtualWord);
}

void HtmlBuilder::write_abstract_word()
{
    use_object_phrase_style(m_config.abstractWord);
}

void HtmlBuilder::write_static_word()
{
    use_object_phrase_style(m_config.staticWord);
}

void HtmlBuilder::write_override_word()
{
    use_object_phrase_style(m_config.overrideWord);
}

void HtmlBuilder::write_this_word()
{
    use_object_phrase_style(m_config.thisWord);
}

// 3.5.4 CONDITIONS

void HtmlBuilder::write_if_word()
{
    use_condition_phrase_style(m_config.ifWord);
}

void HtmlBuilder::write_elseif_word()
{
    use_condition_phrase_style(m_config.elseifWord);
}

void HtmlBuilder::write_else_word()
{
    use_condition_phrase_style(m_config.elseWord);
}

void HtmlBuilder::write_switch_word()
{
    use_condition_phrase_style(m_config.switchWord);
}

void HtmlBuilder::write_case_word()
{
    use_condition_phrase_style(m_config.caseWord);
}

void HtmlBuilder::write_default_word()
{
    use_condition_phrase_style(m_config.defaultWord);
}

// 3.5.5 LOOPS

void HtmlBuilder::write_do_word()
{
    use_loop_phrase_style(m_config.doWord);
}

void HtmlBuilder::write_while_word()
{
    use_loop_phrase_style(m_config.whileWord);
}

void HtmlBuilder::write_for_word()
{
    use_loop_phrase_style(m_config.forWord);
}

void HtmlBuilder::write_foreach_word()
{
    use_loop_phrase_style(m_config.foreachWord);
}

// 3.5.6 OTHER

void HtmlBuilder::write_return_word()
{
    use_other_phrase_style(m_config.returnWord);
}

void HtmlBuilder::write_continue_word()
{
    use_other_phrase_style(m_config.continueWord);
}

void HtmlBuilder::write_break_word()
{
    use_other_phrase_style(m_config.breakWord);
}

void HtmlBuilder::write_try_word()
{
    use_other_phrase_style(m_config.tryWord);
}

void HtmlBuilder::write_catch_word()
{
    use_other_phrase_style(m_config.catchWord);
}

void HtmlBuilder::write_finally_word()
{
    use_other_phrase_style(m_config.finallyWord);
}

void HtmlBuilder::write_throw_word()
{
    use_other_phrase_style(m_config.throwWord);
}

void HtmlBuilder::write_new_word()
{
    use_other_phrase_style(m_config.newWord);
}

void HtmlBuilder::write_delete_word()
{
    use_other_phrase_style(m_config.deleteWord);
}
#pragma endregion

#pragma region 3.6 SUPPORT_EXPRESSIONS
// 3.6 SUPPORT_EXPRESSIONS

void HtmlBuilder::write_constructor_word()
{
    use_support_phrase_style(m_config.constructorWord);
}

void HtmlBuilder::write_destructor_word()
{
    use_support_phrase_style(m_config.destructorWord);
}

void HtmlBuilder::write_method_word()
{
    use_support_phrase_style(m_config.methodWord);
}

void HtmlBuilder::write_function_word()
{
    use_support_phrase_style(m_config.functionWord);
}

void HtmlBuilder::write_lambda_word()
{
    use_support_phrase_style(m_config.lambdaWord);
}

void HtmlBuilder::write_call_word()
{
    use_support_phrase_style(m_config.callWord);
}

void HtmlBuilder::write_define_word()
{
    use_support_phrase_style(m_config.defineWord);
}

void HtmlBuilder::write_returns_word()
{
    use_support_phrase_style(m_config.returnsWord);
}

void HtmlBuilder::write_repeat_word()
{
    use_support_phrase_style(m_config.repeatWord);
}
#pragma endregion

#pragma region WRAPPING_CLASSES
// WRAPPING_CLASSES

void HtmlBuilder::use_unknown_phrase_style(std::string_view phrase)
{
    write("<span class=\"unknown-phrase-style\">");
    write(phrase);
    write("</span>");
}

void HtmlBuilder::use_operator_style(std::string_view op)
{
    write("<span class=\"operator-style\">");
    write(op);
    write("</span>");
}

void HtmlBuilder::use_separator_style(std::string_view sep)
{
    write("<span class=\"separator-style\">");
    write(sep);
    write("</span>");
}

void HtmlBuilder::use_numeric_value_style(std::string_view val)
{
    write("<span class=\"value-style\">");
    write("<span class=\"numeric-value-style\">");
    write(val);
    write("</span>");
    write("</span>");
}

void HtmlBuilder::use_string_value_style(std::string_view val)
{
    write("<span class=\"value-style\">");
    write("<span class=\"string-value-style\">");
    write(val);
    write("</span>");
    write("</span>");
}

void HtmlBuilder::use_ref_name_style(std::string_view name)
{
    write("<span class=\"ref-name-style\">");
    write(name);
    write("</span>");
}

void HtmlBuilder::use_var_ref_name_style(std::string_view name)
{
    write("<span class=\"ref-name-style\">");
    write("<span class=\"var-name-style\">");
    write(name);
    write("</span>");
    write("</span>");
}

void HtmlBuilder::use_access_mod_style(std::string_view accmod)
{
    write("<span class=\"access-mod-style\">");
    write(accmod);
    write("</span>");
}

void HtmlBuilder::use_numeric_type_style(std::string_view datatype)
{
    write("<span class=\"type-word-style\">");
    write("<span class=\"numeric-type-word-style\">");
    write(datatype);
    write("</span>");
    write("</span>");
}

void HtmlBuilder::use_string_type_style(std::string_view datatype)
{
    write("<span class=\"type-word-style\">");
    write("<span class=\"string-type-word-style\">");
    write(datatype);
    write("</span>");
    write("</span>");
}

void HtmlBuilder::use_system_type_style(std::string_view datatype)
{
    write("<span class=\"type-word-style\">");
    write("<span class=\"system-type-word-style\">");
    write(datatype);
    write("</span>");
    write("</span>");
}

void HtmlBuilder::use_object_phrase_style(std::string_view phrase)
{
    write("<span class=\"object-word-style\">");
    write(phrase);
    write("</span>");
}

void HtmlBuilder::use_condition_phrase_style(std::string_view phrase)
{
    write("<span class=\"condition-word-style\">");
    write(phrase);
    write("</span>");
}

void HtmlBuilder::use_loop_phrase_style(std::string_view phrase)
{
    write("<span class=\"loop-word-style\">");
    write(phrase);
    write("</span>");
}

void HtmlBuilder::use_other_phrase_style(std::string_view phrase)
{
    write("<span class=\"other-expr-word-style\">");
    write(phrase);
    write("</span>");
}

void HtmlBuilder::use_support_phrase_style(std::string_view phrase)
{
    write("<span class=\"support-phrase-style\">");
    write(phrase);
    write("</span>");
}
#pragma endregion