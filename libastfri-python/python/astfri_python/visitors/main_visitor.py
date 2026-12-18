from astfri_python.visitors.base_visitor import BaseASTVisitor
from astfri_python.visitors.mixins.classes import ClassVisitorMixin
from astfri_python.visitors.mixins.expressions import ExpressionVisitorMixin
from astfri_python.visitors.mixins.statements import StatementVisitorMixin


class Visitor(ExpressionVisitorMixin, StatementVisitorMixin, ClassVisitorMixin, BaseASTVisitor):
    """Main Python to ASTFRI visitor.

    Combines expression, statement and class visitor mixins on top of
    BaseASTVisitor, which provides scope tracking and shared helpers.
    """

    def __init__(self, code: str) -> None:
        super().__init__(code)
