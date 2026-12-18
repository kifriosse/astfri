import argparse
import json
import sys
from pathlib import Path

from astfri_python.loader import load_file, load_project, parse_source


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="astfri-python",
        description="Parse Python source code into ASTFRI JSON representation.",
    )

    group = parser.add_mutually_exclusive_group(required=True)
    group.add_argument("--stdin", action="store_true", help="Read Python code from stdin")
    group.add_argument("--file", type=Path, help="Path to a single Python file")
    group.add_argument("--project", type=Path, help="Path to a Python project directory")
    parser.add_argument("--indent", type=int, default=None, help="JSON indentation level")
    return parser


def main(argv: list[str] | None = None) -> int:
    """CLI entry point. Prints ASTFRI JSON to stdout and returns an exit code."""
    args = build_parser().parse_args(argv)
    try:
        if args.stdin:
            result = parse_source(sys.stdin.read(), filename="<stdin>")
        elif args.file is not None:
            result = load_file(args.file)
        else:
            result = load_project(args.project)
    except (OSError, SyntaxError, UnicodeDecodeError, ValueError) as exc:
        print(f"Error: {exc}", file=sys.stderr)
        return 1

    print(json.dumps(result, indent=args.indent, ensure_ascii=False))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
