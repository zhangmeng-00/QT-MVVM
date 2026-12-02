import importlib.util
import subprocess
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
SKILLS_ROOT = SCRIPT_PATH.parents[3]
TEXT_SUFFIXES = {".txt", ".md", ".cmake", ".in", ".h", ".hpp", ".cpp", ".py"}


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

    def test_modbus_option_has_been_removed(self):
        result = subprocess.run(
            [sys.executable, str(SCRIPT_PATH), "--help"],
            check=True,
            capture_output=True,
            text=True,
        )

        self.assertNotIn("modbus", result.stdout.lower())

    def test_templates_and_core_skills_do_not_use_legacy_logging(self):
        forbidden = (
            "Logger::instance",
            "LOG_DEBUG",
            "LOG_INFO",
            "LOG_WARN",
            "LOG_ERROR",
            "LOG_FATAL",
            "app/log",
            "core/model/LogEntry",
        )
        roots = [SKILLS_ROOT / "core" / "create-mvvm-project" / "assets"]
        violations = []
        for root in roots:
            for path in root.rglob("*"):
                if not path.is_file() or path.suffix.lower() not in TEXT_SUFFIXES:
                    continue
                text = path.read_text(encoding="utf-8-sig")
                for token in forbidden:
                    if token in text:
                        violations.append(f"{path.relative_to(SKILLS_ROOT)}: {token}")

        self.assertEqual([], violations)

        skill_text = "\n".join(
            (SKILLS_ROOT / "core" / name / "SKILL.md").read_text(encoding="utf-8-sig")
            for name in ("write-model", "write-app-bootstrapper")
        )
        self.assertNotIn('Logger::instance()->', skill_text)
        self.assertNotIn('LOG_INFO("', skill_text)

    def test_template_cmake_only_references_shipped_test_sources(self):
        assets = SKILLS_ROOT / "core" / "create-mvvm-project" / "assets"
        for template_name in ("framework-template", "framework-template-qml"):
            tests_dir = assets / template_name / "tests"
            cmake_text = (tests_dir / "CMakeLists.txt").read_text(encoding="utf-8-sig")
            missing = []
            for source_name in set(__import__("re").findall(r"\b[A-Za-z0-9_]+Tests\.cpp\b", cmake_text)):
                if not (tests_dir / source_name).is_file():
                    missing.append(source_name)
            self.assertEqual([], missing, template_name)

    def test_qml_template_loads_qt_targets_used_by_default(self):
        cmake_path = (
            SKILLS_ROOT
            / "core"
            / "create-mvvm-project"
            / "assets"
            / "framework-template-qml"
            / "CMakeLists.txt"
        )
        cmake_text = cmake_path.read_text(encoding="utf-8-sig")
        self.assertIn("REQUIRED COMPONENTS Gui Qml Quick", cmake_text)

    def test_generated_templates_keep_optional_modules_under_core(self):
        with tempfile.TemporaryDirectory() as tmp:
            tmp_path = Path(tmp)
            variants = (
                ("widgets", ["--include-demo"]),
                ("qml", ["--include-demo", "--qml"]),
            )
            for name, extra_args in variants:
                target = tmp_path / name
                subprocess.run(
                    [
                        sys.executable,
                        str(SCRIPT_PATH),
                        "--name",
                        name,
                        "--target",
                        str(target),
                        *extra_args,
                    ],
                    check=True,
                    capture_output=True,
                    text=True,
                )

                # 生成项目自包含，应用消息契约必须与仓库示例逐字一致。
                contract = Path("demo/sinewave/app/Tags.h")
                self.assertEqual(
                    (target / contract).read_text(encoding="utf-8"),
                    (REPO_ROOT / contract).read_text(encoding="utf-8"),
                    name,
                )
                self.assertFalse((target / "ext").exists(), name)
                root_cmake = (target / "CMakeLists.txt").read_text(encoding="utf-8")
                self.assertNotIn("add_subdirectory(ext)", root_cmake, name)
                self.assertTrue((target / "core").is_dir(), name)
                self.assertTrue((target / "core" / "logging").is_dir(), name)
                if name == "widgets":
                    self.assertTrue((target / "core" / "binding").is_dir(), name)
                    self.assertTrue((target / "core" / "logging-ui").is_dir(), name)
                else:
                    self.assertTrue((target / "core" / "qml").is_dir(), name)


if __name__ == "__main__":
    unittest.main()
