#ifndef CSHARP_SOURCE_HPP
#define CSHARP_SOURCE_HPP

#include <astfri/impl/Scope.hpp>

#include <tree_sitter/api.h>

#include <filesystem>
#include <string>
#include <vector>

namespace astfri::csharp {
class ScopeNode;

/**
 * @brief Represents a source file
 * @note SourceFile is not copyable
 */
struct SourceFile {
    std::vector<ScopeNode*> m_usings{};
    Scope m_fileNms{};
    std::string m_srcStr;
    TSTree* m_tree{nullptr};

    /**
     * @brief Constructs SourceFile
     * @param src source code of current file
     * @param tree tree-sitter syntax tree for current file
     * @param fileNms file scoped namespace in current file - default value is
     * empty
     */
    explicit SourceFile(std::string src, TSTree* tree, Scope fileNms = {});
    ~SourceFile();

    SourceFile(const SourceFile&)            = delete;
    SourceFile& operator=(const SourceFile&) = delete;
    SourceFile(SourceFile&& other) noexcept;
    SourceFile& operator=(SourceFile&& other) noexcept;
};

} // namespace astfri::csharp

#endif // CSHARP_SOURCE_HPP