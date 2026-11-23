#include <astfri-cs/impl/registries/Queries.h>
#include <astfri-cs/impl/registries/QueryRegistry.hpp>

#include <tree_sitter/api.h>
#include <tree_sitter/tree-sitter-c-sharp.h>

#include <iostream>
#include <ranges>
#include <string>

namespace astfri::csharp::maps {

Query::Query(const TSLanguage* lang, const std::string_view query) {
    TSQueryError err;
    uint32_t offset;
    m_query = ts_query_new(lang, query.data(), query.length(), &offset, &err);

    if (err != TSQueryErrorNone) {
        std::cerr << "Error while creating query at offset " << offset << "\nError code " << err;

        switch (err) {
        case TSQueryErrorSyntax:
            std::cerr << " : Syntax error in query.\n";
            break;
        case TSQueryErrorNodeType:
            std::cerr << " : Invalid node type in query.\n";
            break;
        case TSQueryErrorField:
            std::cerr << " : Invalid field in query.\n";
            break;
        case TSQueryErrorCapture:
            std::cerr << " : Invalid capture in query.\n";
            break;
        case TSQueryErrorStructure:
            std::cerr << " : Malformed query structure.\n";
            break;
        default:
            std::cerr << " : Unknown error.\n";
        }

        if (offset < query.length()) {
            const size_t start = offset >= 10 ? offset - 10 : 0;
            const size_t end   = std::min<size_t>(offset + 10, query.size());
            std::cerr << "Query snippet around error:\n"
                      << query.substr(start, end - start) << '\n';
        }
    }
    else {
        for (CaptureId i = 0; i < ts_query_capture_count(m_query); ++i) {
            uint32_t len;
            const char* name = ts_query_capture_name_for_id(m_query, i, &len);
            m_captureIds.try_emplace({name, len}, i);
        }
    }
}

Query::~Query() {
    if (m_query) {
        ts_query_delete(m_query);
        m_query = nullptr;
    }
}

Query::Query(Query&& other) noexcept :
    m_query(other.m_query),
    m_captureIds(std::move(other.m_captureIds)) {
    other.m_query = nullptr;
}

Query& Query::operator=(Query&& other) noexcept {
    if (this != &other) {
        if (m_query)
            ts_query_delete(m_query);
        m_query       = other.m_query;
        other.m_query = nullptr;
        m_captureIds   = std::move(other.m_captureIds);
    }
    return *this;
}

CaptureId Query::id(const std::string_view name) const {
    const auto it = m_captureIds.find(name);
    if (it == m_captureIds.end())
        throw std::out_of_range(
            "Query: Capture id not found for name: \"" + std::string(name) + "\""
        );

    return it->second;
}

TSQuery* Query::get() const {
    return m_query;
}

QueryReg& QueryReg::get() {
    static QueryReg instance;
    return instance;
}

const Query* QueryReg::get_query(const QueryType type) const {
    const auto it = m_queries.find(type);
    if (it == m_queries.end())
        throw std::out_of_range("QueryReg: Query not found");
    return &it->second;
}

QueryReg::QueryReg() {
    using enum QueryType;
    const std::pair<QueryType, std::string_view> mapping[] = {
        {TopLevel,      queries::qTopLevelStmts},
        {VarDecltor,    queries::qDeclor       },
        {VarDecl,       queries::qVarDecl      },
        {ParamModif,    queries::qParamModif   },
        {MethodModif,   queries::qMethodModif  },
        {FileNamespace, queries::qFileNamespace},
        {CommentError,  queries::qCommentError },
        {Using,         queries::qUsingDir     }
    };

    const TSLanguage* lang = tree_sitter_c_sharp();

    for (const auto& [type, strQuery] : mapping) {
        m_queries.try_emplace(type, lang, strQuery);
    }
}

} // namespace astfri::csharp::maps
