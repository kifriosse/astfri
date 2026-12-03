import re

import gdb


_AST_BASE_TYPES = {
    "astfri::ASTNode",
    "astfri::Expr",
    "astfri::Stmt",
    "astfri::Type",
}


def _unqualified_name(value):
    name = str(value)
    if "::" in name:
        name = name.rsplit("::", 1)[-1]
    return name


def _node_type_name(node):
    try:
        kind = node["m_type"]
    except gdb.error:
        kind = node["astfri::ASTNode"]["m_type"]

    match = re.search(r"::([A-Za-z_][A-Za-z0-9_]*)$", str(kind))
    if match:
        return match.group(1)
    return None


def _fields(value):
    value_type = value.type.strip_typedefs()
    for field in value_type.fields():
        if field.artificial:
            continue

        if field.is_base_class:
            base_type = field.type.strip_typedefs()
            if base_type.name == "astfri::ASTNode":
                continue
            yield from _fields(value.cast(field.type))
            continue

        if field.name and not field.name.startswith("m_"):
            yield field.name, value[field.name]


class ASTPrinter:
    def __init__(self, value, node_type=None):
        self.value = value
        self.node_type = node_type

    def _node(self):
        if self.value.type.code == gdb.TYPE_CODE_PTR:
            return self.value.dereference()
        return self.value

    def _concrete_node(self):
        if not self.node_type:
            return self._node()

        concrete_type = gdb.lookup_type("astfri::" + self.node_type)
        if self.value.type.code == gdb.TYPE_CODE_PTR:
            return self.value.cast(concrete_type.pointer()).dereference()
        return self._node().address.cast(concrete_type.pointer()).dereference()

    def to_string(self):
        if self.value.type.code == gdb.TYPE_CODE_PTR and int(self.value) == 0:
            return "nullptr"

        try:
            node = self._concrete_node()
        except gdb.error as error:
            if self.node_type:
                return "{} (unable to cast: {})".format(self.node_type, error)
            return "ASTNode (unknown type)"

        if self.node_type:
            return self.node_type
        return _unqualified_name(node.type.name or str(node.type))

    def children(self):
        try:
            yield from _fields(self._concrete_node())
        except gdb.error:
            return

def lookup_ast(value):
    value_type = value.type.strip_typedefs()
    if value_type.code == gdb.TYPE_CODE_PTR:
        target_type = value_type.target().strip_typedefs()
    else:
        target_type = value_type

    if target_type.name not in _AST_BASE_TYPES:
        return None

    if value_type.code == gdb.TYPE_CODE_PTR and int(value) == 0:
        return ASTPrinter(value)

    try:
        node = value.dereference() if value_type.code == gdb.TYPE_CODE_PTR else value
        return ASTPrinter(value, _node_type_name(node))
    except gdb.error:
        return ASTPrinter(value)


gdb.pretty_printers.append(lookup_ast)
