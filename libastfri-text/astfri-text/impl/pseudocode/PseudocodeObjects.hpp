#ifndef LIBASTFRI_TEXT_PSEUDOCODE_OBJECTS
#define LIBASTFRI_TEXT_PSEUDOCODE_OBJECTS


#include <astfri-text/impl/BaseObjects.hpp>


namespace astfri::text
{


#pragma region IPseudocodeBuilder
struct IPseudocodeBuilder
{
    virtual ~IPseudocodeBuilder() = default;
    // 3.1 GENERAL
    virtual void write_unknown_type() = 0;
    virtual void write_unknown_expr() = 0;
    virtual void write_unknown_stmt() = 0;
    // 3.2 SYMBOLS
    // 3.2.1 OPERATORS
    virtual void write_operator(std::string_view op)      = 0;
    virtual void write_left_bracket(std::string_view br)  = 0;
    virtual void write_right_bracket(std::string_view br) = 0;
    virtual void write_pointer_operator() = 0;
    virtual void write_assign_operator()  = 0;
    virtual void write_modulo_operator()  = 0;
    virtual void write_address_operator() = 0;
    virtual void write_deref_operator()   = 0;
    // 3.2.2 SEPARATORS
    virtual void write_separator(std::string_view sep) = 0;
    virtual void write_semicolon_separator() = 0;
    // 3.3 VALUES
    virtual void write_bool_val(bool const& val)   = 0;
    virtual void write_null_val()                  = 0;
    virtual void write_int_val(int const& val)     = 0;
    virtual void write_float_val(float const& val) = 0;
    virtual void write_char_val(char const& val)   = 0;
    virtual void write_string_val(std::string_view val) = 0;
    // 3.4 REFERENCE_NAMES
    virtual void write_template_name(std::string_view name)   = 0;
    virtual void write_class_name(std::string_view name)      = 0;
    virtual void write_interface_name(std::string_view name)  = 0;
    virtual void write_method_name(std::string_view name)     = 0;
    virtual void write_function_name(std::string_view name)   = 0;
    virtual void write_global_var_name(std::string_view name) = 0;
    virtual void write_member_var_name(std::string_view name) = 0;
    virtual void write_local_var_name(std::string_view name)  = 0;
    virtual void write_param_var_name(std::string_view name)  = 0;
    // 3.5 SYSTEM_EXPRESSIONS
    // 3.5.1 ACCESS_MODIFIERS
    virtual void write_public_word()       = 0;
    virtual void write_protected_word()    = 0;
    virtual void write_private_word()      = 0;
    virtual void write_internal_word()     = 0;
    virtual void write_attributes_word()   = 0;
    virtual void write_constructors_word() = 0;
    virtual void write_destructors_word()  = 0;
    virtual void write_methods_word()      = 0;
    // 3.5.2 DATA_TYPES
    virtual void write_dynamic_type_word() = 0;
    virtual void write_int_type_word()     = 0;
    virtual void write_float_type_word()   = 0;
    virtual void write_char_type_word()    = 0;
    virtual void write_bool_type_word()    = 0;
    virtual void write_void_type_word()    = 0;
    virtual void write_system_type(std::string_view name) = 0;
    // 3.5.3 OBJECTS
    virtual void write_scope_word()     = 0;
    virtual void write_template_word()  = 0;
    virtual void write_class_word()     = 0;
    virtual void write_interface_word() = 0;
    virtual void write_implement_word() = 0;
    virtual void write_extend_word()    = 0;
    virtual void write_virtual_word()   = 0;
    virtual void write_abstract_word()  = 0;
    virtual void write_static_word()    = 0;
    virtual void write_override_word()  = 0;
    virtual void write_this_word()      = 0;
    // 3.5.4 CONDITIONS
    virtual void write_if_word()      = 0;
    virtual void write_elseif_word()  = 0;
    virtual void write_else_word()    = 0;
    virtual void write_switch_word()  = 0;
    virtual void write_case_word()    = 0;
    virtual void write_default_word() = 0;
    // 3.5.5 LOOPS
    virtual void write_do_word()      = 0;
    virtual void write_while_word()   = 0;
    virtual void write_for_word()     = 0;
    virtual void write_foreach_word() = 0;
    // 3.5.6 OTHER
    virtual void write_return_word()   = 0;
    virtual void write_continue_word() = 0;
    virtual void write_break_word()    = 0;
    virtual void write_try_word()      = 0;
    virtual void write_catch_word()    = 0;
    virtual void write_finally_word()  = 0;
    virtual void write_throw_word()    = 0;
    virtual void write_new_word()      = 0;
    virtual void write_delete_word()   = 0;
    // 3.6 SUPPORT_EXPRESSIONS
    virtual void write_constructor_word() = 0;
    virtual void write_destructor_word()  = 0;
    virtual void write_method_word()      = 0;
    virtual void write_function_word()    = 0;
    virtual void write_lambda_word()      = 0;
    virtual void write_call_word()        = 0;
    virtual void write_define_word()      = 0;
    virtual void write_returns_word()     = 0;
    virtual void write_repeat_word()      = 0;
};
#pragma endregion

// --------

#pragma region AbstractPseudocodeBuilder
class AbstractPseudocodeBuilder : public TextBuilder, public IPseudocodeBuilder
{
public:
    explicit AbstractPseudocodeBuilder(Config const& config);
    virtual ~AbstractPseudocodeBuilder() = default;
    //
    void write(std::string_view text) override;
    //
    void write_block_opening(NewOrCurrentLine isNew, IncreaseIndentation inc = true) override;
    void write_block_closing(DecreaseIndentation dec = true) override;
};
#pragma endregion

// --------

#pragma region PlainTextBuilder
class PlainTextBuilder : public AbstractPseudocodeBuilder
{
    std::string m_plainTextString = "";
public:
    explicit PlainTextBuilder(Config const& config);
    //
    std::string& get_text() override;
    void reset() override;
    // 3.1 GENERAL
    void write_unknown_type() override;
    void write_unknown_expr() override;
    void write_unknown_stmt() override;
    // 3.2 SYMBOLS
    // 3.2.1 OPERATORS
    void write_operator(std::string_view op) override;
    void write_left_bracket(std::string_view br) override;
    void write_right_bracket(std::string_view br) override;
    void write_pointer_operator() override;
    void write_assign_operator() override;
    void write_modulo_operator() override;
    void write_address_operator() override;
    void write_deref_operator() override;
    // 3.2.2 SEPARATORS
    void write_separator(std::string_view sep) override;
    void write_semicolon_separator() override;
    // 3.3 VALUES
    void write_bool_val(bool const& val) override;
    void write_null_val() override;
    void write_int_val(int const& val) override;
    void write_float_val(float const& val) override;
    void write_char_val(char const& val) override;
    void write_string_val(std::string_view val) override;
    // 3.4 REFERENCE_NAMES
    void write_template_name(std::string_view name) override;
    void write_class_name(std::string_view name) override;
    void write_interface_name(std::string_view name) override;
    void write_method_name(std::string_view name) override;
    void write_function_name(std::string_view name) override;
    void write_global_var_name(std::string_view name) override;
    void write_member_var_name(std::string_view name) override;
    void write_local_var_name(std::string_view name) override;
    void write_param_var_name(std::string_view name) override;
    // 3.5 SYSTEM_EXPRESSIONS
    // 3.5.1 ACCESS_MODIFIERS
    void write_public_word() override;
    void write_protected_word() override;
    void write_private_word() override;
    void write_internal_word() override;
    void write_attributes_word() override;
    void write_constructors_word() override;
    void write_destructors_word() override;
    void write_methods_word() override;
    // 3.5.2 DATA_TYPES
    void write_dynamic_type_word() override;
    void write_int_type_word() override;
    void write_float_type_word() override;
    void write_char_type_word() override;
    void write_bool_type_word() override;
    void write_void_type_word() override;
    void write_system_type(std::string_view name) override;
    // 3.5.3 OBJECTS
    void write_scope_word() override;
    void write_template_word() override;
    void write_class_word() override;
    void write_interface_word() override;
    void write_implement_word() override;
    void write_extend_word() override;
    void write_virtual_word() override;
    void write_abstract_word() override;
    void write_static_word() override;
    void write_override_word() override;
    void write_this_word() override;
    // 3.5.4 CONDITIONS
    void write_if_word() override;
    void write_elseif_word() override;
    void write_else_word() override;
    void write_switch_word() override;
    void write_case_word() override;
    void write_default_word() override;
    // 3.5.5 LOOPS
    void write_do_word() override;
    void write_while_word() override;
    void write_for_word() override;
    void write_foreach_word() override;
    // 3.5.6 OTHER
    void write_return_word() override;
    void write_continue_word() override;
    void write_break_word() override;
    void write_try_word() override;
    void write_catch_word() override;
    void write_finally_word() override;
    void write_throw_word() override;
    void write_new_word() override;
    void write_delete_word() override;
    // 3.6 SUPPORT_EXPRESSIONS
    void write_constructor_word() override;
    void write_destructor_word() override;
    void write_method_word() override;
    void write_function_word() override;
    void write_lambda_word() override;
    void write_call_word() override;
    void write_define_word() override;
    void write_returns_word() override;
    void write_repeat_word() override;
};
#pragma endregion

// --------

#pragma region HtmlBuilder
class HtmlBuilder : public AbstractPseudocodeBuilder
{
    std::string m_htmlString  = "";
    int m_currentBracketIndex = 0;
    int m_maximumBracketIndex;
public:
    explicit HtmlBuilder(Config const& config);
    //
    std::string& get_text() override;
    void reset() override;
    void write_space(int count = 1) override;
    void write_new_line(int count = 1) override;
    //
    void write_comma_space() override;
    // 3.1 GENERAL
    void write_unknown_type() override;
    void write_unknown_expr() override;
    void write_unknown_stmt() override;
    // 3.2 SYMBOLS
    // 3.2.1 OPERATORS
    void write_operator(std::string_view op) override;
    void write_left_bracket(std::string_view br) override;
    void write_right_bracket(std::string_view br) override;
    void write_pointer_operator() override;
    void write_assign_operator() override;
    void write_modulo_operator() override;
    void write_address_operator() override;
    void write_deref_operator() override;
    // 3.2.2 SEPARATORS
    void write_separator(std::string_view sep) override;
    void write_semicolon_separator() override;
    // 3.3 VALUES
    void write_bool_val(bool const& val) override;
    void write_null_val() override;
    void write_int_val(int const& val) override;
    void write_float_val(float const& val) override;
    void write_char_val(char const& val) override;
    void write_string_val(std::string_view val) override;
    // 3.4 REFERENCE_NAMES
    void write_template_name(std::string_view name) override;
    void write_class_name(std::string_view name) override;
    void write_interface_name(std::string_view name) override;
    void write_method_name(std::string_view name) override;
    void write_function_name(std::string_view name) override;
    void write_global_var_name(std::string_view name) override;
    void write_member_var_name(std::string_view name) override;
    void write_local_var_name(std::string_view name) override;
    void write_param_var_name(std::string_view name) override;
    // 3.5 SYSTEM_EXPRESSIONS
    // 3.5.1 ACCESS_MODIFIERS
    void write_public_word() override;
    void write_protected_word() override;
    void write_private_word() override;
    void write_internal_word() override;
    void write_attributes_word() override;
    void write_constructors_word() override;
    void write_destructors_word() override;
    void write_methods_word() override;
    // 3.5.2 DATA_TYPES
    void write_dynamic_type_word() override;
    void write_int_type_word() override;
    void write_float_type_word() override;
    void write_char_type_word() override;
    void write_bool_type_word() override;
    void write_void_type_word() override;
    void write_system_type(std::string_view name) override;
    // 3.5.3 OBJECTS
    void write_scope_word() override;
    void write_template_word() override;
    void write_class_word() override;
    void write_interface_word() override;
    void write_implement_word() override;
    void write_extend_word() override;
    void write_virtual_word() override;
    void write_abstract_word() override;
    void write_static_word() override;
    void write_override_word() override;
    void write_this_word() override;
    // 3.5.4 CONDITIONS
    void write_if_word() override;
    void write_elseif_word() override;
    void write_else_word() override;
    void write_switch_word() override;
    void write_case_word() override;
    void write_default_word() override;
    // 3.5.5 LOOPS
    void write_do_word() override;
    void write_while_word() override;
    void write_for_word() override;
    void write_foreach_word() override;
    // 3.5.6 OTHER
    void write_return_word() override;
    void write_continue_word() override;
    void write_break_word() override;
    void write_try_word() override;
    void write_catch_word() override;
    void write_finally_word() override;
    void write_throw_word() override;
    void write_new_word() override;
    void write_delete_word() override;
    // 3.6 SUPPORT_EXPRESSIONS
    void write_constructor_word() override;
    void write_destructor_word() override;
    void write_method_word() override;
    void write_function_word() override;
    void write_lambda_word() override;
    void write_call_word() override;
    void write_define_word() override;
    void write_returns_word() override;
    void write_repeat_word() override;
private:
    // WRAPPING_CLASSES
    void use_unknown_phrase_style(std::string_view phrase);
    void use_operator_style(std::string_view op);
    void use_separator_style(std::string_view sep);
    void use_numeric_value_style(std::string_view val);
    void use_string_value_style(std::string_view val);
    void use_ref_name_style(std::string_view name);
    void use_var_ref_name_style(std::string_view name);
    void use_access_mod_style(std::string_view accmod);
    void use_numeric_type_style(std::string_view datatype);
    void use_string_type_style(std::string_view datatype);
    void use_system_type_style(std::string_view datatype);
    void use_object_phrase_style(std::string_view phrase);
    void use_condition_phrase_style(std::string_view phrase);
    void use_loop_phrase_style(std::string_view phrase);
    void use_other_phrase_style(std::string_view phrase);
    void use_support_phrase_style(std::string_view phrase);
};
#pragma endregion

// --------

#pragma region PseudocodeVisitor
class PseudocodeVisitor : public AbstractTextVisitor
{
    AbstractPseudocodeBuilder& m_builder;
    Config const& m_config;
    bool m_isMethodCall = false;
    bool m_isConstructorCall = false;
public:
    PseudocodeVisitor(AbstractPseudocodeBuilder& builder, Config const& config);
    //
    void reset() override;

