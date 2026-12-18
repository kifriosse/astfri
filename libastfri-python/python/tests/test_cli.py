import io
import json
import subprocess
import sys
import tempfile
import unittest
from contextlib import redirect_stderr, redirect_stdout
from pathlib import Path
from unittest.mock import patch

from astfri_python.__main__ import main as cli_main
from astfri_python.loader import load_file, load_project

REPO_ROOT = Path(__file__).resolve().parent.parent


class TestLoader(unittest.TestCase):
    def test_load_file_valid(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            py_file = Path(tmp) / "sample.py"
            py_file.write_text("x = 1 + 2\n", encoding="utf-8")

            unit = load_file(py_file)
            self.assertEqual(unit["node"], "TranslationUnit")
            self.assertEqual(len(unit["globals"]), 1)
            self.assertEqual(unit["globals"][0]["name"], "x")

    def test_load_file_missing_raises(self) -> None:
        with tempfile.TemporaryDirectory() as tmp, self.assertRaises(FileNotFoundError):
            load_file(Path(tmp) / "missing.py")

    def test_load_file_directory_raises(self) -> None:
        with tempfile.TemporaryDirectory() as tmp, self.assertRaises(FileNotFoundError):
            load_file(Path(tmp))

    def test_load_file_syntax_error_raises(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            bad_file = Path(tmp) / "bad.py"
            bad_file.write_text("def broken(:\n", encoding="utf-8")

            with self.assertRaises(SyntaxError):
                load_file(bad_file)

    def test_load_project_ignores_excluded_dirs_and_non_py(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "a.py").write_text("x = 1\n", encoding="utf-8")
            (root / "pkg").mkdir()
            (root / "pkg" / "b.py").write_text("y = 2\n", encoding="utf-8")
            (root / "notes.txt").write_text("not python\n", encoding="utf-8")

            for ignored in (".venv", "__pycache__", ".git"):
                ignored_dir = root / ignored
                ignored_dir.mkdir()
                (ignored_dir / "skip.py").write_text("z = 3\n", encoding="utf-8")

            units = load_project(root)
            self.assertEqual(len(units), 2)
            self.assertEqual(units[0]["globals"][0]["name"], "x")
            self.assertEqual(units[1]["globals"][0]["name"], "y")

    def test_load_project_empty_dir(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            self.assertEqual(load_project(Path(tmp)), [])

    def test_load_project_missing_dir_raises(self) -> None:
        with tempfile.TemporaryDirectory() as tmp, self.assertRaises(NotADirectoryError):
            load_project(Path(tmp) / "nope")


class TestCLI(unittest.TestCase):
    def _run_main(
        self, argv: list[str], stdin_text: str | None = None
    ) -> tuple[int, str, str]:
        out, err = io.StringIO(), io.StringIO()
        if stdin_text is not None:
            with (
                patch("sys.stdin", io.StringIO(stdin_text)),
                redirect_stdout(out),
                redirect_stderr(err),
            ):
                code = cli_main(argv)
        else:
            with redirect_stdout(out), redirect_stderr(err):
                code = cli_main(argv)
        return code, out.getvalue(), err.getvalue()

    def test_cli_stdin(self) -> None:
        code, out, err = self._run_main(["--stdin"], stdin_text="a = 10\n")
        self.assertEqual(code, 0)
        self.assertEqual(err, "")
        data = json.loads(out)
        self.assertEqual(data["node"], "TranslationUnit")
        self.assertEqual(data["globals"][0]["name"], "a")

    def test_cli_file_and_indent(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            py_file = Path(tmp) / "ok.py"
            py_file.write_text("a = 42\n", encoding="utf-8")

            code, out, err = self._run_main(["--file", str(py_file), "--indent", "2"])
            self.assertEqual(code, 0)
            self.assertEqual(err, "")
            self.assertIn('\n  "node": "TranslationUnit"', out)
            data = json.loads(out)
            self.assertEqual(data["globals"][0]["name"], "a")

    def test_cli_project(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "first.py").write_text("a = 1\n", encoding="utf-8")
            (root / "second.py").write_text("b = 2\n", encoding="utf-8")
            (root / ".venv").mkdir()
            (root / ".venv" / "ignored.py").write_text("c = 3\n", encoding="utf-8")

            code, out, err = self._run_main(["--project", str(root)])
            self.assertEqual(code, 0)
            self.assertEqual(err, "")
            data = json.loads(out)
            self.assertIsInstance(data, list)
            self.assertEqual(len(data), 2)
            self.assertEqual(data[0]["globals"][0]["name"], "a")
            self.assertEqual(data[1]["globals"][0]["name"], "b")

    def test_cli_missing_file_returns_nonzero(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            missing = Path(tmp) / "definitely_missing.py"
            code, out, err = self._run_main(["--file", str(missing)])

        self.assertEqual(code, 1)
        self.assertEqual(out, "")
        self.assertIn("Error:", err)

    def test_cli_syntax_error_returns_nonzero(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            bad_file = Path(tmp) / "bad.py"
            bad_file.write_text("if :\n", encoding="utf-8")

            code, out, err = self._run_main(["--file", str(bad_file)])

        self.assertEqual(code, 1)
        self.assertEqual(out, "")
        self.assertIn("Error:", err)

    def test_cli_missing_project_dir_returns_nonzero(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            missing_dir = Path(tmp) / "no_such_dir"
            code, out, err = self._run_main(["--project", str(missing_dir)])

        self.assertEqual(code, 1)
        self.assertEqual(out, "")
        self.assertIn("Error:", err)

    def test_cli_stdin_subprocess(self) -> None:
        proc = subprocess.run(
            [sys.executable, "-m", "astfri_python", "--stdin"],
            input="x = 1 + 2\n",
            cwd=REPO_ROOT,
            text=True,
            capture_output=True,
            check=False,
        )
        self.assertEqual(proc.returncode, 0)
        self.assertEqual(proc.stderr, "")
        data = json.loads(proc.stdout)
        self.assertEqual(data["node"], "TranslationUnit")
        self.assertEqual(data["globals"][0]["name"], "x")

    def test_cli_error_subprocess(self) -> None:
        proc = subprocess.run(
            [sys.executable, "-m", "astfri_python", "--file", "nonexistent_12345.py"],
            cwd=REPO_ROOT,
            text=True,
            capture_output=True,
            check=False,
        )
        self.assertEqual(proc.returncode, 1)
        self.assertEqual(proc.stdout, "")
        self.assertIn("Error:", proc.stderr)


if __name__ == "__main__":
    unittest.main()
