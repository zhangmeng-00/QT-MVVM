import importlib.util
import sys
import tempfile
import unittest
from pathlib import Path


sys.dont_write_bytecode = True


REPO_ROOT = Path(__file__).resolve().parents[1]
SCRIPT_PATH = (
    REPO_ROOT
    / "dist"
    / "mvvm-skills-pack"
    / "skills"
    / "core"
    / "create-mvvm-project"
    / "scripts"
    / "create_project.py"
)


def load_create_project_module():
    spec = importlib.util.spec_from_file_location("create_project", SCRIPT_PATH)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


class CreateProjectScriptTests(unittest.TestCase):
    def test_cmake_with_chinese_is_written_without_bom(self):
        module = load_create_project_module()

        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "CMakeLists.txt"
            module.write_text_with_project_encoding(
                path,
                "cmake_minimum_required(VERSION 3.16)\n# 中文注释\n",
            )

            self.assertFalse(path.read_bytes().startswith(b"\xef\xbb\xbf"))

    def test_markdown_with_chinese_keeps_project_bom_policy(self):
        module = load_create_project_module()

        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "README.md"
            module.write_text_with_project_encoding(path, "# 中文说明\n")

            self.assertTrue(path.read_bytes().startswith(b"\xef\xbb\xbf"))


if __name__ == "__main__":
    unittest.main()
