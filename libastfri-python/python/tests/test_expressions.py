import unittest

from tests.helpers import parse


class TestExpressions(unittest.TestCase):
    maxDiff = None

    def test_literals(self):
        res = parse('1\n3.14\nTrue\n"hi"\nNone')
        exprs = [s["expression"] for s in res["content"]]
        self.assertEqual(
            exprs,
            [
                {"node": "IntLitExpr", "value": 1},
                {"node": "FloatLitExpr", "value": 3.14},
                {"node": "BoolLitExpr", "value": True},
                {"node": "StringLitExpr", "value": "hi"},
                {"node": "NullLitExpr"},
            ],
        )

    def test_bin_op(self):
        res = parse("1 + 2")
        self.assertEqual(
            res["content"][0]["expression"],
            {
                "node": "BinOpExpr",
                "operator": "+",
                "left": {"node": "IntLitExpr", "value": 1},
                "right": {"node": "IntLitExpr", "value": 2},
            },
        )

    def test_bool_op(self):
        res = parse("True and False or True")
        expr = res["content"][0]["expression"]
        self.assertEqual(expr["node"], "BinOpExpr")
        self.assertEqual(expr["operator"], "||")

    def test_unary_op(self):
        res = parse("-5\nnot True")
        exprs = [s["expression"] for s in res["content"]]
        self.assertEqual(
            exprs,
            [
                {
                    "node": "UnaryOpExpr",
                    "operator": "-",
                    "argument": {"node": "IntLitExpr", "value": 5},
                },
                {
                    "node": "UnaryOpExpr",
                    "operator": "!",
                    "argument": {"node": "BoolLitExpr", "value": True},
                },
            ],
        )

    def test_compare_simple(self):
        res = parse("1 < 2\n1 <= 2\n1 > 2\n1 >= 2\n1 == 2\n1 != 2")
        exprs = [s["expression"] for s in res["content"]]
        expected_ops = ["<", "<=", ">", ">=", "==", "!="]
        self.assertEqual(
            exprs,
            [
                {
                    "node": "BinOpExpr",
                    "operator": op,
                    "left": {"node": "IntLitExpr", "value": 1},
                    "right": {"node": "IntLitExpr", "value": 2},
                }
                for op in expected_ops
            ],
        )

    def test_compare_chained(self):
        res = parse("1 < x <= 10")
        self.assertEqual(
            res["content"][0]["expression"],
            {
                "node": "BinOpExpr",
                "operator": "&&",
                "left": {
                    "node": "BinOpExpr",
                    "operator": "<",
                    "left": {"node": "IntLitExpr", "value": 1},
                    "right": {"node": "GlobalVarRefExpr", "name": "x"},
                },
                "right": {
                    "node": "BinOpExpr",
                    "operator": "<=",
                    "left": {"node": "GlobalVarRefExpr", "name": "x"},
                    "right": {"node": "IntLitExpr", "value": 10},
                },
            },
        )

    def test_compare_in_function_scope(self):
        res = parse("""
            def check(a, b):
                return a < b
        """)
        ret_val = res["functions"][0]["body"]["statements"][0]["value"]
        self.assertEqual(
            ret_val,
            {
                "node": "BinOpExpr",
                "operator": "<",
                "left": {"node": "ParamVarRefExpr", "name": "a"},
                "right": {"node": "ParamVarRefExpr", "name": "b"},
            },
        )

    def test_if_expr_simple(self):
        res = parse("x = 1 if True else 2")
        self.assertEqual(
            res["globals"][0]["initializer"],
            {
                "node": "IfExpr",
                "condition": {"node": "BoolLitExpr", "value": True},
                "ifTrue": {"node": "IntLitExpr", "value": 1},
                "ifFalse": {"node": "IntLitExpr", "value": 2},
            },
        )

    def test_if_expr_in_function_scope(self):
        res = parse("""
            def max_val(a, b):
                return a if a > b else b
        """)
        ret_val = res["functions"][0]["body"]["statements"][0]["value"]
        self.assertEqual(
            ret_val,
            {
                "node": "IfExpr",
                "condition": {
                    "node": "BinOpExpr",
                    "operator": ">",
                    "left": {"node": "ParamVarRefExpr", "name": "a"},
                    "right": {"node": "ParamVarRefExpr", "name": "b"},
                },
                "ifTrue": {"node": "ParamVarRefExpr", "name": "a"},
                "ifFalse": {"node": "ParamVarRefExpr", "name": "b"},
            },
        )

    def test_if_expr_nested(self):
        res = parse("x = 1 if a else 2 if b else 3")
        self.assertEqual(
            res["globals"][0]["initializer"],
            {
                "node": "IfExpr",
                "condition": {"node": "GlobalVarRefExpr", "name": "a"},
                "ifTrue": {"node": "IntLitExpr", "value": 1},
                "ifFalse": {
                    "node": "IfExpr",
                    "condition": {"node": "GlobalVarRefExpr", "name": "b"},
                    "ifTrue": {"node": "IntLitExpr", "value": 2},
                    "ifFalse": {"node": "IntLitExpr", "value": 3},
                },
            },
        )

    def test_lambda_simple(self):
        res = parse("f = lambda x: x + 1")
        self.assertEqual(
            res["globals"][0]["initializer"],
            {
                "node": "LambdaExpr",
                "parameters": [
                    {
                        "node": "ParamVarDefStmt",
                        "name": "x",
                        "type": {"node": "DynamicType"},
                        "initializer": None,
                    }
                ],
                "body": {
                    "node": "ReturnStmt",
                    "value": {
                        "node": "BinOpExpr",
                        "operator": "+",
                        "left": {"node": "ParamVarRefExpr", "name": "x"},
                        "right": {"node": "IntLitExpr", "value": 1},
                    },
                },
            },
        )

    def test_lambda_no_params(self):
        res = parse("f = lambda: 42")
        self.assertEqual(
            res["globals"][0]["initializer"],
            {
                "node": "LambdaExpr",
                "parameters": [],
                "body": {
                    "node": "ReturnStmt",
                    "value": {"node": "IntLitExpr", "value": 42},
                },
            },
        )

    def test_lambda_defaults_use_outer_scope(self):
        res = parse("""
            g = 10
            f = lambda x, y=g: x + y
        """)
        lam = res["globals"][1]["initializer"]
        self.assertEqual(lam["node"], "LambdaExpr")
        self.assertEqual(len(lam["parameters"]), 2)
        self.assertIsNone(lam["parameters"][0]["initializer"])
        self.assertEqual(
            lam["parameters"][1]["initializer"],
            {"node": "GlobalVarRefExpr", "name": "g"},
        )
        self.assertEqual(
            lam["body"]["value"],
            {
                "node": "BinOpExpr",
                "operator": "+",
                "left": {"node": "ParamVarRefExpr", "name": "x"},
                "right": {"node": "ParamVarRefExpr", "name": "y"},
            },
        )

    def test_lambda_inside_function_restores_scope(self):
        res = parse("""
            def outer(a):
                fn = lambda x: x + 1
                return a
        """)
        body = res["functions"][0]["body"]["statements"]
        lam = body[0]["initializer"]
        self.assertEqual(lam["node"], "LambdaExpr")
        self.assertEqual(lam["body"]["value"]["left"], {"node": "ParamVarRefExpr", "name": "x"})
        # After leaving the lambda, the scope must be back in `outer`
        self.assertEqual(body[1]["value"], {"node": "ParamVarRefExpr", "name": "a"})
