from dataclasses import asdict, dataclass, field
from typing import Any


@dataclass
class ASTNode:
    """Base class for all ASTFRI JSON nodes.

    Automatically sets the `node` field to the subclass name so `to_dict()`
    produces dictionaries tagged with ASTFRI node type.
    """

    node: str = field(init=False)

    def to_dict(self) -> dict[Any, Any]:
        return asdict(self)

    def __post_init__(self) -> None:
        object.__setattr__(self, "node", self.__class__.__name__)


@dataclass
class TypeNode(ASTNode):
    pass


@dataclass
class ExprNode(ASTNode):
    pass


@dataclass
class StmtNode(ASTNode):
    pass