    // ----------------------------------------
    #pragma region types
    // ----------------------------------------

    void visit(const DynamicType& type) override;
    void visit(const IntType& type) override;
    void visit(const FloatType& type) override;
    void visit(const CharType& type) override;
    void visit(const BoolType& type) override;
    void visit(const VoidType& type) override;
    void visit(const IndirectionType& type) override;
    void visit(const ClassType& type) override;
    void visit(const InterfaceType& type) override;
    void visit(const LambdaType& type) override;
    void visit(const IncompleteType& type) override;
    void visit(const DeducedType& type) override;
    void visit(const UnknownType& type) override;
    #pragma endregion

    // ----------------------------------------
    #pragma region expressions
    // ----------------------------------------

    void visit(const IntLiteralExpr& expr) override;
    void visit(const FloatLiteralExpr& expr) override;
    void visit(const CharLiteralExpr& expr) override;
    void visit(const StringLiteralExpr& expr) override;
    void visit(const BoolLiteralExpr& expr) override;
    void visit(const NullLiteralExpr& expr) override;
    void visit(const IfExpr& expr) override;
    void visit(const BinOpExpr& expr) override;
    void visit(const UnaryOpExpr& expr) override;
    void visit(const ParamVarRefExpr& expr) override;
    void visit(const LocalVarRefExpr& expr) override;
    void visit(const MemberVarRefExpr& expr) override;
    void visit(const GlobalVarRefExpr& expr) override;
    void visit(const ClassRefExpr& expr) override;
    void visit(const FunctionCallExpr& expr) override;
    void visit(const MethodCallExpr& expr) override;
    void visit(const LambdaCallExpr& expr) override;
    void visit(const LambdaExpr& expr) override;
    void visit(const ThisExpr& expr) override;
    void visit(const BaseExpr& expr) override;
    void visit(const ConstructorCallExpr& expr) override;
    void visit(const NewExpr& expr) override;
    void visit(const DeleteExpr& expr) override;
    void visit(const BracketExpr& expr) override;
    void visit(const NamedParamExpr& expr) override;
    void visit(const UnknownExpr& expr) override;
    #pragma endregion

