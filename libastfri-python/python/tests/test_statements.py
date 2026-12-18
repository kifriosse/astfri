import unittest

from tests.helpers import parse


class TestStatements(unittest.TestCase):
    maxDiff = None

    def test_simple_assign(self):
        res = parse("x = 1")
        self.assertEqual(
            res["globals"][0],
            {
                "node": "GlobalVarDefStmt",
                "name": "x",
                "type": {"node": "DynamicType"},
                "initializer": {"node": "IntLitExpr", "value": 1},
            },
        )

    def test_chained_assign_calls_func_once(self):
        res = parse("x = y = f()")
        self.assertEqual(
            res["content"][0],
            {
                "node": "CompoundStmt",
                "statements": [
                    {
                        "node": "GlobalVarDefStmt",
                        "name": "x",
                        "type": {"node": "DynamicType"},
                        "initializer": {"node": "FunctionCallExpr", "name": "f", "arguments": []},
                    },
                    {
                        "node": "GlobalVarDefStmt",
                        "name": "y",
                        "type": {"node": "DynamicType"},
                        "initializer": {"node": "GlobalVarRefExpr", "name": "x"},
                    },
                ],
            },
        )

    def test_swap(self):
        res = parse("x, y = y, x")
        stmts = res["content"][0]["statements"]
        self.assertEqual([s["name"] for s in stmts], ["__temp_1", "__temp_2", "x", "y"])
        self.assertEqual(stmts[2]["initializer"], {"node": "GlobalVarRefExpr", "name": "__temp_1"})
        self.assertEqual(stmts[3]["initializer"], {"node": "GlobalVarRefExpr", "name": "__temp_2"})

    def test_ann_assign(self):
        res = parse("x: int = 5")
        self.assertEqual(
            res["globals"][0],
            {
                "node": "GlobalVarDefStmt",
                "name": "x",
                "type": {"node": "IntType"},
                "initializer": {"node": "IntLitExpr", "value": 5},
            },
        )

    def test_function_def_and_return(self):
        res = parse("""
            def add(a: int, b: int = 1) -> int:
                return a + b
        """)
        fn = res["functions"][0]
        self.assertEqual(fn["node"], "FunctionDefStmt")
        self.assertEqual(fn["name"], "add")
        self.assertEqual(fn["return_type"], {"node": "IntType"})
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
                    "type": {"node": "IntType"},
                    "initializer": {"node": "IntLitExpr", "value": 1},
                },
            ],
        )
        self.assertEqual(fn["body"]["statements"][0]["node"], "ReturnStmt")

    def test_if_else(self):
        res = parse("""
            if True:
                x = 1
            else:
                x = 2
        """)
        stmt = res["content"][0]
        self.assertEqual(stmt["node"], "IfStmt")
        self.assertEqual(stmt["condition"], {"node": "BoolLitExpr", "value": True})
        self.assertIsNotNone(stmt["ifTrue"])
        self.assertIsNotNone(stmt["ifFalse"])

    def test_while(self):
        res = parse("""
            while True:
                x = 1
        """)
        stmt = res["content"][0]
        self.assertEqual(stmt["node"], "WhileStmt")
        self.assertEqual(stmt["condition"], {"node": "BoolLitExpr", "value": True})

    def test_match(self):
        res = parse("""
            match x:
                case 1 | 2:
                    y = 1
                case _:
                    y = 2
        """)
        stmt = res["content"][0]
        self.assertEqual(stmt["node"], "SwitchStmt")
        self.assertEqual(stmt["expr"], {"node": "GlobalVarRefExpr", "name": "x"})
        body = stmt["body"]["statements"]
        self.assertEqual(
            body,
            [
                {
                    "node": "CaseStmt",
                    "exprs": [
                        {"node": "IntLitExpr", "value": 1},
                        {"node": "IntLitExpr", "value": 2},
                    ],
                },
                {
                    "node": "GlobalVarDefStmt",
                    "name": "y",
                    "type": {"node": "DynamicType"},
                    "initializer": {"node": "IntLitExpr", "value": 1},
                },
                {"node": "BreakStmt"},
                {"node": "DefaultCaseStmt"},
                {
                    "node": "GlobalVarDefStmt",
                    "name": "y",
                    "type": {"node": "DynamicType"},
                    "initializer": {"node": "IntLitExpr", "value": 2},
                },
                {"node": "BreakStmt"},
            ],
        )

    def test_match_singletons_and_return_no_extra_break(self):
        res = parse("""
            def check(val):
                match val:
                    case None:
                        return 0
                    case True:
                        return 1
                    case _:
                        x = 2
        """)
        stmt = res["functions"][0]["body"]["statements"][0]
        self.assertEqual(stmt["node"], "SwitchStmt")
        self.assertEqual(stmt["expr"], {"node": "ParamVarRefExpr", "name": "val"})
        body = stmt["body"]["statements"]
        self.assertEqual(
            body,
            [
                {"node": "CaseStmt", "exprs": [{"node": "NullLitExpr"}]},
                {"node": "ReturnStmt", "value": {"node": "IntLitExpr", "value": 0}},
                {"node": "CaseStmt", "exprs": [{"node": "BoolLitExpr", "value": True}]},
                {"node": "ReturnStmt", "value": {"node": "IntLitExpr", "value": 1}},
                {"node": "DefaultCaseStmt"},
                {
                    "node": "LocalVarDefStmt",
                    "name": "x",
                    "type": {"node": "DynamicType"},
                    "initializer": {"node": "IntLitExpr", "value": 2},
                },
                {"node": "BreakStmt"},
            ],
        )

    def test_match_as_and_guard(self):
        res = parse("""
            def classify(val, flag):
                match val:
                    case 1 | 2 as n:
                        return n
                    case 3 if flag:
                        return 30
                    case other:
                        return other
        """)
        stmt = res["functions"][0]["body"]["statements"][0]
        self.assertEqual(stmt["node"], "SwitchStmt")
        body = stmt["body"]["statements"]
        self.assertEqual(
            body,
            [
                {
                    "node": "CaseStmt",
                    "exprs": [
                        {"node": "IntLitExpr", "value": 1},
                        {"node": "IntLitExpr", "value": 2},
                    ],
                },
                {
                    "node": "LocalVarDefStmt",
                    "name": "n",
                    "type": {"node": "DynamicType"},
                    "initializer": {"node": "ParamVarRefExpr", "name": "val"},
                },
                {"node": "ReturnStmt", "value": {"node": "LocalVarRefExpr", "name": "n"}},
                {
                    "node": "CaseStmt",
                    "exprs": [{"node": "IntLitExpr", "value": 3}],
                },
                {
                    "node": "IfStmt",
                    "condition": {"node": "ParamVarRefExpr", "name": "flag"},
                    "ifTrue": {
                        "node": "CompoundStmt",
                        "statements": [
                            {"node": "ReturnStmt", "value": {"node": "IntLitExpr", "value": 30}}
                        ],
                    },
                    "ifFalse": None,
                },
                {"node": "BreakStmt"},
                {"node": "DefaultCaseStmt"},
                {
                    "node": "LocalVarDefStmt",
                    "name": "other",
                    "type": {"node": "DynamicType"},
                    "initializer": {"node": "ParamVarRefExpr", "name": "val"},
                },
                {"node": "ReturnStmt", "value": {"node": "LocalVarRefExpr", "name": "other"}},
            ],
        )

    def test_translation_unit_structure(self):
        res = parse("""
            x = 1

            class Foo:
                pass

            def bar():
                return x

            bar()
        """)
        self.assertEqual(res["node"], "TranslationUnit")
        self.assertEqual(len(res["globals"]), 1)
        self.assertEqual(res["globals"][0]["name"], "x")
        self.assertEqual(len(res["classes"]), 1)
        self.assertEqual(res["classes"][0]["type"]["name"], "Foo")
        self.assertEqual(len(res["functions"]), 1)
        self.assertEqual(res["functions"][0]["name"], "bar")
        self.assertEqual(res["interfaces"], [])
        self.assertEqual(len(res["content"]), 1)
        self.assertEqual(res["content"][0]["node"], "ExpressionStmt")

    def test_translation_unit_empty(self):
        res = parse("")
        self.assertEqual(
            res,
            {
                "node": "TranslationUnit",
                "classes": [],
                "interfaces": [],
                "functions": [],
                "globals": [],
                "content": [],
            },
        )

    def test_translation_unit_preserves_order(self):
        res = parse("""
            a = 1
            def f1():
                return a
            class C1:
                pass
            f1()
            b = 2
            def f2():
                return b
            class C2:
                pass
            f2()
        """)
        self.assertEqual([g["name"] for g in res["globals"]], ["a", "b"])
        self.assertEqual([f["name"] for f in res["functions"]], ["f1", "f2"])
        self.assertEqual([c["type"]["name"] for c in res["classes"]], ["C1", "C2"])
        self.assertEqual([s["expression"]["name"] for s in res["content"]], ["f1", "f2"])

    def test_translation_unit_compound_assign_goes_to_content(self):
        res = parse("""
            a = b = 1
            a, b = b, a
        """)
        self.assertEqual(res["globals"], [])
        self.assertEqual(len(res["content"]), 2)
        self.assertEqual(res["content"][0]["node"], "CompoundStmt")
        self.assertEqual(res["content"][1]["node"], "CompoundStmt")

    def test_aug_assign_global(self):
        res = parse("""
            x = 1
            x += 2
        """)
        self.assertEqual(
            res["content"][0],
            {
                "node": "ExpressionStmt",
                "expression": {
                    "node": "BinOpExpr",
                    "operator": "+=",
                    "left": {"node": "GlobalVarRefExpr", "name": "x"},
                    "right": {"node": "IntLitExpr", "value": 2},
                },
            },
        )

    def test_aug_assign_local_operators(self):
        res = parse("""
            def foo():
                x = 10
                x -= 1
                x *= 2
                x //= 3
                x **= 2
        """)
        body = res["functions"][0]["body"]["statements"]
        expected = [("-=", 1), ("*=", 2), ("//=", 3), ("**=", 2)]
        for stmt, (op, val) in zip(body[1:], expected, strict=True):
            self.assertEqual(
                stmt,
                {
                    "node": "ExpressionStmt",
                    "expression": {
                        "node": "BinOpExpr",
                        "operator": op,
                        "left": {"node": "LocalVarRefExpr", "name": "x"},
                        "right": {"node": "IntLitExpr", "value": val},
                    },
                },
            )

    def test_aug_assign_attribute(self):
        res = parse("""
            class Counter:
                def inc(self):
                    self.count += 1
        """)
        inc_body = res["classes"][0]["methods"][0]["func"]["body"]["statements"]
        self.assertEqual(
            inc_body[0],
            {
                "node": "ExpressionStmt",
                "expression": {
                    "node": "BinOpExpr",
                    "operator": "+=",
                    "left": {
                        "node": "MemberVarRefExpr",
                        "owner": {"node": "ThisExpr"},
                        "name": "count",
                    },
                    "right": {"node": "IntLitExpr", "value": 1},
                },
            },
        )

    def test_break_and_continue_in_while(self):
        res = parse("""
            while x < 10:
                if x == 5:
                    continue
                if x == 8:
                    break
        """)
        loop = res["content"][0]
        self.assertEqual(loop["node"], "WhileStmt")
        self.assertEqual(loop["condition"]["operator"], "<")
        body = loop["body"]["statements"]
        self.assertEqual(body[0]["ifTrue"]["statements"][0], {"node": "ContinueStmt"})
        self.assertEqual(body[1]["ifTrue"]["statements"][0], {"node": "BreakStmt"})

    def test_break_and_continue_in_for(self):
        res = parse("""
            for i in range(10):
                if i == 2:
                    continue
                if i == 5:
                    break
        """)
        body = res["content"][0]["body"]["statements"]
        self.assertEqual(body[0]["ifTrue"]["statements"][0], {"node": "ContinueStmt"})
        self.assertEqual(body[1]["ifTrue"]["statements"][0], {"node": "BreakStmt"})

    def test_raise_with_expr_and_bare_raise(self):
        res = parse("""
            def fail():
                raise ValueError("bad")
                raise
        """)
        body = res["functions"][0]["body"]["statements"]
        self.assertEqual(
            body[0],
            {
                "node": "ThrowStmt",
                "expression": {
                    "node": "FunctionCallExpr",
                    "name": "ValueError",
                    "arguments": [{"node": "StringLitExpr", "value": "bad"}],
                },
            },
        )
        self.assertEqual(body[1], {"node": "ThrowStmt", "expression": None})

    def test_try_except_with_as_and_finally(self):
        res = parse("""
            def foo():
                try:
                    x = 1
                except ValueError as e:
                    y = e
                finally:
                    z = 0
        """)
        try_stmt = res["functions"][0]["body"]["statements"][0]
        self.assertEqual(
            try_stmt,
            {
                "node": "TryStmt",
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
                "catches": [
                    {
                        "node": "CatchStmt",
                        "param": {
                            "node": "LocalVarDefStmt",
                            "name": "e",
                            "type": {"node": "UserType", "name": "ValueError"},
                            "initializer": None,
                        },
                        "body": {
                            "node": "CompoundStmt",
                            "statements": [
                                {
                                    "node": "LocalVarDefStmt",
                                    "name": "y",
                                    "type": {"node": "DynamicType"},
                                    "initializer": {"node": "LocalVarRefExpr", "name": "e"},
                                }
                            ],
                        },
                    }
                ],
                "finally_body": {
                    "node": "CompoundStmt",
                    "statements": [
                        {
                            "node": "LocalVarDefStmt",
                            "name": "z",
                            "type": {"node": "DynamicType"},
                            "initializer": {"node": "IntLitExpr", "value": 0},
                        }
                    ],
                },
            },
        )

    def test_try_multiple_except_and_bare_except(self):
        res = parse("""
            def foo():
                try:
                    pass
                except KeyError:
                    x = 1
                except:
                    x = 2
        """)
        try_stmt = res["functions"][0]["body"]["statements"][0]
        self.assertEqual(try_stmt["node"], "TryStmt")
        self.assertIsNone(try_stmt["finally_body"])
        self.assertEqual(len(try_stmt["catches"]), 2)
        self.assertEqual(
            try_stmt["catches"][0]["param"],
            {
                "node": "LocalVarDefStmt",
                "name": "",
                "type": {"node": "UserType", "name": "KeyError"},
                "initializer": None,
            },
        )
        self.assertIsNone(try_stmt["catches"][1]["param"])

    def test_try_except_defined_vars_scoping(self):
        res = parse("""
            def foo():
                try:
                    a = 1
                except ValueError as e:
                    e = 2
                    b = 3
                finally:
                    c = 4
                a = 10
                c = 20
        """)
        body = res["functions"][0]["body"]["statements"]
        try_stmt = body[0]
        # `e = 2` in except assigns to the caught variable `e`
        self.assertEqual(try_stmt["catches"][0]["body"]["statements"][0]["node"], "ExpressionStmt")
        # `a` in try may not run, so `a = 10` after try is a definition
        self.assertEqual(body[1]["node"], "LocalVarDefStmt")
        # `c` in finally always runs, so `c = 20` after try is an assignment
        self.assertEqual(body[2]["node"], "ExpressionStmt")
