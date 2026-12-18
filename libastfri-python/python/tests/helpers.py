import ast
import textwrap
from typing import Any

from astfri_python.visitors.main_visitor import Visitor


def parse(code: str) -> dict[Any, Any]:
    dedented = textwrap.dedent(code)
    tree = ast.parse(dedented)
    return Visitor(dedented).visit(tree).to_dict()
