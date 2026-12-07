#include <astfri-text/impl/pseudocode/PseudocodeObjects.hpp>

using namespace astfri::text;

#pragma region AbstractPseudocodeBuilder
AbstractPseudocodeBuilder::AbstractPseudocodeBuilder(Config const& config) :
    TextBuilder(config)
{
}

void AbstractPseudocodeBuilder::write(std::string_view text)
{
    if (m_isEmptyLine)
    {
        write_space(m_config.textMarginLeft + (m_indentation * m_config.tabulatorLength));
        m_isEmptyLine = false;
    }
    m_text.append(text);
}

void AbstractPseudocodeBuilder::write_block_opening(NewOrCurrentLine isNew, IncreaseIndentation inc)
{
    if (isNew)
    {
        write_new_line();
    }
    else
    {
        write_space();
    }
    write_left_bracket("{");
    write_new_line();
    if (inc)
    {
        ++m_indentation;
    }
}

void AbstractPseudocodeBuilder::write_block_closing(DecreaseIndentation dec)
{
    if (dec)
    {
        --m_indentation;
    }
    write_right_bracket("}");
}
#pragma endregion

// --------

#pragma region PlainTextBuilder
PlainTextBuilder::PlainTextBuilder(Config const& config) :
    AbstractPseudocodeBuilder(config)
{
    m_text.reserve(4096);
}

std::string& PlainTextBuilder::get_text()
{
    if (!m_config.shRowNum)
    {
        return m_text;
    }
    m_plainTextString.clear();
    const size_t delimiter = std::to_string(m_rowCounter).size();
    m_plainTextString.reserve(
        m_text.size() +
        (m_rowCounter * static_cast<size_t>(m_config.rowNumMarginLeft + delimiter + 2)) // rn indentation
    );
    size_t row = 1;
    size_t lineStart = 0;
    for (size_t i = 0; i <= m_text.size(); ++i)
    {
        if (i != m_text.size() && m_text[i] != '\n')
        {
            continue;
        }
        const size_t lineLength = i - lineStart;
        if (lineLength > 0 || m_config.shRowNumOnEmptyRow)
        {
            m_plainTextString.append(static_cast<size_t>(m_config.rowNumMarginLeft), ' ');
            const std::string rowStr = std::to_string(row);
            m_plainTextString.append(delimiter - rowStr.size(), ' ');
            m_plainTextString.append(rowStr);
            if (m_config.shDotAfterRowNum)
            {
                m_plainTextString.push_back('.');
            }
            ++row;
        }
        m_plainTextString.append(m_text, lineStart, lineLength);
        m_plainTextString.push_back('\n');
        lineStart = i + 1;
    }
    return m_plainTextString;
}

void PlainTextBuilder::reset()
{
    m_plainTextString.clear();
    TextBuilder::reset();
}
#pragma endregion

// --------

#pragma region HtmlBuilder
HtmlBuilder::HtmlBuilder(Config const& config) :
    AbstractPseudocodeBuilder(config),
    m_maximumBracketIndex(config.brColors.size())
{
    m_text.reserve(8192);
}

