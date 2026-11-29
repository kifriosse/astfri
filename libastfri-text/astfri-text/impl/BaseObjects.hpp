#ifndef LIBASTFRI_TEXT_BASE_OBJECTS
#define LIBASTFRI_TEXT_BASE_OBJECTS


#include <string_view>
#include <string>
#include <vector>

#include <astfri-text/Config.hpp>
#include <astfri/Astfri.hpp>


namespace astfri::text
{


#pragma region aliases & constants
using NewOrCurrentLine    = bool;
using IncreaseIndentation = bool;
using DecreaseIndentation = bool;
constexpr bool NEW     = true;
constexpr bool CURRENT = false;
#pragma endregion

// --------

#pragma region TextBuilder
class TextBuilder
{
protected:
    Config const& m_config;
    std::string m_text = "";
    int m_rowCounter   = 1;
    int m_indentation  = 0;
    bool m_isEmptyLine = true;
public:
    explicit TextBuilder(Config const& config);
    virtual ~TextBuilder() = default;
    //
    virtual std::string& get_text();
    virtual void reset();
    virtual void write_space(int count = 1);
    virtual void write_new_line(int count = 1);
    virtual void write(std::string_view text);
    //
    virtual void write_comma_space();
    virtual void write_block_opening(NewOrCurrentLine isNew, IncreaseIndentation inc = true);
    virtual void write_block_closing(DecreaseIndentation dec = true);
    //
    void increase_indentation();
    void decrease_indentation();
};
#pragma endregion

// --------

#pragma region AbstractTextVisitor
class AbstractTextVisitor : public ThrowingVisitorAdapter
{
public:
    virtual ~AbstractTextVisitor() = default;
    //
    virtual void reset() = 0;
protected:
    virtual void visit_condition(Expr* expr) = 0;
    virtual void visit_block(Stmt* stmt, NewOrCurrentLine isNew) = 0;
    virtual void visit_args(std::vector<Expr*> const& exprs) = 0;
    virtual void visit_params(std::vector<ParamVarDefStmt*> const& stmts) = 0;
    virtual void visit_generic_params(std::vector<GenericParam*> const& stmts) = 0;
    //
    template<typename Vector>
    bool try_find_access_mod(Vector const& in, Vector& out, AccessModifier mod);
};

template<typename Vector>
inline bool AbstractTextVisitor::try_find_access_mod(Vector const& in, Vector& out, AccessModifier mod)
{
    out.clear();
    for (size_t i = 0; i < in.size(); ++i)
    {
        if (in.at(i)->access == mod)
        {
            out.push_back(in.at(i));
        }
    }
    return !out.empty();
}
#pragma endregion

// --------

#pragma region Exporter
class Exporter
{
    Config const& m_config;
    std::filesystem::path m_defaultPath;
public:
    explicit Exporter(Config const& config);
    //
    void export_file(std::string_view text, std::ostream* ost) const;
private:
    std::string create_file_name() const;
};
#pragma endregion


} // namespace astfri::text


#endif