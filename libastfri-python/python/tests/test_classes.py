import unittest

from tests.helpers import parse


class TestClasses(unittest.TestCase):
    maxDiff = None

    def test_empty_class(self):
        res = parse("""
            class Empty:
                pass
        """)
        self.assertEqual(
            res["classes"][0],
            {
                "node": "ClassDefStmt",
                "type": {"node": "ClassType", "name": "Empty"},
                "attributes": [],
                "constructors": [],
                "destructors": [],
                "methods": [],
                "generic_parameters": [],
                "interfaces": [],
                "bases": [],
                "incompleteBases": [],
            },
        )

    def test_single_and_multiple_inheritance(self):
        res = parse("""
            class Animal:
                pass

            class Pet:
                pass

            class Dog(Animal, Pet):
                pass
        """)
        dog = res["classes"][2]
        self.assertEqual(dog["node"], "ClassDefStmt")
        self.assertEqual(dog["type"], {"node": "ClassType", "name": "Dog"})
        self.assertEqual(
            dog["bases"],
            [
                {"node": "ClassType", "name": "Animal"},
                {"node": "ClassType", "name": "Pet"},
            ],
        )
        self.assertEqual(dog["incompleteBases"], [])

    def test_incomplete_bases_external_and_dotted(self):
        res = parse("""
            class MyError(Exception):
                pass

            class Shape(abc.ABC):
                pass
        """)
        my_error, shape = res["classes"]
        self.assertEqual(my_error["bases"], [])
        self.assertEqual(
            my_error["incompleteBases"],
            [{"node": "IncompleteType", "name": "Exception"}],
        )
        self.assertEqual(shape["bases"], [])
        self.assertEqual(
            shape["incompleteBases"],
            [{"node": "IncompleteType", "name": "abc.ABC"}],
        )

    def test_mixed_defined_and_incomplete_bases(self):
        res = parse("""
            class Animal:
                pass

            class Dog(Animal, BaseModel, pkg.Mixin):
                pass
        """)
        dog = res["classes"][1]
        self.assertEqual(dog["bases"], [{"node": "ClassType", "name": "Animal"}])
        self.assertEqual(
            dog["incompleteBases"],
            [
                {"node": "IncompleteType", "name": "BaseModel"},
                {"node": "IncompleteType", "name": "pkg.Mixin"},
            ],
        )

    def test_class_attributes_and_access_modifiers(self):
        res = parse("""
            class Config:
                host = "localhost"
                _port: int = 8080
                __secret: str = "abc"
        """)
        cls = res["classes"][0]
        self.assertEqual(
            cls["attributes"],
            [
                {
                    "node": "MemberVarDefStmt",
                    "name": "host",
                    "type": {"node": "DynamicType"},
                    "initializer": {"node": "StringLitExpr", "value": "localhost"},
                    "access": "public",
                    "staticity": "Static",
                },
                {
                    "node": "MemberVarDefStmt",
                    "name": "_port",
                    "type": {"node": "IntType"},
                    "initializer": {"node": "IntLitExpr", "value": 8080},
                    "access": "protected",
                    "staticity": "Static",
                },
                {
                    "node": "MemberVarDefStmt",
                    "name": "__secret",
                    "type": {"node": "UserType", "name": "str"},
                    "initializer": {"node": "StringLitExpr", "value": "abc"},
                    "access": "private",
                    "staticity": "Static",
                },
            ],
        )

    def test_class_annotated_attribute_without_initializer(self):
        res = parse("""
            class Point:
                x: int
                y: float
        """)
        cls = res["classes"][0]
        self.assertEqual(
            cls["attributes"],
            [
                {
                    "node": "MemberVarDefStmt",
                    "name": "x",
                    "type": {"node": "IntType"},
                    "initializer": None,
                    "access": "public",
                    "staticity": "Static",
                },
                {
                    "node": "MemberVarDefStmt",
                    "name": "y",
                    "type": {"node": "FloatType"},
                    "initializer": None,
                    "access": "public",
                    "staticity": "Static",
                },
            ],
        )

    def test_constructor_and_instance_attributes(self):
        res = parse("""
            class Person:
                def __init__(self, name: str, age: int = 0):
                    self.name = name
                    self._age = age
                    self.__id = 1
        """)
        cls = res["classes"][0]
        self.assertEqual(cls["methods"], [])
        self.assertEqual(len(cls["constructors"]), 1)

        ctor = cls["constructors"][0]
        self.assertEqual(ctor["node"], "ConstructorDefStmt")
        self.assertEqual(ctor["owner"], "Person")
        self.assertEqual(ctor["access"], "public")
        self.assertEqual(ctor["base_initializers"], [])
        self.assertEqual(ctor["selfInitializers"], [])
        self.assertEqual(ctor["memberInitializers"], [])
        self.assertEqual(
            ctor["parameters"],
            [
                {
                    "node": "ParamVarDefStmt",
                    "name": "name",
                    "type": {"node": "UserType", "name": "str"},
                    "initializer": None,
                },
                {
                    "node": "ParamVarDefStmt",
                    "name": "age",
                    "type": {"node": "IntType"},
                    "initializer": {"node": "IntLitExpr", "value": 0},
                },
            ],
        )

        # Assignments in the constructor body are preserved
        self.assertEqual(
            ctor["body"],
            {
                "node": "CompoundStmt",
                "statements": [
                    {
                        "node": "ExpressionStmt",
                        "expression": {
                            "node": "BinOpExpr",
                            "operator": "=",
                            "left": {
                                "node": "MemberVarRefExpr",
                                "owner": {"node": "ThisExpr"},
                                "name": "name",
                            },
                            "right": {"node": "ParamVarRefExpr", "name": "name"},
                        },
                    },
                    {
                        "node": "ExpressionStmt",
                        "expression": {
                            "node": "BinOpExpr",
                            "operator": "=",
                            "left": {
                                "node": "MemberVarRefExpr",
                                "owner": {"node": "ThisExpr"},
                                "name": "_age",
                            },
                            "right": {"node": "ParamVarRefExpr", "name": "age"},
                        },
                    },
                    {
                        "node": "ExpressionStmt",
                        "expression": {
                            "node": "BinOpExpr",
                            "operator": "=",
                            "left": {
                                "node": "MemberVarRefExpr",
                                "owner": {"node": "ThisExpr"},
                                "name": "__id",
                            },
                            "right": {"node": "IntLitExpr", "value": 1},
                        },
                    },
                ],
            },
        )

        # Instance attributes from __init__ are also collected into ClassDefStmt.attributes
        self.assertEqual(
            cls["attributes"],
            [
                {
                    "node": "MemberVarDefStmt",
                    "name": "name",
                    "type": {"node": "DynamicType"},
                    "initializer": None,
                    "access": "public",
                    "staticity": "NonStatic",
                },
                {
                    "node": "MemberVarDefStmt",
                    "name": "_age",
                    "type": {"node": "DynamicType"},
                    "initializer": None,
                    "access": "protected",
                    "staticity": "NonStatic",
                },
                {
                    "node": "MemberVarDefStmt",
                    "name": "__id",
                    "type": {"node": "DynamicType"},
                    "initializer": None,
                    "access": "private",
                    "staticity": "NonStatic",
                },
            ],
        )

    def test_constructor_instance_attribute_no_duplicates(self):
        res = parse("""
            class Counter:
                def __init__(self):
                    self.count = 0
                    self.count = 1
        """)
        cls = res["classes"][0]
        self.assertEqual(len(cls["attributes"]), 1)
        self.assertEqual(cls["attributes"][0]["name"], "count")
        self.assertEqual(cls["attributes"][0]["staticity"], "NonStatic")

    def test_destructor(self):
        res = parse("""
            class Resource:
                def __del__(self):
                    x = 0
        """)
        cls = res["classes"][0]
        self.assertEqual(cls["methods"], [])
        self.assertEqual(
            cls["destructors"],
            [
                {
                    "node": "DestructorDefStmt",
                    "owner": "Resource",
                    "body": {
                        "node": "CompoundStmt",
                        "statements": [
                            {
                                "node": "LocalVarDefStmt",
                                "name": "x",
                                "type": {"node": "DynamicType"},
                                "initializer": {"node": "IntLitExpr", "value": 0},
                            }
                        ],
                    },
                }
            ],
        )

    def test_instance_methods_and_access_modifiers(self):
        res = parse("""
            class Calculator:
                def add(self, a: int, b: int) -> int:
                    return a + b

                def _helper(self):
                    return 1

                def __secret(self):
                    return 2

                def __str__(self) -> str:
                    return "calc"
        """)
        methods = res["classes"][0]["methods"]
        self.assertEqual(len(methods), 4)

        add_m, helper_m, secret_m, str_m = methods

        self.assertEqual(
            add_m,
            {
                "node": "MethodDefStmt",
                "owner": "Calculator",
                "func": {
                    "node": "FunctionDefStmt",
                    "name": "add",
                    "parameters": [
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
                            "initializer": None,
                        },
                    ],
                    "return_type": {"node": "IntType"},
                    "body": {
                        "node": "CompoundStmt",
                        "statements": [
                            {
                                "node": "ReturnStmt",
                                "value": {
                                    "node": "BinOpExpr",
                                    "operator": "+",
                                    "left": {"node": "ParamVarRefExpr", "name": "a"},
                                    "right": {"node": "ParamVarRefExpr", "name": "b"},
                                },
                            }
                        ],
                    },
                },
                "access": "public",
                "virtuality": "Virtual",
                "staticity": "NonStatic",
            },
        )

        self.assertEqual(helper_m["access"], "protected")
        self.assertEqual(helper_m["func"]["parameters"], [])

        self.assertEqual(secret_m["access"], "private")
        self.assertEqual(secret_m["func"]["parameters"], [])

        # Dunder methods (__str__, __repr__, ...) are not private
        self.assertEqual(str_m["access"], "public")
        self.assertEqual(str_m["func"]["name"], "__str__")

    def test_staticmethod_and_classmethod(self):
        res = parse("""
            class MathUtils:
                @staticmethod
                def square(x: int) -> int:
                    return x * x

                @classmethod
                def create(cls, val: int):
                    return val
        """)
        square_m, create_m = res["classes"][0]["methods"]

        self.assertEqual(square_m["staticity"], "Static")
        self.assertEqual(square_m["virtuality"], "NotVirtual")
        self.assertEqual([p["name"] for p in square_m["func"]["parameters"]], ["x"])

        self.assertEqual(create_m["staticity"], "Static")
        self.assertEqual(create_m["virtuality"], "NotVirtual")
        self.assertEqual([p["name"] for p in create_m["func"]["parameters"]], ["val"])

    def test_abstractmethod(self):
        res = parse("""
            class Shape:
                @abstractmethod
                def area(self) -> float:
                    pass
        """)
        area_m = res["classes"][0]["methods"][0]
        self.assertEqual(area_m["node"], "MethodDefStmt")
        self.assertEqual(area_m["virtuality"], "PureVirtual")
        self.assertEqual(area_m["staticity"], "NonStatic")
        self.assertEqual(area_m["access"], "public")
        self.assertEqual(area_m["func"]["return_type"], {"node": "FloatType"})

    def test_member_access_and_method_call_on_self(self):
        res = parse("""
            class Greeter:
                def __init__(self, msg):
                    self.msg = msg

                def greet(self):
                    return self.format(self.msg)

                def format(self, text):
                    return text
        """)
        greet_body = res["classes"][0]["methods"][0]["func"]["body"]["statements"]
        self.assertEqual(
            greet_body[0],
            {
                "node": "ReturnStmt",
                "value": {
                    "node": "MethodCallExpr",
                    "owner": {"node": "ThisExpr"},
                    "name": "format",
                    "arguments": [
                        {
                            "node": "MemberVarRefExpr",
                            "owner": {"node": "ThisExpr"},
                            "name": "msg",
                        }
                    ],
                },
            },
        )

    def test_super_method_call(self):
        res = parse("""
            class Animal:
                def speak(self):
                    return "..."

            class Dog(Animal):
                def speak(self):
                    return super().speak()
        """)
        dog_speak_body = res["classes"][1]["methods"][0]["func"]["body"]["statements"]
        self.assertEqual(
            dog_speak_body[0],
            {
                "node": "ReturnStmt",
                "value": {
                    "node": "MethodCallExpr",
                    "owner": {"node": "BaseExpr"},
                    "name": "speak",
                    "arguments": [],
                },
            },
        )

    def test_method_call_and_attribute_access_on_object(self):
        res = parse("""
            def run(dog):
                n = dog.name
                dog.bark(3)
        """)
        body = res["functions"][0]["body"]["statements"]

        self.assertEqual(
            body[0],
            {
                "node": "LocalVarDefStmt",
                "name": "n",
                "type": {"node": "DynamicType"},
                "initializer": {
                    "node": "MemberVarRefExpr",
                    "owner": {"node": "ParamVarRefExpr", "name": "dog"},
                    "name": "name",
                },
            },
        )
        self.assertEqual(
            body[1],
            {
                "node": "ExpressionStmt",
                "expression": {
                    "node": "MethodCallExpr",
                    "owner": {"node": "ParamVarRefExpr", "name": "dog"},
                    "name": "bark",
                    "arguments": [{"node": "IntLitExpr", "value": 3}],
                },
            },
        )

    def test_class_scopes_restored_after_class_and_methods(self):
        res = parse("""
            x = 10

            class Box:
                def get(self):
                    y = 1
                    return x + y

            z = x
        """)
        get_body = res["classes"][0]["methods"][0]["func"]["body"]["statements"]
        self.assertEqual(get_body[0]["node"], "LocalVarDefStmt")
        self.assertEqual(get_body[1]["value"]["left"], {"node": "GlobalVarRefExpr", "name": "x"})
        self.assertEqual(get_body[1]["value"]["right"], {"node": "LocalVarRefExpr", "name": "y"})

        # After leaving the class, we are back in the global scope
        self.assertEqual(res["globals"][1]["node"], "GlobalVarDefStmt")
        self.assertEqual(
            res["globals"][1]["initializer"],
            {"node": "GlobalVarRefExpr", "name": "x"},
        )