std::string& HtmlBuilder::get_text()
{
    m_htmlString.clear();
    m_htmlString.reserve(m_text.size() + 8192);
    m_htmlString.append(
        "<!DOCTYPE html>\n"
        "<html lang=\"sk\">\n"
        "<head>\n"
        "<meta charset=\"UTF-8\">\n"
        "<title>"
    ).append(m_config.fileName).append(
        "</title>\n"
        "<style>\n"
    );
    // 3.1 GENERAL
    m_htmlString.append("body{").append(m_config.defaultTextStyle).append("}\n");
    m_htmlString.append(".row-number-style{").append(m_config.rowNumStyle).append("}\n");
    m_htmlString.append(".unknown-phrase-style{").append(m_config.unknownPhraseStyle).append("}\n");
    // 3.2 SYMBOLS
    m_htmlString.append(".operator-style{").append(m_config.opWordStyle).append("}\n");
    m_htmlString.append(".separator-style{").append(m_config.sepWordStyle).append("}\n");
    // 3.3 VALUES
    m_htmlString.append(".value-style{").append(m_config.valueStyle).append("}\n");
    m_htmlString.append(".numeric-value-style{").append(m_config.numericValueStyle).append("}\n");
    m_htmlString.append(".string-value-style{").append(m_config.stringValueStyle).append("}\n");
    // 3.4 REFERENCE_NAMES
    m_htmlString.append(".ref-name-style{").append(m_config.defaultRefNameStyle).append("}\n");
    m_htmlString.append(".template-name-style{").append(m_config.templateNameStyle).append("}\n");
    m_htmlString.append(".class-name-style{").append(m_config.classNameStyle).append("}\n");
    m_htmlString.append(".interface-name-style{").append(m_config.interfaceNameStyle).append("}\n");
    m_htmlString.append(".method-name-style{").append(m_config.methodNameStyle).append("}\n");
    m_htmlString.append(".function-name-style{").append(m_config.functionNameStyle).append("}\n");
    m_htmlString.append(".var-name-style{").append(m_config.defaultVarNameStyle).append("}\n");
    m_htmlString.append(".global-var-name-style{").append(m_config.globalVarNameStyle).append("}\n");
    m_htmlString.append(".member-var-name-style{").append(m_config.memberVarNameStyle).append("}\n");
    m_htmlString.append(".local-var-name-style{").append(m_config.localVarNameStyle).append("}\n");
    m_htmlString.append(".param-var-name-style{").append(m_config.paramVarNameStyle).append("}\n");
    // 3.5 SYSTEM_EXPRESSIONS
    m_htmlString.append(".access-mod-style{").append(m_config.accessModifStyle).append("}\n");
    m_htmlString.append(".type-word-style{").append(m_config.typeWordStyle).append("}\n");
    m_htmlString.append(".numeric-type-word-style{").append(m_config.numericTypeWordStyle).append("}\n");
    m_htmlString.append(".string-type-word-style{").append(m_config.stringTypeWordStyle).append("}\n");
    m_htmlString.append(".system-type-word-style{").append(m_config.systemTypeWordStyle).append("}\n");
    m_htmlString.append(".object-word-style{").append(m_config.objectWordStyle).append("}\n");
    m_htmlString.append(".condition-word-style{").append(m_config.conditionWordStyle).append("}\n");
    m_htmlString.append(".loop-word-style{").append(m_config.loopWordStyle).append("}\n");
    m_htmlString.append(".other-expr-word-style{").append(m_config.otherExprStyle).append("}\n");
    // 3.6 SUPPORT_EXPRESSIONS
    m_htmlString.append(".support-phrase-style{").append(m_config.supportExprStyle).append("}\n");
    //
    m_htmlString.append(
        "</style>\n"
        "</head>\n"
        "<body>\n"
    );
    //
    if (!m_config.shRowNum)
    {
        m_htmlString.append(m_text);
    }
    else
    {
        const size_t delimiter = std::to_string(m_rowCounter).size();
        const size_t margin = static_cast<size_t>(m_config.rowNumMarginLeft);
        const size_t numberWidth = delimiter;
        const size_t dotWidth = m_config.shDotAfterRowNum ? 1 : 0;
        m_htmlString.reserve( // reserve for rn
            m_text.size() +
            m_htmlString.size() +
            (m_rowCounter * (margin + numberWidth + dotWidth + 40))
        );
        size_t row = 1;
        size_t lineStart = 0;
        auto appendRowNumber = [&]()
        {
            for (size_t i = 0; i < margin; ++i)
            {
                m_htmlString.append("&nbsp;");
            }
            const std::string rowStr = std::to_string(row);
            for (size_t i = rowStr.size(); i < numberWidth; ++i)
            {
                m_htmlString.append("&nbsp;");
            }
            m_htmlString.append("<span class=\"row-number-style\">");
            m_htmlString.append(rowStr);
            if (m_config.shDotAfterRowNum)
            {
                m_htmlString.push_back('.');
            }
            m_htmlString.append("</span>");
            ++row;
        };
        for (size_t i = 0; i < m_text.size(); ++i)
        {
            if (m_text[i] != '\n')
            {
                continue;
            }
            const size_t lineLength = i - lineStart;
            if (lineLength > 0 || m_config.shRowNumOnEmptyRow)
            {
                appendRowNumber();
            }
            m_htmlString.append(m_text, lineStart, lineLength);
            m_htmlString.push_back('\n');
            lineStart = i + 1;
        }
        if (lineStart < m_text.size())
        {
            const size_t lineLength = m_text.size() - lineStart;
            if (lineLength > 0 || m_config.shRowNumOnEmptyRow)
            {
                appendRowNumber();
            }
            m_htmlString.append(m_text, lineStart, lineLength);
            m_htmlString.push_back('\n');
        }
    }
    //
    m_htmlString.append(
        "</body>\n"
        "</html>\n"
    );
    return m_htmlString;
}

