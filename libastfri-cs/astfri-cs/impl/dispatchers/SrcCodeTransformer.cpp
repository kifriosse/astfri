#include <astfri/Astfri.hpp>

#include <astfri-cs/impl/CSFwd.hpp>
#include <astfri-cs/impl/data/Metadata.hpp>
#include <astfri-cs/impl/data/SourceFile.hpp>
#include <astfri-cs/impl/dispatchers/SrcCodeTransformer.hpp>
#include <astfri-cs/impl/registries/Maps.hpp>

#include <tree_sitter/tree-sitter-c-sharp.h>

#include <vector>

namespace astfri::csharp {

ExprFactory& SrcCodeTransformer::exprFact        = ExprFactory::get_instance();
StmtFactory& SrcCodeTransformer::stmtFact        = StmtFactory::get_instance();
TypeFactory& SrcCodeTransformer::typeFact        = TypeFactory::get_instance();
maps::MapManager& SrcCodeTransformer::mapManager = maps::MapManager::get();

SrcCodeTransformer::SrcCodeTransformer(SymbolTable& symbTable) :
    m_typeTrs(symbTable),
    m_semContext(symbTable),
    m_lang(tree_sitter_c_sharp()) {
}

TranslationUnit SrcCodeTransformer::visit_comp_unit() {
    TranslationUnit trUnit;
    for (const auto metadata : this->m_semContext.get_type_metadata()) {
        m_typeTrs.set_current_namespace(metadata->tb().treeNode);
        bool added = false;
        for (auto& [node, src] : metadata->defs()) {
            if (! src)
                continue;

            m_currentSrc = src;
            m_typeTrs.set_current_src(src);
            const StmtMapper mStmt = mapManager.get_stmt_mapper(node);
            Stmt* stmt             = mStmt(this, node);
            if (added)
                continue;

            switch (stmt->type()) {
            case ASTNodeType::ClassDefStmt:
                trUnit.classes.push_back(as<ClassDefStmt>(stmt));
                break;
            case ASTNodeType::InterfaceDefStmt:
                trUnit.interfaces.push_back(as<InterfaceDefStmt>(stmt));
                break;
            default:
                break;
            }
            trUnit.content.push_back(stmt);

            added = true;
        }
    }
    return trUnit;
}

} // namespace astfri::csharp