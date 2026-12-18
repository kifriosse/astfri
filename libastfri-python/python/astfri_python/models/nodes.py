from __future__ import annotations

from dataclasses import dataclass

from astfri_python.models.base import ExprNode, StmtNode, TypeNode
from astfri_python.models.enums import (
    AccessModifierType,
    BinOpType,
    StaticityType,
    UnaryOpType,
    VirtualityType,
)


@dataclass
class DynamicType(TypeNode):
    pass


@dataclass
class IntType(TypeNode):
    pass


@dataclass
class FloatType(TypeNode):
    pass


@dataclass
class BoolType(TypeNode):
    pass


@dataclass
class VoidType(TypeNode):
    pass


@dataclass
class UserType(TypeNode):
    name: str


@dataclass
class IndirectionType(TypeNode):
    indirect: TypeNode


@dataclass
class ClassType(TypeNode):
    name: str


@dataclass
class InterfaceType(TypeNode):
    name: str


@dataclass
class IncompleteType(TypeNode):
    name: str


@dataclass
class UnknownType(TypeNode):
    pass


# EXPRESSIONS


@dataclass
class LiteralExpr(ExprNode):
    value = NotImplemented

    def __post_init__(self):
        super().__post_init__()
        if self.value is NotImplemented:
            raise NotImplementedError("value field type is not defined")


@dataclass
class BoolLitExpr(LiteralExpr):
    value: bool


@dataclass
class IntLitExpr(LiteralExpr):
    value: int


@dataclass
class FloatLitExpr(LiteralExpr):
    value: float


@dataclass
class StringLitExpr(LiteralExpr):
    value: str


@dataclass
class NullLitExpr(ExprNode):
    pass


@dataclass
class UnknownExpr(ExprNode):
    pass


@dataclass
class ThisExpr(ExprNode):
    pass


@dataclass
class BaseExpr(ExprNode):
    pass


@dataclass
class FunctionCallExpr(ExprNode):
    name: str
    arguments: list[ExprNode]


@dataclass
class NamedParamExpr(ExprNode):
    name: str
    expr: ExprNode


@dataclass
class MethodCallExpr(ExprNode):
    owner: ExprNode
    name: str
    arguments: list[ExprNode]


@dataclass
class BinOpExpr(ExprNode):
    operator: BinOpType
    left: ExprNode
    right: ExprNode


@dataclass
class UnaryOpExpr(ExprNode):
    operator: UnaryOpType
    argument: ExprNode


@dataclass
class VarRefExpr(ExprNode):
    name: str


@dataclass
class ParamVarRefExpr(VarRefExpr):
    pass


@dataclass
class LocalVarRefExpr(VarRefExpr):
    pass


@dataclass
class GlobalVarRefExpr(VarRefExpr):
    pass


@dataclass
class MemberVarRefExpr(ExprNode):
    name: str
    owner: ExprNode


@dataclass
class ClassRefExpr(VarRefExpr):
    pass


@dataclass
class IfExpr(ExprNode):
    condition: ExprNode
    ifTrue: ExprNode
    ifFalse: ExprNode


@dataclass
class LambdaExpr(ExprNode):
    parameters: list[ParamVarDefStmt]
    body: StmtNode


# STATEMENTS


@dataclass
class UnknownStmt(StmtNode):
    pass


@dataclass
class ExpressionStmt(StmtNode):
    expression: ExprNode


@dataclass
class CompoundStmt(StmtNode):
    statements: list[StmtNode]


@dataclass
class ReturnStmt(StmtNode):
    value: ExprNode | None


@dataclass
class VarDefStmt(StmtNode):
    name: str
    type: TypeNode
    initializer: ExprNode | None


@dataclass
class GlobalVarDefStmt(VarDefStmt):
    pass


@dataclass
class LocalVarDefStmt(VarDefStmt):
    pass


@dataclass
class ParamVarDefStmt(VarDefStmt):
    pass


@dataclass
class MemberVarDefStmt(VarDefStmt):
    access: AccessModifierType
    staticity: StaticityType


@dataclass
class FunctionDefStmt(StmtNode):
    name: str
    parameters: list[ParamVarDefStmt]
    return_type: TypeNode
    body: CompoundStmt


@dataclass
class MethodDefStmt(StmtNode):
    owner: str
    func: FunctionDefStmt
    access: AccessModifierType
    virtuality: VirtualityType
    staticity: StaticityType


@dataclass
class BaseInitializerStmt(StmtNode):
    type: ClassType
    arguments: list[ExprNode]


@dataclass
class SelfInitializerStmt(StmtNode):
    args: list[ExprNode]


@dataclass
class MemberInitializerStmt(StmtNode):
    member: MemberVarDefStmt
    args: list[ExprNode]


@dataclass
class ConstructorDefStmt(StmtNode):
    owner: str
    parameters: list[ParamVarDefStmt]
    base_initializers: list[BaseInitializerStmt]
    selfInitializers: list[SelfInitializerStmt]
    memberInitializers: list[MemberInitializerStmt]
    body: CompoundStmt
    access: AccessModifierType


@dataclass
class DestructorDefStmt(StmtNode):
    owner: str
    body: CompoundStmt


@dataclass
class GenericParam(StmtNode):
    constraint: str
    name: str


@dataclass
class InterfaceDefStmt(StmtNode):
    type: InterfaceType
    methods: list[MethodDefStmt]
    generic_parameters: list[GenericParam]
    bases: list[InterfaceType]
    incompleteBases: list[IncompleteType]


@dataclass
class ClassDefStmt(StmtNode):
    type: ClassType
    attributes: list[MemberVarDefStmt]
    constructors: list[ConstructorDefStmt]
    destructors: list[DestructorDefStmt]
    methods: list[MethodDefStmt]
    generic_parameters: list[GenericParam]
    interfaces: list[InterfaceDefStmt]
    bases: list[ClassType]
    incompleteBases: list[IncompleteType]


@dataclass
class ForStmt(StmtNode):
    init: StmtNode
    condition: ExprNode
    step: StmtNode
    body: StmtNode


@dataclass
class ForEachStmt(StmtNode):
    var: LocalVarDefStmt
    container: ExprNode
    body: StmtNode


@dataclass
class IfStmt(StmtNode):
    condition: ExprNode
    ifTrue: StmtNode
    ifFalse: StmtNode | None


@dataclass
class CaseStmt(StmtNode):
    exprs: list[ExprNode]


@dataclass
class DefaultCaseStmt(StmtNode):
    pass


@dataclass
class SwitchStmt(StmtNode):
    expr: ExprNode
    body: CompoundStmt


@dataclass
class WhileStmt(StmtNode):
    condition: ExprNode
    body: StmtNode


@dataclass
class BreakStmt(StmtNode):
    pass


@dataclass
class ContinueStmt(StmtNode):
    pass


@dataclass
class ThrowStmt(StmtNode):
    expression: ExprNode | None


@dataclass
class CatchStmt(StmtNode):
    param: LocalVarDefStmt | None
    body: StmtNode


@dataclass
class TryStmt(StmtNode):
    body: StmtNode
    catches: list[CatchStmt]
    finally_body: StmtNode | None


@dataclass
class TranslationUnit(StmtNode):
    classes: list[ClassDefStmt]
    interfaces: list[StmtNode]
    functions: list[FunctionDefStmt]
    globals: list[GlobalVarDefStmt]
    content: list[StmtNode]
