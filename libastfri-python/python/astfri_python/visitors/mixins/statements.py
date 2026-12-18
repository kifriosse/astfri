import ast
from typing import TYPE_CHECKING, Any

import astfri_python.models.nodes as astfri
from astfri_python.utils import operators

if TYPE_CHECKING:
    from astfri_python.visitors.base_visitor import BaseASTVisitor

    _Base = BaseASTVisitor
else:
    _Base = object


class StatementVisitorMixin(_Base):
    def __init__(self, *args: Any, **kwargs: Any) -> None:
        super().__init__(*args, **kwargs)
        self.temp_counter = 0

    def _get_temp_variable_name(self) -> str:
        self.temp_counter += 1
        return f"__temp_{self.temp_counter}"

    def visit_Module(self, node: ast.Module) -> astfri.TranslationUnit:
        statements: list[astfri.StmtNode] = [self.visit(stmt) for stmt in node.body]
        classes: list[astfri.ClassDefStmt] = []
        functions: list[astfri.FunctionDefStmt] = []
        global_vars: list[astfri.GlobalVarDefStmt] = []
        content: list[astfri.StmtNode] = []

        for stmt in statements:
            match stmt:
                case astfri.ClassDefStmt():
                    classes.append(stmt)
                case astfri.FunctionDefStmt():
                    functions.append(stmt)
                case astfri.GlobalVarDefStmt():
                    global_vars.append(stmt)
                case _:
                    content.append(stmt)

        return astfri.TranslationUnit(
            classes=classes,
            content=content,
            functions=functions,
            globals=global_vars,
            interfaces=[],
        )

    def visit_AnnAssign(self, node: ast.AnnAssign) -> astfri.StmtNode:
        var_name = node.target.id if isinstance(node.target, ast.Name) else "unknown"
        return self._make_var_assign_or_def(
            name=var_name,
            var_type=self._map_type(node.annotation),  # TODO: map types
            initializer=self.visit(node.value) if node.value else None,
        )

    def visit_AugAssign(self, node: ast.AugAssign) -> astfri.ExpressionStmt:
        match node.target:
            case ast.Name(id=var_name):
                left: astfri.ExprNode = self._make_var_ref(var_name)
            case ast.Attribute():
                left = self.visit(node.target)
            case _:
                left = astfri.UnknownExpr()

        return astfri.ExpressionStmt(
            expression=astfri.BinOpExpr(
                operator=operators.get_aug_assign_operator(node.op),
                left=left,
                right=self.visit(node.value),
            )
        )

    def visit_Assign(self, node: ast.Assign) -> astfri.StmtNode:
        """Translate assignments, tuple swaps, and chained assignments.

        Tuple assignments (x, y = y, x) store right-hand values in temporary
        variables (__temp_N) first so swaps do not overwrite values.
        Chained assignments (x = y = f()) evaluate the right-hand side once
        and reuse the first target for the rest.
        """
        # tuple swap (x, y = y, x) or multi-assign (x, y, z = 1, 2, 3)
        if isinstance(node.targets[0], ast.Tuple) and isinstance(node.value, ast.Tuple):
            targets = node.targets[0].elts
            values = node.value.elts
            tmp_variable_names = [self._get_temp_variable_name() for _ in range(len(values))]
            statements: list[astfri.StmtNode] = []

            # store right-hand values in temporary variables
            for value, var_name in zip(values, tmp_variable_names, strict=True):
                statements.append(
                    self._make_var_def(
                        name=var_name, var_type=astfri.DynamicType(), initializer=self.visit(value)
                    )
                )
            # assign temporary values to target variables
            for target, tmp_var_name in zip(targets, tmp_variable_names, strict=True):
                var_name = target.id if isinstance(target, ast.Name) else "unknown"
                statements.append(
                    self._make_var_assign_or_def(
                        name=var_name,
                        var_type=astfri.DynamicType(),
                        initializer=self._make_var_ref(name=tmp_var_name),
                    )
                )

            return astfri.CompoundStmt(statements=statements)
        # regular (x = 1) or chained (x = y = 1) assignment
        else:
            first_target = node.targets[0]
            first_name = first_target.id if isinstance(first_target, ast.Name) else "unknown"

            # handle self.x = val
            if isinstance(first_target, ast.Attribute):
                return astfri.ExpressionStmt(
                    expression=astfri.BinOpExpr(
                        operator=astfri.BinOpType.Assign,
                        left=self.visit(first_target),
                        right=self.visit(node.value),
                    )
                )

            first_stmt = self._make_var_assign_or_def(
                name=first_name, var_type=astfri.DynamicType(), initializer=self.visit(node.value)
            )

            if len(node.targets) == 1:
                return first_stmt

            def_stmts: list[astfri.StmtNode] = [first_stmt]
            for target in node.targets[1:]:
                var_name = target.id if isinstance(target, ast.Name) else "unknown"
                def_stmts.append(
                    self._make_var_assign_or_def(
                        name=var_name,
                        var_type=astfri.DynamicType(),
                        initializer=self._make_var_ref(name=first_name),
                    )
                )

            return astfri.CompoundStmt(statements=def_stmts)

    def visit_Return(self, node: ast.Return) -> astfri.ReturnStmt:
        value = node.value
        if value is None or (isinstance(value, ast.Constant) and value.value is None):
            return astfri.ReturnStmt(value=None)

        return astfri.ReturnStmt(value=self.visit(node.value) if node.value else None)

    def visit_FunctionDef(self, node: ast.FunctionDef) -> astfri.FunctionDefStmt:
        return self._make_function_def(node)

    def visit_If(self, node: ast.If) -> astfri.IfStmt:
        before = self.defined_vars[-1].copy()
        if_true = astfri.CompoundStmt(statements=[self.visit(stmt) for stmt in node.body])
        after_true = self.defined_vars[-1]

        # A variable counts as defined after `if` only if it is defined in BOTH branches.
        if node.orelse:
            self.defined_vars[-1] = before.copy()
            or_else = astfri.CompoundStmt(statements=[self.visit(s) for s in node.orelse])
            after_false = self.defined_vars[-1]
            self.defined_vars[-1] = after_true & after_false
        else:
            or_else = None
            self.defined_vars[-1] = before

        return astfri.IfStmt(
            condition=self.visit(node.test),
            ifTrue=if_true,
            ifFalse=or_else,
        )

    def visit_Match(self, node: ast.Match) -> astfri.SwitchStmt:
        subject: astfri.ExprNode = self.visit(node.subject)
        body_stmts: list[astfri.StmtNode] = []

        before = self.defined_vars[-1].copy()
        branch_results: list[set[str]] = []
        has_default = False

        # Keep only variables defined in every case (and only when default case exists)
        for case in node.cases:
            self.defined_vars[-1] = before.copy()

            body_stmts.append(self.visit(case))

            prefix_stmts: list[astfri.StmtNode] = []
            if isinstance(case.pattern, ast.MatchAs) and case.pattern.name is not None:
                prefix_stmts.append(
                    self._make_var_assign_or_def(
                        name=case.pattern.name,
                        var_type=astfri.DynamicType(),
                        initializer=subject,
                    )
                )

            case_stmts: list[astfri.StmtNode] = prefix_stmts + [self.visit(s) for s in case.body]

            if case.guard is not None:
                body_stmts.append(
                    astfri.IfStmt(
                        condition=self.visit(case.guard),
                        ifTrue=astfri.CompoundStmt(statements=case_stmts),
                        ifFalse=None,
                    )
                )
            else:
                if isinstance(case.pattern, ast.MatchAs) and case.pattern.pattern is None:
                    has_default = True
                body_stmts.extend(case_stmts)

            if not isinstance(body_stmts[-1], (astfri.ReturnStmt, astfri.BreakStmt)):
                body_stmts.append(astfri.BreakStmt())

            branch_results.append(self.defined_vars[-1])

        self.defined_vars[-1] = (
            branch_results[0].intersection(*branch_results[1:]) if has_default else before
        )

        return astfri.SwitchStmt(
            expr=subject,
            body=astfri.CompoundStmt(statements=body_stmts),
        )

    def visit_match_case(self, node: ast.match_case) -> astfri.CaseStmt | astfri.DefaultCaseStmt:
        pattern = node.pattern
        if isinstance(pattern, ast.MatchAs):
            if pattern.pattern is None:
                return astfri.DefaultCaseStmt()
            pattern = pattern.pattern

        if isinstance(pattern, ast.MatchOr):
            exprs = self.visit_MatchOr(pattern)
        else:
            expr: astfri.ExprNode = self.visit(pattern)
            exprs = [expr]

        return astfri.CaseStmt(exprs=exprs)

    def visit_MatchOr(self, node: ast.MatchOr) -> list[astfri.ExprNode]:
        return [self.visit(p) for p in node.patterns]

    def visit_While(self, node: ast.While) -> astfri.WhileStmt:
        # Loop body may run zero times, so restore `defined_vars` after visiting it.
        before = self.defined_vars[-1].copy()
        body = astfri.CompoundStmt(statements=[self.visit(s) for s in node.body])
        self.defined_vars[-1] = before

        return astfri.WhileStmt(
            condition=self.visit(node.test),
            body=body,
        )

    def visit_MatchValue(self, node: ast.MatchValue) -> astfri.ExprNode:
        return self.visit(node.value)

    def visit_MatchSingleton(self, node: ast.MatchSingleton) -> astfri.ExprNode:
        if node.value is None:
            return astfri.NullLitExpr()

        return astfri.BoolLitExpr(value=node.value)

    def visit_For(self, node: ast.For) -> astfri.ForEachStmt | astfri.ForStmt:
        """Map `for ... in range()` to `ForStmt` and other loops to `ForEachStmt`."""
        var_name = node.target.id if isinstance(node.target, ast.Name) else "unknown"
        variable = astfri.LocalVarDefStmt(
            name=var_name, type=astfri.DynamicType(), initializer=None
        )

        # Loop body may run zero times, so restore `defined_vars` after visiting it.
        before = self.defined_vars[-1].copy()
        self.defined_vars[-1].add(var_name)
        body = astfri.CompoundStmt(statements=[self.visit(s) for s in node.body])
        self.defined_vars[-1] = before

        if (
            isinstance(node.iter, ast.Call)
            and isinstance(node.iter.func, ast.Name)
            and node.iter.func.id == "range"
            and 1 <= len(node.iter.args) <= 3
            and not node.iter.keywords
        ):
            args = node.iter.args
            start = astfri.IntLitExpr(value=0)
            stop = astfri.IntLitExpr(value=0)
            step = astfri.IntLitExpr(value=1)
            match len(args):
                case 1:
                    stop = self.visit(args[0])
                case 2:
                    start = self.visit(node=args[0])
                    stop = self.visit(node=args[1])
                case 3:
                    start = self.visit(node=args[0])
                    stop = self.visit(node=args[1])
                    step = self.visit(node=args[2])
                case _:
                    # default case handled in condition: and 1 <= len(node.iter.args) <= 3
                    pass

            variable.initializer = start
            variable.type = astfri.IntType()

            is_negative_step = (
                isinstance(step, astfri.UnaryOpExpr) and step.operator == astfri.UnaryOpType.Minus
            )
            cond_op = astfri.BinOpType.Greater if is_negative_step else astfri.BinOpType.Less
            return astfri.ForStmt(
                init=variable,
                step=astfri.ExpressionStmt(
                    expression=astfri.BinOpExpr(
                        operator=astfri.BinOpType.AddAssign,
                        left=astfri.LocalVarRefExpr(var_name),
                        right=step,
                    )
                ),
                condition=astfri.BinOpExpr(
                    operator=cond_op,
                    left=astfri.LocalVarRefExpr(var_name),
                    right=stop,
                ),
                body=body,
            )

        return astfri.ForEachStmt(
            var=variable,
            container=self.visit(node.iter),
            body=body,
        )

    def visit_Break(self, node: ast.Break) -> astfri.BreakStmt:
        return astfri.BreakStmt()

    def visit_Continue(self, node: ast.Continue) -> astfri.ContinueStmt:
        return astfri.ContinueStmt()

    def visit_Pass(self, node: ast.Pass) -> astfri.CompoundStmt:
        return astfri.CompoundStmt(statements=[])

    def visit_Raise(self, node: ast.Raise) -> astfri.ThrowStmt:
        return astfri.ThrowStmt(expression=self.visit(node.exc) if node.exc is not None else None)

    def visit_ExceptHandler(self, node: ast.ExceptHandler) -> astfri.CatchStmt:
        before = self.defined_vars[-1].copy()
        if node.name is not None:
            self.defined_vars[-1].add(node.name)

        body = astfri.CompoundStmt([self.visit(s) for s in node.body])
        self.defined_vars[-1] = before

        if node.type is None and node.name is None:
            param = None
        else:
            param = astfri.LocalVarDefStmt(
                name=node.name if node.name is not None else "",
                type=self._map_type(node.type),
                initializer=None,
            )

        return astfri.CatchStmt(param=param, body=body)

    def visit_Try(self, node: ast.Try) -> astfri.TryStmt:
        before = self.defined_vars[-1].copy()
        body = astfri.CompoundStmt([self.visit(s) for s in node.body])

        catches: list[astfri.CatchStmt] = []

        for handler in node.handlers:
            self.defined_vars[-1] = before.copy()
            catches.append(self.visit(handler))

        self.defined_vars[-1] = before.copy()

        if node.finalbody:
            finally_body = astfri.CompoundStmt([self.visit(s) for s in node.finalbody])
        else:
            finally_body = None

        return astfri.TryStmt(body=body, catches=catches, finally_body=finally_body)
