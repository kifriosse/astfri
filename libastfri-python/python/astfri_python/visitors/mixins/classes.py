import ast
from typing import TYPE_CHECKING, Any

import astfri_python.models.nodes as astfri
from astfri_python.models.enums import AccessModifierType

if TYPE_CHECKING:
    from astfri_python.visitors.base_visitor import BaseASTVisitor

    _Base = BaseASTVisitor
else:
    _Base = object


class ClassVisitorMixin(_Base):
    def _is_defined_class(self, name: str) -> bool:
        """Check whether a class with `name` is defined in any enclosing symtable scope."""
        return any(
            child.get_type() == "class" and child.get_name() == name
            for scope in self.sym_stack
            for child in scope.get_children()
        )

    def _extract_base_name(self, node: ast.expr) -> str:
        match node:
            case ast.Name(id=name):
                return name
            case ast.Attribute(value=val, attr=attr):
                return f"{self._extract_base_name(val)}.{attr}"
            case _:
                return "unknown"

    def _get_access_modifier(self, name: str) -> AccessModifierType:
        """Infer ASTFRI access modifier from Python naming conventions.

        names like `__init__` are public, `__name` is private,
        `_name` is protected, and all other names are public.
        """
        if name.startswith("__") and name.endswith("__"):
            return AccessModifierType.Public

        if name.startswith("__"):
            return AccessModifierType.Private
        if name.startswith("_"):
            return AccessModifierType.Protected

        return AccessModifierType.Public

    def visit_Attribute(self, node: ast.Attribute) -> Any:
        return astfri.MemberVarRefExpr(owner=self.visit(node.value), name=node.attr)

    def visit_ClassDef(self, node: ast.ClassDef) -> astfri.ClassDefStmt:
        """Translate a Python class definition into ClassDefStmt

        Base classes defined in the current file go into `bases`.
        External or unresolved go into `incompleteBases`. Class-level assignments
        become static members, and `self.<attr> = ...` assignments inside `__init__`
        are collected as non-static instance members.
        """
        bases: list[astfri.ClassType] = []
        incomplete_bases: list[astfri.IncompleteType] = []

        for base in node.bases:
            if isinstance(base, ast.Name) and self._is_defined_class(base.id):
                bases.append(astfri.ClassType(name=base.id))
            else:
                incomplete_bases.append(astfri.IncompleteType(name=self._extract_base_name(base)))

        self._enter_scope(node.name, node.lineno)
        vars: list[astfri.MemberVarDefStmt] = []
        methods: list[astfri.MethodDefStmt] = []
        constructors: list[astfri.ConstructorDefStmt] = []
        destructors: list[astfri.DestructorDefStmt] = []
        try:
            for stmt in node.body:
                if isinstance(stmt, ast.Assign):
                    for target in stmt.targets:
                        if isinstance(target, ast.Name):
                            vars.append(
                                astfri.MemberVarDefStmt(
                                    name=target.id,
                                    type=astfri.DynamicType(),
                                    initializer=self.visit(stmt.value),
                                    access=self._get_access_modifier(target.id),
                                    staticity=astfri.StaticityType.Static,
                                )
                            )
                elif isinstance(stmt, ast.AnnAssign):
                    if isinstance(stmt.target, ast.Name):
                        vars.append(
                            astfri.MemberVarDefStmt(
                                name=stmt.target.id,
                                type=self._map_type(stmt.annotation),
                                initializer=self.visit(stmt.value)
                                if stmt.value is not None
                                else None,
                                access=self._get_access_modifier(stmt.target.id),
                                staticity=astfri.StaticityType.Static,
                            )
                        )
                elif isinstance(stmt, ast.FunctionDef):
                    if stmt.name in ("__init__", "__del__"):
                        func_def = self._make_function_def(stmt, True)
                        match stmt.name:
                            case "__init__":
                                constructors.append(
                                    astfri.ConstructorDefStmt(
                                        owner=node.name,
                                        parameters=func_def.parameters,
                                        base_initializers=[],
                                        selfInitializers=[],
                                        access=self._get_access_modifier(stmt.name),
                                        memberInitializers=[],
                                        body=func_def.body,
                                    )
                                )

                                seen = {v.name for v in vars}

                                for body_stmt in func_def.body.statements:
                                    if (
                                        isinstance(body_stmt, astfri.ExpressionStmt)
                                        and isinstance(body_stmt.expression, astfri.BinOpExpr)
                                        and body_stmt.expression.operator == astfri.BinOpType.Assign
                                        and isinstance(
                                            body_stmt.expression.left, astfri.MemberVarRefExpr
                                        )
                                        and isinstance(
                                            body_stmt.expression.left.owner, astfri.ThisExpr
                                        )
                                    ):
                                        attr_name = body_stmt.expression.left.name
                                        if attr_name not in seen:
                                            seen.add(attr_name)
                                            vars.append(
                                                astfri.MemberVarDefStmt(
                                                    name=attr_name,
                                                    type=astfri.DynamicType(),
                                                    initializer=None,
                                                    access=self._get_access_modifier(attr_name),
                                                    staticity=astfri.StaticityType.NonStatic,
                                                )
                                            )
                                continue
                            case "__del__":
                                destructors.append(
                                    astfri.DestructorDefStmt(owner=node.name, body=func_def.body)
                                )
                                continue

                    staticity = astfri.StaticityType.NonStatic
                    virtuality = astfri.VirtualityType.Virtual
                    skip_first_param = True
                    for decorator in stmt.decorator_list:
                        dec_name = decorator.id if isinstance(decorator, ast.Name) else "unknown"
                        match dec_name:
                            case "staticmethod":
                                staticity = astfri.StaticityType.Static
                                virtuality = astfri.VirtualityType.NotVirtual
                                skip_first_param = False
                            case "classmethod":
                                staticity = astfri.StaticityType.Static
                                virtuality = astfri.VirtualityType.NotVirtual
                                skip_first_param = True
                            case "abstractmethod":
                                virtuality = astfri.VirtualityType.PureVirtual
                            case _:
                                continue
                    func_def = self._make_function_def(stmt, skip_first_param)
                    methods.append(
                        astfri.MethodDefStmt(
                            owner=node.name,
                            func=func_def,
                            access=self._get_access_modifier(stmt.name),
                            virtuality=virtuality,
                            staticity=staticity,
                        )
                    )
        finally:
            self._exit_scope()

        return astfri.ClassDefStmt(
            type=astfri.ClassType(name=node.name),
            bases=bases,
            incompleteBases=incomplete_bases,
            attributes=vars,
            constructors=constructors,
            destructors=destructors,
            methods=methods,
            generic_parameters=[],
            interfaces=[],
        )