void HtmlBuilder::reset()
{
    m_htmlString.clear();
    m_currentBracketIndex = 0;
    TextBuilder::reset();
}

void HtmlBuilder::write_space(int count)
{
    for (int i = 0; i < count; ++i)
    {
        m_text.append("&nbsp;");
    }
}

void HtmlBuilder::write_new_line(int count)
{
    for (int i = 0; i < count; ++i)
    {
        m_text.append("<br>\n");
    }
    m_rowCounter += count;
    m_isEmptyLine = true;
}

void HtmlBuilder::write_comma_space()
{
    m_text.append("<span class=\"separator-style\">,</span>&nbsp;");
}
#pragma endregion

// --------

#pragma region PseudocodeVisitor
PseudocodeVisitor::PseudocodeVisitor(AbstractPseudocodeBuilder& builder, Config const& config) :
    m_builder(builder),
    m_config(config),
    m_isMethodCall(false),
    m_isConstructorCall(false)
{
}

void PseudocodeVisitor::reset()
{
    m_isMethodCall = false;
    m_isConstructorCall = false;
}
#pragma endregion

#pragma region block elements
void PseudocodeVisitor::visit_condition(Expr* expr)
{
    m_builder.write_left_bracket("(");
    expr->accept(*this);
    m_builder.write_right_bracket(")");
}

void PseudocodeVisitor::visit_block(Stmt* stmt, NewOrCurrentLine isNew)
{
    m_builder.write_block_opening(NewOrCurrentLine{isNew});
    stmt->accept(*this);
    m_builder.write_block_closing();
}

void PseudocodeVisitor::visit_args(std::vector<Expr*> const& exprs)
{
    m_builder.write_left_bracket("(");
    size_t tmp = exprs.empty() ? 0 : exprs.size() - 1;
    for (size_t i = 0; i < exprs.size(); ++i)
    {
        exprs.at(i)->accept(*this);
        if (i < tmp)
        {
            m_builder.write_comma_space();
        }
    }
    m_builder.write_right_bracket(")");
}

void PseudocodeVisitor::visit_params(std::vector<ParamVarDefStmt*> const& stmts)
{
    m_builder.write_left_bracket("(");
    size_t tmp = stmts.empty() ? 0 : stmts.size() - 1;
    for (size_t i = 0; i < stmts.size(); ++i)
    {
        stmts.at(i)->accept(*this);
        if (i < tmp)
        {
            m_builder.write_comma_space();
        }
    }
    m_builder.write_right_bracket(")");
}

void PseudocodeVisitor::visit_generic_params(std::vector<GenericParam*> const& stmts)
{
    m_builder.write_left_bracket("<");
    size_t tmp = stmts.empty() ? 0 : stmts.size() - 1;
    for (size_t i = 0; i < stmts.size(); ++i)
    {
        stmts.at(i)->accept(*this);
        if (i < tmp)
        {
            m_builder.write_comma_space();
        }
    }
    m_builder.write_right_bracket(">");
}
#pragma endregion