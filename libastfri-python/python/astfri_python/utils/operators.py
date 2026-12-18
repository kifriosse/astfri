import ast

from astfri_python.models.enums import BinOpType, UnaryOpType

_BIN_OP_MAP: dict[type[ast.AST], BinOpType] = {
    ast.Add: BinOpType.Add,
    ast.Sub: BinOpType.Subtract,
    ast.Mult: BinOpType.Multiply,
    ast.Div: BinOpType.Divide,
    ast.FloorDiv: BinOpType.FloorDivide,
    ast.Mod: BinOpType.Modulo,
    ast.Pow: BinOpType.Exponentiation,
    ast.RShift: BinOpType.BitShiftRight,
    ast.LShift: BinOpType.BitShiftLeft,
    ast.BitAnd: BinOpType.BitAnd,
    ast.BitOr: BinOpType.BitOr,
    ast.BitXor: BinOpType.BitXor,
}

_COMPARE_MAP: dict[type[ast.AST], BinOpType] = {
    ast.Eq: BinOpType.Equal,
    ast.NotEq: BinOpType.NotEqual,
    ast.Lt: BinOpType.Less,
    ast.LtE: BinOpType.LessEqual,
    ast.Gt: BinOpType.Greater,
    ast.GtE: BinOpType.GreaterEqual,
}

_BOOL_MAP: dict[type[ast.AST], BinOpType] = {
    ast.And: BinOpType.LogicalAnd,
    ast.Or: BinOpType.LogicalOr,
}

_AUG_ASSIGN_MAP: dict[type[ast.AST], BinOpType] = {
    ast.Add: BinOpType.AddAssign,
    ast.Sub: BinOpType.SubtractAssign,
    ast.Mult: BinOpType.MultiplyAssign,
    ast.Div: BinOpType.DivideAssign,
    ast.FloorDiv: BinOpType.FloorDivideAssign,
    ast.Mod: BinOpType.ModuloAssign,
    ast.Pow: BinOpType.ExponentiationAssign,
    ast.RShift: BinOpType.BitShiftRightAssign,
    ast.LShift: BinOpType.BitShiftLeftAssign,
    ast.BitOr: BinOpType.BitOrAssign,
    ast.BitAnd: BinOpType.BitAndAssign,
    ast.BitXor: BinOpType.BitXorAssign,
}

_UNARY_OP_MAP: dict[type[ast.AST], UnaryOpType] = {
    ast.USub: UnaryOpType.Minus,
    ast.UAdd: UnaryOpType.Plus,
    ast.Not: UnaryOpType.LogicalNot,
    ast.Invert: UnaryOpType.BitFlip,
}


def get_bin_operator(op: ast.AST) -> BinOpType:
    res = _BIN_OP_MAP.get(type(op))
    if res is None:
        raise TypeError(f"Unsupported binary operator node: {type(op).__name__}")

    return res


def get_compare_operator(op: ast.AST) -> BinOpType:
    res = _COMPARE_MAP.get(type(op))
    if res is None:
        raise TypeError(f"Unsupported compare operator node: {type(op).__name__}")
    return res


def get_bool_operator(op: ast.AST) -> BinOpType:
    res = _BOOL_MAP.get(type(op))
    if res is None:
        raise TypeError(f"Unsupported bool operator node: {type(op).__name__}")
    return res


def get_aug_assign_operator(op: ast.AST) -> BinOpType:
    res = _AUG_ASSIGN_MAP.get(type(op))
    if res is None:
        raise TypeError(f"Unsupported aug assign operator node: {type(op).__name__}")
    return res


def get_unary_operator(op: ast.AST) -> UnaryOpType:
    res = _UNARY_OP_MAP.get(type(op))
    if res is None:
        raise TypeError(f"Unsupported unary operator node: {type(op).__name__}")
    return res