    // ----------------------------------------
    #pragma region statements
    // ----------------------------------------

    void visit(const TranslationUnit& stmt) override;
    void visit(const CompoundStmt& stmt) override;
    void visit(const ReturnStmt& stmt) override;
    void visit(const ExprStmt& stmt) override;
    void visit(const IfStmt& stmt) override;
    void visit(const GotoLabelStmt& stmt) override;
    void visit(const GotoStmt& stmt) override;
    void visit(const CaseStmt& stmt) override;
    void visit(const DefaultCaseStmt& stmt) override;
    void visit(const SwitchStmt& stmt) override;
    void visit(const WhileStmt& stmt) override;
    void visit(const DoWhileStmt& stmt) override;
    void visit(const ForStmt& stmt) override;
    void visit(const ForEachStmt& stmt) override;
    void visit(const ThrowStmt& stmt) override;
    void visit(const CatchStmt& stmt) override;
    void visit(const TryStmt& stmt) override;
    void visit(const UnknownStmt& stmt) override;
    void visit(const LocalVarDefStmt& stmt) override;
    void visit(const ParamVarDefStmt& stmt) override;
    void visit(const MemberVarDefStmt& stmt) override;
    void visit(const GlobalVarDefStmt& stmt) override;
    void visit(const FunctionDefStmt& stmt) override;
    void visit(const MultiVarDefStmt& stmt) override;
    void visit(const MethodDefStmt& stmt) override;
    void visit(const BaseInitializerStmt& stmt) override;
    void visit(const SelfInitializerStmt& stmt) override;
    void visit(const MemberInitializerStmt& stmt) override;
    void visit(const ConstructorDefStmt& stmt) override;
    void visit(const DestructorDefStmt& stmt) override;
    void visit(const GenericParam& stmt) override;
    void visit(const InterfaceDefStmt& stmt) override;
    void visit(const ClassDefStmt& stmt) override;
    void visit(const ContinueStmt& stmt) override;
    void visit(const BreakStmt& stmt) override;
    #pragma endregion
private:
    #pragma region block elements
    void visit_condition(Expr* expr) override;
    void visit_block(Stmt* stmt, NewOrCurrentLine isNew) override;
    void visit_args(std::vector<Expr*> const& exprs) override;
    void visit_params(std::vector<ParamVarDefStmt*> const& stmts) override;
    void visit_generic_params(std::vector<GenericParam*> const& stmts) override;
    #pragma endregion
    #pragma region duplication // TODOO: refactor this section
    void visit_var_def(VarDefStmt const& var, int vartype);
    void visit_return_type(Type* const& type);
    void visit_generic_params_decl(std::vector<GenericParam*> const& vgeneric);
    void visit_member_var_decl(std::vector<MemberVarDefStmt*> const& vmembervars);
    void visit_member_var(std::vector<MemberVarDefStmt*>& vmembervars);
    void visit_constructor_decl(std::vector<ConstructorDefStmt*> const& vconstructors);
    void visit_constructor(std::vector<ConstructorDefStmt*>& constr);
    void visit_destructor_decl(std::vector<DestructorDefStmt*> const& vdestructors);
    void visit_method_decl(std::vector<MethodDefStmt*> const& vmethods);
    void visit_method(std::vector<MethodDefStmt*>& meth);
    //
    template<typename VectorRelation>
    void visit_relations(VectorRelation const& vrel, bool ispolym);
    #pragma endregion
};

template<typename VectorRelation>
inline void PseudocodeVisitor::visit_relations(VectorRelation const& vrel, bool ispolym)
{
    for (size_t i = 0; i < vrel.size(); ++i)
    {
        m_builder.write_new_line();
        m_builder.write_space();
        m_builder.write_separator("->");
        m_builder.write_space();
        if (ispolym)
        {
            m_builder.write_implement_word();
        }
        else
        {
            m_builder.write_extend_word();
        }
        m_builder.write_space();
        if (vrel.at(i))
        {
            if (ispolym)
            {
                // m_builder.write_interface_name(vrel.at(i)->name_);
                // m_builder.write_interface_name(vrel.at(i)->type->name_);
                m_builder.write_interface_name("TEMPORARY SOLUTION"); // TODO ask for change
            }
            else
            {
                // m_builder.write_class_name(vrel.at(i)->name_);
                // m_builder.write_class_name(vrel.at(i)->m_type_->name_);
                m_builder.write_class_name("TEMPORARY SOLUTION"); // TODO ask for change
            }
            if (! vrel.at(i)->tparams.empty())
            {
                visit_generic_params(vrel.at(i)->tparams);
                //visit_params_or_args(vrel.at(i)->tparams, false);
            }
        }
    }
}
#pragma endregion


} // namespace astfri::text


#endif