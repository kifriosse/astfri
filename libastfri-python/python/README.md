# astfri-python

Python frontend for ASTFRI. It parses Python source code using the standard `ast` and `symtable` modules and outputs an ASTFRI JSON tree.

## Requirements

- Python 3.11 or newer
- No external runtime dependencies

## Installation

Install the package locally to get the `astfri-python` command:

```sh
pip install -e .
```

You can also run the module directly from the project root without installing it (`python -m astfri_python`).

## Usage

### Command Line

```sh
# Read Python code from stdin
astfri-python --stdin --indent 2 <<< "x: int = 1"

# Parse a single file
astfri-python --file path/to/file.py --indent 2

# Parse all .py files in a directory
astfri-python --project path/to/project
```

You can replace `astfri-python` with `python -m astfri_python` when running directly from the project root.

Options:

- `--stdin`: read Python code from standard input.
- `--file PATH`: parse one Python file and print a `TranslationUnit` JSON object.
- `--project PATH`: walk a directory, parse every `.py` file, and print a JSON list of `TranslationUnit` objects. Ignores `.venv`, `__pycache__`, and `.git`.
- `--indent N`: format the JSON output with `N` spaces.

### Python API

```python
from pathlib import Path
from astfri_python import load_file, load_project, parse_source

unit = parse_source("x: int = 1")
file_unit = load_file(Path("example.py"))
project_units = load_project(Path("my_project"))
```

### Example Output

Input:

```python
x: int = 1
```

Output:

```json
{
  "node": "TranslationUnit",
  "classes": [],
  "interfaces": [],
  "functions": [],
  "globals": [
    {
      "node": "GlobalVarDefStmt",
      "name": "x",
      "type": {
        "node": "IntType"
      },
      "initializer": {
        "node": "IntLitExpr",
        "value": 1
      }
    }
  ],
  "content": []
}
```

## Supported Language Features

### Supported

- **Variables and scopes**: local, global, and parameter variables, `global` keyword, first definition vs. reassignment, type annotations (`int`, `float`, `bool`, `None`, `Any`, user types), chained assignments (`x = y = 1`), tuple swap and multi-assignment (`x, y = y, x`), augmented assignments (`+=`, `-=`, etc.).
- **Expressions**: literals (`int`, `float`, `bool`, `str`, `None`), unary, binary, boolean, and chained comparisons, ternary expressions (`a if cond else b`), function and method calls, keyword arguments, `lambda`.
- **Control flow**: `if / elif / else`, `while`, `for` over iterables (`ForEachStmt`) and `range(...)` (`ForStmt`), `break`, `continue`, `pass`, `match / case` with values, singletons, `|`, `as`, wildcards, and guards.
- **Functions**: definitions, default values, positional/keyword-only arguments, `*args`, `**kwargs`, `return`.
- **Classes**: inheritance (`bases` and `incompleteBases`), class and instance attributes, `__init__`, `__del__`, methods, `@staticmethod`, `@classmethod`, `@abstractmethod`, `self`, `super()`, access modifiers from naming (`_x`, `__x`).
- **Exceptions**: `try / except / finally`, `raise`.

### Known Limitations

- Collections (`list`, `tuple`, `dict`), indexing (`a[i]`), and collection unpacking are not supported yet.
- `while ... else` and `try ... else` branches are ignored.
- Multiple exception types in one `except` clause (such as `except (ValueError, TypeError) as e:`) map to `UnknownType`.
- Sequence, mapping, class, and star patterns in `match` are not supported.
- Imports and cross-file symbol resolution are not handled; `load_project` returns one `TranslationUnit` per file.

## Project Structure

- `astfri_python/__main__.py`: CLI entry point.
- `astfri_python/loader.py`: functions for parsing source strings, single files, and project directories.
- `astfri_python/models/`: ASTFRI node dataclasses (`base.py`, `nodes.py`, `enums.py`).
- `astfri_python/visitors/`: AST visitor (`main_visitor.py`, `base_visitor.py`) and mixins for expressions, statements, and classes (`mixins/`).
- `astfri_python/utils/operators.py`: operator mapping helpers.
- `tests/`: unit tests.

## Development

Run tests:

```sh
python -m unittest discover -s tests
```

Run linter and type checker:

```sh
ruff check .
basedpyright
```
