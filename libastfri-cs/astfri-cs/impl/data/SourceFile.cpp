#include <astfri-cs/impl/data/SourceFile.hpp>

#include <tree_sitter/api.h>

namespace astfri::csharp {

SourceFile::SourceFile(std::string src, TSTree* tree, Scope fileNms) :
    m_fileNms(std::move(fileNms)),
    m_srcStr(std::move(src)),
    m_tree(tree) {
}

SourceFile::~SourceFile() {
    if (m_tree) {
        ts_tree_delete(m_tree);
        m_tree = nullptr;
    }
}

SourceFile::SourceFile(SourceFile&& other) noexcept :
    m_usings(std::move(other.m_usings)),
    m_fileNms(std::move(other.m_fileNms)),
    m_srcStr(std::move(other.m_srcStr)),
    m_tree(other.m_tree) {
    other.m_tree = nullptr;
}

SourceFile& SourceFile::operator=(SourceFile&& other) noexcept {
    if (this != &other) {
        if (m_tree)
            ts_tree_delete(m_tree);
        m_srcStr     = std::move(other.m_srcStr);
        m_usings     = std::move(other.m_usings);
        m_fileNms    = std::move(other.m_fileNms);
        m_tree       = other.m_tree;
        other.m_tree = nullptr;
    }
    return *this;
}
} // namespace astfri::csharp