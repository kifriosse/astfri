import unittest

from tests.helpers import parse


class TestScopes(unittest.TestCase):
    maxDiff = None

    def test_global_var_def_and_ref(self):
        res = parse("""
            x = 1
            y = x
        """)
        self.assertEqual(res["globals"][0]["node"], "GlobalVarDefStmt")
        self.assertEqual(res["globals"][1]["node"], "GlobalVarDefStmt")
        self.assertEqual(
            res["globals"][1]["initializer"],
            {"node": "GlobalVarRefExpr", "name": "x"},
        )

    def test_local_var_def_and_ref(self):
        res = parse("""
            def foo():
                x = 1
                return x
        """)
        body = res["functions"][0]["body"]["statements"]
        self.assertEqual(body[0]["node"], "LocalVarDefStmt")
        self.assertEqual(body[0]["name"], "x")
        self.assertEqual(body[1]["value"], {"node": "LocalVarRefExpr", "name": "x"})

    def test_local_ann_assign(self):
        res = parse("""
            def foo():
                x: int = 5
                return x
        """)
        body = res["functions"][0]["body"]["statements"]
        self.assertEqual(
            body[0],
            {
                "node": "LocalVarDefStmt",
                "name": "x",
                "type": {"node": "IntType"},
                "initializer": {"node": "IntLitExpr", "value": 5},
            },
        )
        self.assertEqual(body[1]["value"], {"node": "LocalVarRefExpr", "name": "x"})

    def test_param_var_ref(self):
        res = parse("""
            def add(a: int, b: int) -> int:
                return a + b
        """)
        ret_expr = res["functions"][0]["body"]["statements"][0]["value"]
        self.assertEqual(ret_expr["left"], {"node": "ParamVarRefExpr", "name": "a"})
        self.assertEqual(ret_expr["right"], {"node": "ParamVarRefExpr", "name": "b"})

    def test_read_global_inside_function(self):
        res = parse("""
            g = 10
            def foo():
                return g
        """)
        ret_expr = res["functions"][0]["body"]["statements"][0]["value"]
        self.assertEqual(ret_expr, {"node": "GlobalVarRefExpr", "name": "g"})

    def test_read_global_defined_after_function(self):
        res = parse("""
            def foo():
                return g
            g = 10
        """)
        ret_expr = res["functions"][0]["body"]["statements"][0]["value"]
        self.assertEqual(ret_expr, {"node": "GlobalVarRefExpr", "name": "g"})

    def test_local_shadows_global_and_restores_scope_after_function(self):
        res = parse("""
            x = 1
            def foo():
                x = 2
                return x
            y = x
        """)
        fn_body = res["functions"][0]["body"]["statements"]
        self.assertEqual(fn_body[0]["node"], "LocalVarDefStmt")
        self.assertEqual(fn_body[1]["value"], {"node": "LocalVarRefExpr", "name": "x"})

        # After leaving the function, we are back in the global scope
        self.assertEqual(res["globals"][1]["node"], "GlobalVarDefStmt")
        self.assertEqual(
            res["globals"][1]["initializer"],
            {"node": "GlobalVarRefExpr", "name": "x"},
        )

    def test_default_param_uses_outer_scope(self):
        res = parse("""
            g = 10
            def foo(a=g):
                g = 20
                return a + g
        """)
        fn = res["functions"][0]
        # Parameter default value is evaluated in the outer (global) scope
        self.assertEqual(
            fn["parameters"][0]["initializer"],
            {"node": "GlobalVarRefExpr", "name": "g"},
        )
        ret_expr = fn["body"]["statements"][1]["value"]
        self.assertEqual(ret_expr["left"], {"node": "ParamVarRefExpr", "name": "a"})
        self.assertEqual(ret_expr["right"], {"node": "LocalVarRefExpr", "name": "g"})

    def test_blocks_do_not_create_new_scope(self):
        res = parse("""
            if True:
                g = 1

            def foo():
                if True:
                    x = 2
                while False:
                    y = x
                return x
        """)
        # Top-level if still produces GlobalVarDefStmt
        top_if = res["content"][0]
        self.assertEqual(top_if["ifTrue"]["statements"][0]["node"], "GlobalVarDefStmt")

        # if and while inside a function share the function's local scope
        fn_body = res["functions"][0]["body"]["statements"]
        self.assertEqual(fn_body[0]["ifTrue"]["statements"][0]["node"], "LocalVarDefStmt")
        while_assign = fn_body[1]["body"]["statements"][0]
        self.assertEqual(while_assign["node"], "LocalVarDefStmt")
        self.assertEqual(while_assign["initializer"], {"node": "LocalVarRefExpr", "name": "x"})
        self.assertEqual(fn_body[2]["value"], {"node": "LocalVarRefExpr", "name": "x"})

    def test_chained_assign_and_swap_inside_function(self):
        res = parse("""
            def foo():
                x = y = 1
                x, y = y, x
        """)
        body = res["functions"][0]["body"]["statements"]

        chained = body[0]["statements"]
        self.assertEqual(chained[0]["node"], "LocalVarDefStmt")
        self.assertEqual(chained[1]["node"], "LocalVarDefStmt")
        self.assertEqual(chained[1]["initializer"], {"node": "LocalVarRefExpr", "name": "x"})

        swap = body[1]["statements"]
        self.assertEqual(
            [s["node"] for s in swap],
            ["LocalVarDefStmt", "LocalVarDefStmt", "ExpressionStmt", "ExpressionStmt"],
        )
        self.assertEqual(swap[0]["initializer"], {"node": "LocalVarRefExpr", "name": "y"})
        self.assertEqual(swap[1]["initializer"], {"node": "LocalVarRefExpr", "name": "x"})
        self.assertEqual(
            swap[2]["expression"],
            {
                "node": "BinOpExpr",
                "operator": "=",
                "left": {"node": "LocalVarRefExpr", "name": "x"},
                "right": {"node": "LocalVarRefExpr", "name": "__temp_1"},
            },
        )
        self.assertEqual(
            swap[3]["expression"],
            {
                "node": "BinOpExpr",
                "operator": "=",
                "left": {"node": "LocalVarRefExpr", "name": "y"},
                "right": {"node": "LocalVarRefExpr", "name": "__temp_2"},
            },
        )

    def test_global_keyword_in_function(self):
        res = parse("""
            x = 1
            def foo():
                global x
                x = 2
                return x
        """)
        fn_body = res["functions"][0]["body"]["statements"]
        # fn_body[0]: global x, fn_body[1]: x = 2 (global assign), fn_body[2]: return x
        self.assertEqual(
            fn_body[1],
            {
                "node": "ExpressionStmt",
                "expression": {
                    "node": "BinOpExpr",
                    "operator": "=",
                    "left": {"node": "GlobalVarRefExpr", "name": "x"},
                    "right": {"node": "IntLitExpr", "value": 2},
                },
            },
        )
        self.assertEqual(fn_body[2]["value"], {"node": "GlobalVarRefExpr", "name": "x"})

    def test_sibling_functions_do_not_share_locals(self):
        res = parse("""
            def f():
                x = 1
                return x

            def g():
                return x

            x = 10
        """)
        f_ret = res["functions"][0]["body"]["statements"][1]["value"]
        g_ret = res["functions"][1]["body"]["statements"][0]["value"]
        self.assertEqual(f_ret, {"node": "LocalVarRefExpr", "name": "x"})
        self.assertEqual(g_ret, {"node": "GlobalVarRefExpr", "name": "x"})

    def test_nested_functions_scopes(self):
        res = parse("""
            def outer(p):
                x = 1
                def inner(q):
                    y = 2
                    return q + y
                return p + x
        """)
        outer_body = res["functions"][0]["body"]["statements"]
        inner_body = outer_body[1]["body"]["statements"]

        self.assertEqual(inner_body[0]["node"], "LocalVarDefStmt")
        self.assertEqual(inner_body[1]["value"]["left"], {"node": "ParamVarRefExpr", "name": "q"})
        self.assertEqual(inner_body[1]["value"]["right"], {"node": "LocalVarRefExpr", "name": "y"})

        self.assertEqual(outer_body[0]["node"], "LocalVarDefStmt")
        self.assertEqual(outer_body[2]["value"]["left"], {"node": "ParamVarRefExpr", "name": "p"})
        self.assertEqual(outer_body[2]["value"]["right"], {"node": "LocalVarRefExpr", "name": "x"})

    def test_global_reassignment_goes_to_content(self):
        res = parse("""
            x = 1
            x = 2
        """)
        self.assertEqual(len(res["globals"]), 1)
        self.assertEqual(res["globals"][0]["node"], "GlobalVarDefStmt")
        self.assertEqual(res["globals"][0]["name"], "x")
        self.assertEqual(
            res["content"],
            [
                {
                    "node": "ExpressionStmt",
                    "expression": {
                        "node": "BinOpExpr",
                        "operator": "=",
                        "left": {"node": "GlobalVarRefExpr", "name": "x"},
                        "right": {"node": "IntLitExpr", "value": 2},
                    },
                }
            ],
        )

    def test_local_reassignment(self):
        res = parse("""
            def foo():
                x = 1
                x = 2
        """)
        body = res["functions"][0]["body"]["statements"]
        self.assertEqual(body[0]["node"], "LocalVarDefStmt")
        self.assertEqual(
            body[1],
            {
                "node": "ExpressionStmt",
                "expression": {
                    "node": "BinOpExpr",
                    "operator": "=",
                    "left": {"node": "LocalVarRefExpr", "name": "x"},
                    "right": {"node": "IntLitExpr", "value": 2},
                },
            },
        )

    def test_param_reassignment(self):
        res = parse("""
            def foo(x):
                x = 5
                return x
        """)
        body = res["functions"][0]["body"]["statements"]
        self.assertEqual(
            body[0],
            {
                "node": "ExpressionStmt",
                "expression": {
                    "node": "BinOpExpr",
                    "operator": "=",
                    "left": {"node": "ParamVarRefExpr", "name": "x"},
                    "right": {"node": "IntLitExpr", "value": 5},
                },
            },
        )

    def test_global_first_defined_inside_function(self):
        res = parse("""
            def foo():
                global g
                g = 1
                g = 2
        """)
        body = res["functions"][0]["body"]["statements"]
        self.assertEqual(body[1]["node"], "GlobalVarDefStmt")
        self.assertEqual(body[1]["name"], "g")
        self.assertEqual(body[2]["node"], "ExpressionStmt")
        self.assertEqual(body[2]["expression"]["left"], {"node": "GlobalVarRefExpr", "name": "g"})

    def test_if_else_both_define_then_reassignment(self):
        res = parse("""
            def foo(cond):
                if cond:
                    x = 1
                else:
                    x = 2
                x = 3
        """)
        body = res["functions"][0]["body"]["statements"]
        if_stmt = body[0]
        self.assertEqual(if_stmt["ifTrue"]["statements"][0]["node"], "LocalVarDefStmt")
        self.assertEqual(if_stmt["ifFalse"]["statements"][0]["node"], "LocalVarDefStmt")
        self.assertEqual(body[1]["node"], "ExpressionStmt")
        self.assertEqual(body[1]["expression"]["left"], {"node": "LocalVarRefExpr", "name": "x"})

    def test_if_without_else_does_not_mark_var_defined(self):
        res = parse("""
            def foo(cond):
                if cond:
                    x = 1
                x = 2
        """)
        body = res["functions"][0]["body"]["statements"]
        self.assertEqual(body[0]["ifTrue"]["statements"][0]["node"], "LocalVarDefStmt")
        self.assertEqual(body[1]["node"], "LocalVarDefStmt")

    def test_while_body_does_not_leak_definition(self):
        res = parse("""
            def foo(cond):
                while cond:
                    x = 1
                    x = 2
                x = 3
        """)
        body = res["functions"][0]["body"]["statements"]
        while_stmts = body[0]["body"]["statements"]
        self.assertEqual(while_stmts[0]["node"], "LocalVarDefStmt")
        self.assertEqual(while_stmts[1]["node"], "ExpressionStmt")
        self.assertEqual(body[1]["node"], "LocalVarDefStmt")

    def test_for_loop_var_reassigned_in_body_and_does_not_leak(self):
        res = parse("""
            def foo():
                for i in range(5):
                    i = i + 1
                    y = i
                y = 10
        """)
        body = res["functions"][0]["body"]["statements"]
        loop_stmts = body[0]["body"]["statements"]
        self.assertEqual(loop_stmts[0]["node"], "ExpressionStmt")
        self.assertEqual(
            loop_stmts[0]["expression"]["left"], {"node": "LocalVarRefExpr", "name": "i"}
        )
        self.assertEqual(loop_stmts[1]["node"], "LocalVarDefStmt")
        self.assertEqual(body[1]["node"], "LocalVarDefStmt")

    def test_match_with_and_without_default_branch_definitions(self):
        res_with_default = parse("""
            def foo(x):
                match x:
                    case 1:
                        y = 10
                    case _:
                        y = 20
                y = 30
        """)
        body_with = res_with_default["functions"][0]["body"]["statements"]
        self.assertEqual(body_with[1]["node"], "ExpressionStmt")

        res_without_default = parse("""
            def foo(x):
                match x:
                    case 1:
                        y = 10
                    case 2:
                        y = 20
                y = 30
        """)
        body_without = res_without_default["functions"][0]["body"]["statements"]
        self.assertEqual(body_without[1]["node"], "LocalVarDefStmt")
