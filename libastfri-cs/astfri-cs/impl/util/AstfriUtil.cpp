#include <astfri/Astfri.hpp>

#include <astfri-cs/impl/data/CSModifiers.hpp>
#include <astfri-cs/impl/registries/Maps.hpp>
#include <astfri-cs/impl/util/AstfriUtil.hpp>
#include <astfri-cs/impl/util/TSUtil.hpp>
#include <astfri-cs/impl/util/Utils.hpp>

#include <tree_sitter/api.h>

#include <deque>
#include <functional>
#include <ranges>
#include <string>
#include <string_view>
#include <vector>

namespace {

astfri::csharp::maps::MapManager& mapManager = astfri::csharp::maps::MapManager::get();

} // namespace

namespace astfri::csharp::util {

Scope mk_scope(const TSNode& node, const SourceFile& currentSrc) {
    std::deque<std::string> qualifs;
    TSNode nCurrent = node;
    TSNode nParent  = ts_node_parent(nCurrent);
    bool foundNms   = false;

    while (! ts_node_is_null(nParent)) {
        const NodeType type = mapManager.get_node_type(nParent);
        nCurrent            = nParent;
        nParent             = ts_node_parent(nCurrent);

        switch (type) {
        case NodeType::ClassDecl:
        case NodeType::InterfaceDecl:
        case NodeType::RecordDecl: {
            const TSNode nName = child_by_field_name(nCurrent, "name");
            std::string name   = extract_text_str(nName, currentSrc.m_srcStr);
            qualifs.push_front(std::move(name));
            break;
        }
        case NodeType::CompilationUnit: {
            if (foundNms)
                break;

            if (qualifs.empty()) {
                return currentSrc.m_fileNms;
            }

            const auto reverseFileNms = std::ranges::views::reverse(currentSrc.m_fileNms.names);
            for (const auto& nmsQualif : reverseFileNms) {
                qualifs.push_front(nmsQualif);
            }
            break;
        }
        case NodeType::NamespaceDecl: {
            foundNms                    = true;
            const TSNode nName          = child_by_field_name(nCurrent, "name");
            const std::string_view name = extract_text(nName, currentSrc.m_srcStr);
            split_namespace(qualifs, name);
            break;
        }
        default:
            break;
        }
    }

    return {std::vector(
        std::make_move_iterator(qualifs.begin()),
        std::make_move_iterator(qualifs.end())
    )};
}

Scope mk_scope(const std::string_view qualifier) {
    return Scope(to_strings(split_nms_qualif(qualifier)));
}

Scope mk_scope(ScopeNode* start, const SourceFile& currentSrc) {
    std::deque<std::string> scope;
    ScopeNode* current = start;
    while (current) {
        std::string name;
        if (const Nms* nms = current->is_a<Nms>())
            name = nms->get_name();
        else if (const auto* tb = current->is_a<TypeBinding>())
            name = tb->m_type->name;

        if (! name.empty())
            scope.emplace_front(std::move(name));

        current = current->parent();
    }
    if (scope.empty()) {
        return currentSrc.m_fileNms;
    }

    const auto reverse = std::ranges::views::reverse(currentSrc.m_fileNms.names);
    for (const auto& nmsQualif : reverse) {
        scope.push_front(nmsQualif);
    }

    return {
        std::vector(std::make_move_iterator(scope.begin()), std::make_move_iterator(scope.end()))
    };
}

std::vector<std::string_view> split_nms_qualif(const std::string_view qualifier) {
    std::vector<std::string_view> scope;
    auto current     = qualifier.begin();
    auto sliceBegin  = current;
    const auto itEnd = qualifier.end();

    while (current != itEnd) {
        if (*current == '.') {
            scope.emplace_back(sliceBegin, current);
            sliceBegin = current + 1;
        }
        ++current;
    }

    if (sliceBegin != itEnd) {
        scope.emplace_back(sliceBegin, current);
    }

    return scope;
}

ParamVarDefStmt* mk_param_def(
    const TSNode& node,
    const std::string_view src,
    TypeTranslator& typeTrs
) {
    const TSNode nType         = child_by_field_name(node, "type");
    const TSNode nName         = child_by_field_name(node, "name");
    const TypeMapper th        = mapManager.get_type_mapper(nType);
    const CSModifiers paramMod = CSModifiers::parse_param_modifs(node, src);
    Type* tParam               = paramMod.get_indirection_type(th(&typeTrs, nType));

    return StmtFactory::get_instance()
        .mk_param_var_def(extract_text_str(nName, src), tParam, nullptr);
}

ParamSignature discover_params(
    const TSNode& node,
    const std::string_view src,
    TypeTranslator& typeTrs
) {
    std::vector<ParamVarDefStmt*> params;
    std::vector<ParamMetadata> paramsMeta;

    auto collector = [&](const TSNode& current) -> void {
        const TSNode nName        = child_by_field_name(current, "name");
        ParamVarDefStmt* paramDef = mk_param_def(current, src, typeTrs);
        params.push_back(paramDef);
        paramsMeta.emplace_back(paramDef, current, ts_node_next_named_sibling(nName));
    };
    process_param_list(node, collector);
    return {.m_defs = std::move(params), .m_metadata = std::move(paramsMeta)};
}

FuncMetadata make_func_metadata(
    const TSNode& node,
    const std::string_view src,
    TypeTranslator& typeTrs
) {
    const TSNode nName        = child_by_field_name(node, "name");
    const TSNode nRet         = child_by_field_name(node, "type");
    const TSNode nParams      = child_by_field_name(node, "parameters");
    const TypeMapper th       = mapManager.get_type_mapper(nRet);
    Type* retType             = th(&typeTrs, nRet);
    auto [params, paramsMeta] = discover_params(nParams, src, typeTrs);
    FunctionDefStmt* def
        = StmtFactory::get_instance()
              .mk_function_def(extract_text_str(nName, src), std::move(params), retType, nullptr);
    return FuncMetadata{
        .m_params  = std::move(paramsMeta),
        .m_funcDef = def,
        .m_nFunc   = node,
    };
}

std::vector<GenericParam*> mk_generic_params(const TSNode& node, const std::string_view src) {
    static auto& stmtFact = StmtFactory::get_instance();
    std::vector<GenericParam*> tparams;
    auto processGenericParam = [&](const TSNode& current) -> void {
        // todo temporary solution
        const TSNode nName     = child_by_field_name(current, "name");
        GenericParam* genParam = stmtFact.mk_generic_param({}, extract_text_str(nName, src));
        tparams.push_back(genParam);
    };
    for_each_child_node(node, processGenericParam);
    return tparams;
}

ClassType* get_base(const ClassType* subType) {
    if (! subType)
        return nullptr;

    const auto def = subType->def;
    return ! def->baseTypes.empty() ? def->baseTypes.front() : nullptr;
}
} // namespace astfri::csharp::util