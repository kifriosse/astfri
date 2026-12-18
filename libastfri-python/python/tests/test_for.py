import unittest

from tests.helpers import parse


class TestFor(unittest.TestCase):
    maxDiff = None

    def test_foreach_basic(self):
        res = parse("""
            for x in items:
                y = x
        """)
        stmt = res["content"][0]
        self.assertEqual(stmt["node"], "ForEachStmt")
        self.assertEqual(
            stmt["var"],
            {
                "node": "LocalVarDefStmt",
                "name": "x",
                "type": {"node": "DynamicType"},
                "initializer": None,
            },
        )
        self.assertEqual(stmt["container"], {"node": "GlobalVarRefExpr", "name": "items"})
        self.assertEqual(stmt["body"]["node"], "CompoundStmt")
        self.assertEqual(len(stmt["body"]["statements"]), 1)
        self.assertEqual(
            stmt["body"]["statements"][0]["initializer"],
            {"node": "GlobalVarRefExpr", "name": "x"},
        )

    def test_foreach_inside_function_scopes(self):
        res = parse("""
            def foo(items):
                for x in items:
                    y = x
        """)
        loop = res["functions"][0]["body"]["statements"][0]
        self.assertEqual(loop["node"], "ForEachStmt")
        self.assertEqual(
            loop["var"],
            {
                "node": "LocalVarDefStmt",
                "name": "x",
                "type": {"node": "DynamicType"},
                "initializer": None,
            },
        )
        self.assertEqual(loop["container"], {"node": "ParamVarRefExpr", "name": "items"})
        body_stmt = loop["body"]["statements"][0]
        self.assertEqual(body_stmt["node"], "LocalVarDefStmt")
        self.assertEqual(body_stmt["initializer"], {"node": "LocalVarRefExpr", "name": "x"})

    def test_foreach_over_function_call(self):
        res = parse("""
            def foo():
                for x in get_items():
                    return x
        """)
        loop = res["functions"][0]["body"]["statements"][0]
        self.assertEqual(loop["node"], "ForEachStmt")
        self.assertEqual(loop["var"]["node"], "LocalVarDefStmt")
        self.assertEqual(loop["var"]["name"], "x")
        self.assertEqual(
            loop["container"],
            {
                "node": "FunctionCallExpr",
                "name": "get_items",
                "arguments": [],
            },
        )
        self.assertEqual(
            loop["body"]["statements"][0]["value"],
            {"node": "LocalVarRefExpr", "name": "x"},
        )

    def test_foreach_over_string_literal(self):
        res = parse("""
            for ch in "abc":
                x = ch
        """)
        loop = res["content"][0]
        self.assertEqual(loop["node"], "ForEachStmt")
        self.assertEqual(
            loop["var"],
            {
                "node": "LocalVarDefStmt",
                "name": "ch",
                "type": {"node": "DynamicType"},
                "initializer": None,
            },
        )
        self.assertEqual(loop["container"], {"node": "StringLitExpr", "value": "abc"})

    def test_foreach_nested(self):
        res = parse("""
            def foo(matrix):
                for row in matrix:
                    for val in row:
                        x = val
        """)
        outer = res["functions"][0]["body"]["statements"][0]
        self.assertEqual(outer["node"], "ForEachStmt")
        self.assertEqual(outer["var"]["name"], "row")
        self.assertEqual(outer["container"], {"node": "ParamVarRefExpr", "name": "matrix"})

        inner = outer["body"]["statements"][0]
        self.assertEqual(inner["node"], "ForEachStmt")
        self.assertEqual(inner["var"]["name"], "val")
        self.assertEqual(inner["container"], {"node": "LocalVarRefExpr", "name": "row"})

        assign = inner["body"]["statements"][0]
        self.assertEqual(assign["node"], "LocalVarDefStmt")
        self.assertEqual(assign["initializer"], {"node": "LocalVarRefExpr", "name": "val"})

    def test_foreach_multiple_statements_in_body(self):
        res = parse("""
            def foo(items):
                total = 0
                for x in items:
                    a = x + 1
                    total = total + a
        """)
        loop = res["functions"][0]["body"]["statements"][1]
        stmts = loop["body"]["statements"]
        self.assertEqual(len(stmts), 2)
        self.assertEqual(stmts[0]["node"], "LocalVarDefStmt")
        self.assertEqual(stmts[0]["initializer"]["left"], {"node": "LocalVarRefExpr", "name": "x"})
        self.assertEqual(stmts[1]["node"], "ExpressionStmt")
        self.assertEqual(stmts[1]["expression"]["operator"], "=")
        self.assertEqual(
            stmts[1]["expression"]["left"], {"node": "LocalVarRefExpr", "name": "total"}
        )
        self.assertEqual(
            stmts[1]["expression"]["right"]["right"], {"node": "LocalVarRefExpr", "name": "a"}
        )

    def test_for_range_stop(self):
        res = parse("""
            def foo():
                for i in range(10):
                    x = i
        """)
        loop = res["functions"][0]["body"]["statements"][0]
        self.assertEqual(
            loop,
            {
                "node": "ForStmt",
                "init": {
                    "node": "LocalVarDefStmt",
                    "name": "i",
                    "type": {"node": "IntType"},
                    "initializer": {"node": "IntLitExpr", "value": 0},
                },
                "condition": {
                    "node": "BinOpExpr",
                    "operator": "<",
                    "left": {"node": "LocalVarRefExpr", "name": "i"},
                    "right": {"node": "IntLitExpr", "value": 10},
                },
                "step": {
                    "node": "ExpressionStmt",
                    "expression": {
                        "node": "BinOpExpr",
                        "operator": "+=",
                        "left": {"node": "LocalVarRefExpr", "name": "i"},
                        "right": {"node": "IntLitExpr", "value": 1},
                    },
                },
                "body": {
                    "node": "CompoundStmt",
                    "statements": [
                        {
                            "node": "LocalVarDefStmt",
                            "name": "x",
                            "type": {"node": "DynamicType"},
                            "initializer": {"node": "LocalVarRefExpr", "name": "i"},
                        }
                    ],
                },
            },
        )

    def test_for_range_start_stop(self):
        res = parse("""
            for i in range(2, 10):
                x = i
        """)
        loop = res["content"][0]
        self.assertEqual(loop["node"], "ForStmt")
        self.assertEqual(loop["init"]["initializer"], {"node": "IntLitExpr", "value": 2})
        self.assertEqual(loop["condition"]["operator"], "<")
        self.assertEqual(loop["condition"]["right"], {"node": "IntLitExpr", "value": 10})
        self.assertEqual(
            loop["step"]["expression"]["right"],
            {"node": "IntLitExpr", "value": 1},
        )

    def test_for_range_start_stop_step(self):
        res = parse("""
            for i in range(0, 10, 2):
                x = i
        """)
        loop = res["content"][0]
        self.assertEqual(loop["node"], "ForStmt")
        self.assertEqual(loop["init"]["initializer"], {"node": "IntLitExpr", "value": 0})
        self.assertEqual(loop["condition"]["operator"], "<")
        self.assertEqual(loop["condition"]["right"], {"node": "IntLitExpr", "value": 10})
        self.assertEqual(
            loop["step"]["expression"]["right"],
            {"node": "IntLitExpr", "value": 2},
        )

    def test_for_range_negative_step(self):
        res = parse("""
            for i in range(10, 0, -1):
                x = i
        """)
        loop = res["content"][0]
        self.assertEqual(loop["node"], "ForStmt")
        self.assertEqual(loop["init"]["initializer"], {"node": "IntLitExpr", "value": 10})
        self.assertEqual(loop["condition"]["operator"], ">")
        self.assertEqual(loop["condition"]["right"], {"node": "IntLitExpr", "value": 0})
        self.assertEqual(
            loop["step"]["expression"]["right"],
            {
                "node": "UnaryOpExpr",
                "operator": "-",
                "argument": {"node": "IntLitExpr", "value": 1},
            },
        )

    def test_for_range_with_param_bound_inside_function(self):
        res = parse("""
            def sum_up(n):
                total = 0
                for i in range(n):
                    total = total + i
                return total
        """)
        loop = res["functions"][0]["body"]["statements"][1]
        self.assertEqual(loop["node"], "ForStmt")
        self.assertEqual(loop["condition"]["right"], {"node": "ParamVarRefExpr", "name": "n"})
        self.assertEqual(loop["body"]["statements"][0]["node"], "ExpressionStmt")
        self.assertEqual(
            loop["body"]["statements"][0]["expression"]["right"]["right"],
            {"node": "LocalVarRefExpr", "name": "i"},
        )

    def test_for_range_nested(self):
        res = parse("""
            def pairs(n):
                for i in range(n):
                    for j in range(i, n):
                        x = i + j
        """)
        outer = res["functions"][0]["body"]["statements"][0]
        self.assertEqual(outer["node"], "ForStmt")
        self.assertEqual(outer["init"]["name"], "i")

        inner = outer["body"]["statements"][0]
        self.assertEqual(inner["node"], "ForStmt")
        self.assertEqual(inner["init"]["name"], "j")
        self.assertEqual(inner["init"]["initializer"], {"node": "LocalVarRefExpr", "name": "i"})
        self.assertEqual(inner["condition"]["right"], {"node": "ParamVarRefExpr", "name": "n"})

    def test_for_non_range_call_stays_foreach(self):
        res = parse("""
            for x in custom_range(10):
                y = x
        """)
        loop = res["content"][0]
        self.assertEqual(loop["node"], "ForEachStmt")
        self.assertEqual(loop["container"]["name"], "custom_range")
