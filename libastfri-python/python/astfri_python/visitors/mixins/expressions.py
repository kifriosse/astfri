import ast
import sys
from typing import TYPE_CHECKING

import astfri_python.models.nodes as astfri
from astfri_python.models.base import ExprNode
from astfri_python.utils import operators

if TYPE_CHECKING:
    from astfri_python.visitors.base_visitor import BaseASTVisitor

    _Base = BaseASTVisitor
else:
    _Base = object


class ExpressionVisitorMixin(_Base):
    def visit_BinOp(self, node: ast.BinOp) -> astfri.BinOpExpr:
        operator = operators.get_bin_operator(node.op)
        return astfri.BinOpExpr(
            left=self.visit(node.left), right=self.visit(node.right), operator=operator
        )

    def visit_BoolOp(self, node: ast.BoolOp) -> astfri.BinOpExpr:
        operator = operators.get_bool_operator(node.op)

        result = self.visit(node.values[0])
        for value in node.values[1:]:
            result = astfri.BinOpExpr(operator=operator, left=result, right=self.visit(value))
        return result

    def visit_UnaryOp(self, node: ast.UnaryOp) -> astfri.UnaryOpExpr:
        operator = operators.get_unary_operator(node.op)

        return astfri.UnaryOpExpr(operator=operator, argument=self.visit(node.operand))

    def visit_Constant(
        self, node: ast.Constant
    ) -> astfri.LiteralExpr | astfri.NullLitExpr | astfri.UnknownExpr:
        val = node.value
        if val is None:
            return astfri.NullLitExpr()
        elif isinstance(val, bool):
            return astfri.BoolLitExpr(value=val)
        elif isinstance(val, int):
            return astfri.IntLitExpr(value=val)
        elif isinstance(val, float):
            return astfri.FloatLitExpr(value=val)
        elif isinstance(val, str):
            return astfri.StringLitExpr(value=val)
        else:
            print(f"Constant: Unknown constant type {type(val)}", file=sys.stderr)
            return astfri.UnknownExpr()

    def visit_Name(
        self, node: ast.Name
    ) -> astfri.VarRefExpr | astfri.UnknownExpr | astfri.ThisExpr:
        # reading a variable value (load)
        if isinstance(node.ctx, ast.Load):
            if node.id == "self":
                return astfri.ThisExpr()
            return self._make_var_ref(node.id)

        return astfri.UnknownExpr()

    def visit_Expr(self, node: ast.Expr) -> astfri.ExpressionStmt:
        return astfri.ExpressionStmt(expression=self.visit(node.value))

    def visit_Call(
        self, node: ast.Call
    ) -> astfri.FunctionCallExpr | astfri.BaseExpr | astfri.MethodCallExpr:
        name = node.func.id if isinstance(node.func, ast.Name) else "unknown"

        # super()
        if name == "super":
            return astfri.BaseExpr()

        args: list[ExprNode] = [self.visit(arg) for arg in node.args]
        args.extend(
            [
                astfri.NamedParamExpr(name=arg.arg, expr=self.visit(arg.value))
                if arg.arg is not None
                else astfri.UnknownExpr()
                for arg in node.keywords
            ]
        )

        # method call obj.foo(...)
        if isinstance(node.func, ast.Attribute):
            return astfri.MethodCallExpr(
                owner=self.visit(node.func.value), name=node.func.attr, arguments=args
            )

        return astfri.FunctionCallExpr(name=name, arguments=args)

    def visit_Compare(self, node: ast.Compare) -> astfri.BinOpExpr:
        left: ExprNode = self.visit(node.left)
        comparisons: list[astfri.BinOpExpr] = []

        for op, comparator in zip(node.ops, node.comparators, strict=True):
            right: ExprNode = self.visit(comparator)
            comparisons.append(
                astfri.BinOpExpr(
                    operator=operators.get_compare_operator(op),
                    left=left,
                    right=right,
                )
            )
            left = right

        result = comparisons[0]
        for comp in comparisons[1:]:
            result = astfri.BinOpExpr(
                operator=astfri.BinOpType.LogicalAnd,
                left=result,
                right=comp,
            )
        return result

    def visit_IfExp(self, node: ast.IfExp) -> astfri.IfExpr:
        return astfri.IfExpr(
            condition=self.visit(node.test),
            ifTrue=self.visit(node.body),
            ifFalse=self.visit(node.orelse),
        )

    def visit_Lambda(self, node: ast.Lambda) -> astfri.LambdaExpr:
        params, param_names = self._extract_params(node.args, skip_first_param=False)

        self._enter_scope("lambda", node.lineno)
        self.defined_vars[-1].update(param_names)
        try:
            statements = astfri.ReturnStmt(value=self.visit(node.body))
        finally:
            self._exit_scope()

        return astfri.LambdaExpr(parameters=params, body=statements)
