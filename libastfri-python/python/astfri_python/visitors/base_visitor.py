import ast
import symtable

import astfri_python.models.nodes as astfri
from astfri_python.models.enums import BinOpType
from astfri_python.models.nodes import BinOpExpr, UnknownExpr, UnknownStmt


class BaseASTVisitor(ast.NodeVisitor):
    """Base AST visitor that tracks scopes and variable definitions.

    Python's ast module does not resolve variable scopes on its own.
    To tell global, local, and parameter variables apart,
    this class builds a symtable.SymbolTable tree from the source code and maintains tow
    parallel stacks while walking the AST:

    - sym_stack: active symtable scopes, starting with the module scope.
        Entering a function, class or lambda pushes its child scope. Leaving pops it.
    - defined_vars: sets of variable names already defined in each scope.
        Index 0 is the module (global) scope, and index -1 is the current scope.
        This is used to distinguish the first definition of a variable
        (LocalVarDefStmt / GlobalVarDefStmt) from a later reassignment (BinOpExpr with Assign)
    """

    def __init__(self, code: str) -> None:
        super().__init__()
        self.temp_counter = 0
        self.sym_stack: list[symtable.SymbolTable] = [symtable.symtable(code, "<string>", "exec")]
        self.defined_vars: list[set[str]] = [set()]
        self.type_map: dict[str, type[astfri.TypeNode]] = {
            "int": astfri.IntType,
            "float": astfri.FloatType,
            "bool": astfri.BoolType,
            "NoneType": astfri.VoidType,
            "Any": astfri.DynamicType,
        }

    def _current_scope(self) -> symtable.SymbolTable:
        return self.sym_stack[-1]

    def _is_global_scope(self) -> bool:
        return self._current_scope().get_type() == "module"

    def _enter_scope(self, name: str, lineno: int) -> None:
        """Push the child symtable scope matching name and lineno."""
        for child in self._current_scope().get_children():
            if child.get_name() == name and child.get_lineno() == lineno:
                self.sym_stack.append(child)
                self.defined_vars.append(set())
                return
        raise ValueError(f"Scope '{name}' on line {lineno} not found")

    def _exit_scope(self) -> None:
        """Pop the current symtable scope and its defined variable set."""
        self.sym_stack.pop()
        self.defined_vars.pop()

    def _make_var_ref(self, name: str) -> astfri.VarRefExpr:
        """Create a global, local or parameter variable reference using symtable.
        Temporary variables (such as __temp_1) do not exist in the source code,
        so symtable.lookup raises KeyError and they fall back to local refs.
        """
        if self._is_global_scope():
            return astfri.GlobalVarRefExpr(name=name)

        try:
            sym = self._current_scope().lookup(name)
        except KeyError:
            # temporary variables (__temp_1, ...) are not in the source code
            return astfri.LocalVarRefExpr(name=name)

        if sym.is_parameter():
            return astfri.ParamVarRefExpr(name=name)
        if sym.is_local():
            return astfri.LocalVarRefExpr(name=name)
        return astfri.GlobalVarRefExpr(name=name)

    def _make_var_def(
        self, name: str, var_type: astfri.TypeNode, initializer: astfri.ExprNode | None
    ) -> astfri.VarDefStmt:
        if self._is_var_global(name):
            return astfri.GlobalVarDefStmt(name=name, type=var_type, initializer=initializer)
        else:
            return astfri.LocalVarDefStmt(name=name, type=var_type, initializer=initializer)

    def _is_var_global(self, name: str) -> bool:
        if self._is_global_scope():
            return True

        try:
            scope = self._current_scope()
            sym = scope.lookup(name)
            if sym.is_global():
                return True
        except KeyError:
            return False

        return False

    def _make_var_assign_or_def(
        self, name: str, var_type: astfri.TypeNode, initializer: astfri.ExprNode | None
    ) -> astfri.StmtNode:
        """Return a variable definition on first assignment, or an assignment later.

        Checks defined_vars[0] for global variables (including those declared with global)
        and defined_vars[-1] for local variables.
        """
        target_set = self.defined_vars[0] if self._is_var_global(name) else self.defined_vars[-1]
        if initializer is not None and name in target_set:
            return astfri.ExpressionStmt(
                expression=BinOpExpr(
                    operator=BinOpType.Assign, left=self._make_var_ref(name), right=initializer
                )
            )
        target_set.add(name)
        return self._make_var_def(name, var_type, initializer)

    def generic_visit(self, node: ast.AST) -> UnknownExpr | UnknownStmt | None:
        if isinstance(node, ast.stmt):
            return UnknownStmt()
        elif isinstance(node, ast.expr):
            return UnknownExpr()
        return None

    def _map_type(self, annotation_node: ast.AST | None) -> astfri.TypeNode:
        """Map a Python type annotation AST node to an ASTFRI TypeNode.

        Missing annotations map to DynamicType, None maps to VoidType,
        known build-in names use type_map, other simple names map to UserType
        and unsupported annotation forms map to UnknownType.
        """
        if annotation_node is None:
            return astfri.DynamicType()

        # handle '-> None' (annotation is a Constant with value None)
        if isinstance(annotation_node, ast.Constant) and annotation_node.value is None:
            return astfri.VoidType()

        if isinstance(annotation_node, ast.Name):
            type_node = self.type_map.get(annotation_node.id)
            if type_node:
                return type_node()
            return astfri.UserType(name=annotation_node.id)

        return astfri.UnknownType()

    def _make_function_def(
        self, node: ast.FunctionDef, skip_first_param: bool = False
    ) -> astfri.FunctionDefStmt:
        params, param_names = self._extract_params(node.args, skip_first_param)

        self._enter_scope(node.name, node.lineno)
        self.defined_vars[-1].update(param_names)
        try:
            statements = [self.visit(stmt) for stmt in node.body]
        finally:
            self._exit_scope()

        return astfri.FunctionDefStmt(
            name=node.name,
            parameters=params,
            return_type=self._map_type(node.returns),
            body=astfri.CompoundStmt(statements=statements),
        )

    def _extract_params(
        self, arguments: ast.arguments, skip_first_param: bool = False
    ) -> tuple[list[astfri.ParamVarDefStmt], list[str]]:
        """Convert Python function arguments into ASTFRI parameter definitions.

        Handles positional-only, regular, *args, keyword-only and **kwargs
        parameters along with default values. Set skip_first_param=True for
        method to drop `self` or `cls`. Returns both the ASTFRI parameter nodes
        and the raw parameter names to seed defined_vars.
        """
        pos_args = arguments.posonlyargs + arguments.args
        if skip_first_param:
            pos_args = pos_args[1:]

        defaults = arguments.defaults
        offset = len(pos_args) - len(defaults)

        params: list[astfri.ParamVarDefStmt] = []
        param_names: list[str] = []

        # posonlyargs + args
        for i, arg in enumerate(pos_args):
            params.append(
                astfri.ParamVarDefStmt(
                    name=arg.arg,
                    type=self._map_type(arg.annotation),
                    initializer=self.visit(defaults[i - offset]) if i >= offset else None,
                )
            )
            param_names.append(arg.arg)

        # *args
        if arguments.vararg is not None:
            params.append(
                astfri.ParamVarDefStmt(
                    name=f"*{arguments.vararg.arg}",
                    type=self._map_type(arguments.vararg.annotation),
                    initializer=None,
                )
            )
            param_names.append(arguments.vararg.arg)

        # kwonlyargs after * or *args
        for arg, default in zip(arguments.kwonlyargs, arguments.kw_defaults, strict=True):
            params.append(
                astfri.ParamVarDefStmt(
                    name=arg.arg,
                    type=self._map_type(arg.annotation),
                    initializer=self.visit(default) if default is not None else None,
                )
            )
            param_names.append(arg.arg)

        # **kwargs
        if arguments.kwarg is not None:
            params.append(
                astfri.ParamVarDefStmt(
                    name=f"**{arguments.kwarg.arg}",
                    type=self._map_type(arguments.kwarg.annotation),
                    initializer=None,
                )
            )
            param_names.append(arguments.kwarg.arg)

        return params, param_names
