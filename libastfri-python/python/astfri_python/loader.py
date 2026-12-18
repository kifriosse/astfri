import ast
import os
from pathlib import Path
from typing import Any

from astfri_python.visitors.main_visitor import Visitor

IGNORED_DIRS: frozenset[str] = frozenset({".venv", "__pycache__", ".git"})


def parse_source(code: str, filename: str = "<string>") -> dict[str, Any]:
    """Parse Python source code string and return and ASTFRI TranslationUnit dict."""
    tree = ast.parse(code, filename=filename)
    return Visitor(code).visit(tree).to_dict()


def load_file(path: Path) -> dict[str, Any]:
    """Read and parse a single Python file into an ASTFRI TrnaslationUnit dict."""
    if not path.is_file():
        raise FileNotFoundError(f"File not found: {path}")
    code = path.read_text(encoding="utf-8")
    return parse_source(code, filename=str(path))


def load_project(root: Path) -> list[dict[str, Any]]:
    """Recursively parse all `.py` files under `root` in sorted order.

    Skips directories listed in `IGNORED_DIRS` and returns one TranslationUnit
    dict per file.
    """
    if not root.is_dir():
        raise NotADirectoryError(f"Directory not found: {root}")

    units: list[dict[str, Any]] = []

    for dirpath, dirnames, filenames in os.walk(root):
        dirnames[:] = sorted(d for d in dirnames if d not in IGNORED_DIRS)
        for name in sorted(filenames):
            if name.endswith(".py"):
                units.append(load_file(Path(dirpath) / name))
    return units
