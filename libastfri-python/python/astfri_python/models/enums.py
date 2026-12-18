from enum import StrEnum


class BinOpType(StrEnum):
    Assign = "="

    # Arithmetic operators
    Add = "+"
    Subtract = "-"
    Multiply = "*"
    Divide = "/"
    FloorDivide = "//"
    Modulo = "%"
    Exponentiation = "**"

    # Comparison operators
    Equal = "=="
    NotEqual = "!="
    Less = "<"
    LessEqual = "<="
    Greater = ">"
    GreaterEqual = ">="

    # Logical operators
    LogicalAnd = "&&"
    LogicalOr = "||"

    # Bitwise operators
    BitShiftRight = ">>"
    BitShiftLeft = "<<"
    BitAnd = "&"
    BitOr = "|"
    BitXor = "^"

    # Compound assignment operators
    AddAssign = "+="
    SubtractAssign = "-="
    MultiplyAssign = "*="
    DivideAssign = "/="
    FloorDivideAssign = "//="
    ModuloAssign = "%="
    ExponentiationAssign = "**="
    BitShiftRightAssign = ">>="
    BitShiftLeftAssign = "<<="
    BitAndAssign = "&="
    BitOrAssign = "|="
    BitXorAssign = "^="


class UnaryOpType(StrEnum):
    LogicalNot = "!"
    Minus = "-"
    Plus = "+"
    BitFlip = "~"


class AccessModifierType(StrEnum):
    UNINITIALIZED = "UNINITIALIZED"
    Public = "public"
    Private = "private"
    Protected = "protected"
    Internal = "internal"


class VirtualityType(StrEnum):
    UNINITIALIZED = "UNINITIALIZED"
    NotVirtual = "NotVirtual"
    Virtual = "Virtual"
    PureVirtual = "PureVirtual"


class StaticityType(StrEnum):
    UNINITIALIZED = "UNINITIALIZED"
    NonStatic = "NonStatic"
    Static = "Static"
