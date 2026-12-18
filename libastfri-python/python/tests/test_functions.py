import unittest

from tests.helpers import parse


class TestFunctions(unittest.TestCase):
    maxDiff = None

    def test_function_no_params_no_annotations(self):
        res = parse("""
            def greet():
                x = 1
        """)
        self.assertEqual(
            res["functions"][0],
            {
                "node": "FunctionDefStmt",
                "name": "greet",
                "parameters": [],
                "return_type": {"node": "DynamicType"},
                "body": {
                    "node": "CompoundStmt",
                    "statements": [
                        {
                            "node": "LocalVarDefStmt",
                            "name": "x",
                            "type": {"node": "DynamicType"},
                            "initializer": {"node": "IntLitExpr", "value": 1},
                        }
                    ],
                },
            },
        )

    def test_function_void_return_and_empty_return(self):
        res = parse("""
            def log(msg: str) -> None:
                if msg:
                    return
                return None
        """)
        fn = res["functions"][0]
        self.assertEqual(fn["return_type"], {"node": "VoidType"})
        self.assertEqual(
            fn["parameters"],
            [
                {
                    "node": "ParamVarDefStmt",
                    "name": "msg",
                    "type": {"node": "UserType", "name": "str"},
                    "initializer": None,
                }
            ],
        )
        body = fn["body"]["statements"]
        self.assertEqual(
            body[0]["ifTrue"]["statements"][0],
            {"node": "ReturnStmt", "value": None},
        )
        self.assertEqual(body[1], {"node": "ReturnStmt", "value": None})

    def test_function_mixed_params_and_defaults(self):
        res = parse("""
            def create_user(username: str, age=18, active: bool = True):
                return username
        """)
        fn = res["functions"][0]
        self.assertEqual(fn["return_type"], {"node": "DynamicType"})
        self.assertEqual(
            fn["parameters"],
            [
                {
                    "node": "ParamVarDefStmt",
                    "name": "username",
                    "type": {"node": "UserType", "name": "str"},
                    "initializer": None,
                },
                {
                    "node": "ParamVarDefStmt",
                    "name": "age",
                    "type": {"node": "DynamicType"},
                    "initializer": {"node": "IntLitExpr", "value": 18},
                },
                {
                    "node": "ParamVarDefStmt",
                    "name": "active",
                    "type": {"node": "BoolType"},
                    "initializer": {"node": "BoolLitExpr", "value": True},
                },
            ],
        )

    def test_call_positional_args(self):
        res = parse('foo(1, "hi")')
        self.assertEqual(
            res["content"][0]["expression"],
            {
                "node": "FunctionCallExpr",
                "name": "foo",
                "arguments": [
                    {"node": "IntLitExpr", "value": 1},
                    {"node": "StringLitExpr", "value": "hi"},
                ],
            },
        )

    def test_call_named_params_only(self):
        res = parse('create_user(username="alice", age=30, admin=True)')
        self.assertEqual(
            res["content"][0]["expression"],
            {
                "node": "FunctionCallExpr",
                "name": "create_user",
                "arguments": [
                    {
                        "node": "NamedParamExpr",
                        "name": "username",
                        "expr": {"node": "StringLitExpr", "value": "alice"},
                    },
                    {
                        "node": "NamedParamExpr",
                        "name": "age",
                        "expr": {"node": "IntLitExpr", "value": 30},
                    },
                    {
                        "node": "NamedParamExpr",
                        "name": "admin",
                        "expr": {"node": "BoolLitExpr", "value": True},
                    },
                ],
            },
        )

    def test_call_mixed_positional_and_named_params(self):
        res = parse('foo(2, ahoj="meow")')
        self.assertEqual(
            res["content"][0]["expression"],
            {
                "node": "FunctionCallExpr",
                "name": "foo",
                "arguments": [
                    {"node": "IntLitExpr", "value": 2},
                    {
                        "node": "NamedParamExpr",
                        "name": "ahoj",
                        "expr": {"node": "StringLitExpr", "value": "meow"},
                    },
                ],
            },
        )

    def test_call_named_param_with_expression_and_scopes(self):
        res = parse("""
            def run(a):
                x = 10
                return compute(total=a + x)
        """)
        ret_val = res["functions"][0]["body"]["statements"][1]["value"]
        self.assertEqual(
            ret_val,
            {
                "node": "FunctionCallExpr",
                "name": "compute",
                "arguments": [
                    {
                        "node": "NamedParamExpr",
                        "name": "total",
                        "expr": {
                            "node": "BinOpExpr",
                            "operator": "+",
                            "left": {"node": "ParamVarRefExpr", "name": "a"},
                            "right": {"node": "LocalVarRefExpr", "name": "x"},
                        },
                    }
                ],
            },
        )

    def test_nested_call_with_named_params(self):
        res = parse("outer(1, val=inner(x=2))")
        self.assertEqual(
            res["content"][0]["expression"],
            {
                "node": "FunctionCallExpr",
                "name": "outer",
                "arguments": [
                    {"node": "IntLitExpr", "value": 1},
                    {
                        "node": "NamedParamExpr",
                        "name": "val",
                        "expr": {
                            "node": "FunctionCallExpr",
                            "name": "inner",
                            "arguments": [
                                {
                                    "node": "NamedParamExpr",
                                    "name": "x",
                                    "expr": {"node": "IntLitExpr", "value": 2},
                                }
                            ],
                        },
                    },
                ],
            },
        )

    def test_method_call_with_named_params(self):
        res = parse("""
            def run(obj):
                obj.send(1, msg="ok")
        """)
        call_expr = res["functions"][0]["body"]["statements"][0]["expression"]
        self.assertEqual(
            call_expr,
            {
                "node": "MethodCallExpr",
                "owner": {"node": "ParamVarRefExpr", "name": "obj"},
                "name": "send",
                "arguments": [
                    {"node": "IntLitExpr", "value": 1},
                    {
                        "node": "NamedParamExpr",
                        "name": "msg",
                        "expr": {"node": "StringLitExpr", "value": "ok"},
                    },
                ],
            },
        )

    def test_call_kwargs_unpacking_fallback(self):
        res = parse("""
            data = 1
            foo(**data)
        """)
        self.assertEqual(
            res["content"][0]["expression"],
            {
                "node": "FunctionCallExpr",
                "name": "foo",
                "arguments": [{"node": "UnknownExpr"}],
            },
        )

    def test_function_all_param_kinds(self):
        res = parse("""
            def foo(a: int, /, b=1, *args, c: str, d=2, **kwargs):
                return a
        """)
        fn = res["functions"][0]
        self.assertEqual(
            fn["parameters"],
            [
                {
                    "node": "ParamVarDefStmt",
                    "name": "a",
                    "type": {"node": "IntType"},
                    "initializer": None,
                },
                {
                    "node": "ParamVarDefStmt",
                    "name": "b",
                    "type": {"node": "DynamicType"},
                    "initializer": {"node": "IntLitExpr", "value": 1},
                },
                {
                    "node": "ParamVarDefStmt",
                    "name": "*args",
                    "type": {"node": "DynamicType"},
                    "initializer": None,
                },
                {
                    "node": "ParamVarDefStmt",
                    "name": "c",
                    "type": {"node": "UserType", "name": "str"},
                    "initializer": None,
                },
                {
                    "node": "ParamVarDefStmt",
                    "name": "d",
                    "type": {"node": "DynamicType"},
                    "initializer": {"node": "IntLitExpr", "value": 2},
                },
                {
                    "node": "ParamVarDefStmt",
                    "name": "**kwargs",
                    "type": {"node": "DynamicType"},
                    "initializer": None,
                },
            ],
        )

    def test_function_vararg_kwarg_reassignment_uses_param_ref(self):
        res = parse("""
            def foo(*args, **kwargs):
                args = 1
                kwargs = 2
        """)
        body = res["functions"][0]["body"]["statements"]
        self.assertEqual(
            body[0],
            {
                "node": "ExpressionStmt",
                "expression": {
                    "node": "BinOpExpr",
                    "operator": "=",
                    "left": {"node": "ParamVarRefExpr", "name": "args"},
                    "right": {"node": "IntLitExpr", "value": 1},
                },
            },
        )
        self.assertEqual(
            body[1],
            {
                "node": "ExpressionStmt",
                "expression": {
                    "node": "BinOpExpr",
                    "operator": "=",
                    "left": {"node": "ParamVarRefExpr", "name": "kwargs"},
                    "right": {"node": "IntLitExpr", "value": 2},
                },
            },
        )

    def test_lambda_vararg_and_kwonly_params(self):
        res = parse("f = lambda a, /, *args, b=1, **kwargs: a")
        lam = res["globals"][0]["initializer"]
        self.assertEqual(
            lam["parameters"],
            [
                {
                    "node": "ParamVarDefStmt",
                    "name": "a",
                    "type": {"node": "DynamicType"},
                    "initializer": None,
                },
                {
                    "node": "ParamVarDefStmt",
                    "name": "*args",
                    "type": {"node": "DynamicType"},
                    "initializer": None,
                },
                {
                    "node": "ParamVarDefStmt",
                    "name": "b",
                    "type": {"node": "DynamicType"},
                    "initializer": {"node": "IntLitExpr", "value": 1},
                },
                {
                    "node": "ParamVarDefStmt",
                    "name": "**kwargs",
                    "type": {"node": "DynamicType"},
                    "initializer": None,
                },
            ],
        )
