#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
verify_skill_templates.py — MVVM Skills 防再生校验脚本
=========================================================

模块职责
--------
1. 遍历 dist/mvvm-skills-pack/skills/ 下所有 SKILL.md；
2. 提取其中的 ```cpp / ```c++ / ```c 围栏代码块；
3. 对每个代码块做"结构完整性检查"（括号/花括号配对）与 C++ 语法检查
   （优先 clang++ -fsyntax-only，无 clang 时回退 MSVC cl /Zs）；
4. 输出 通过 / 失败 / 跳过 汇总报告，并以退出码表达校验结果。

防再生机制
----------
SKILL.md 是手写文档，若其中教给 AI 的 API 调用与框架源码不一致
（例如调用了框架中不存在的成员函数），按 skill 生成的代码将无法编译。
本脚本把每个 cpp 代码块当作独立翻译单元做语法检查，让"文档漂移"
在合入前就被发现——这是防再生校验：保证手写文档不能再漂移出
编译不过的代码。

代码块分类（自动判定）
---------------------
- 头文件（.h）：含 `class ... : public` 且含 `Q_OBJECT`；
- cpp 片段：其余可编译内容，按片段包裹（自动追加 int main(){} 壳，
  并以 -include 强制预包含 Qt + 框架头文件后做语法检查）；
- 跳过：单行宏片段（如 Q_PROPERTY(...)），无法作为独立翻译单元。

退出码约定
----------
0  : 全部通过（或仅有跳过项）
1  : 存在编译/结构失败；或 --strict 下存在未能验证的代码块
2  : 用法错误（如 skills 目录不存在）

依赖
----
纯 Python 3 标准库，无第三方依赖。
语法检查工具链（按优先级）：
  - clang++（PATH 上存在时优先使用）
  - MSVC cl（通过 vswhere 定位 VS 安装目录，加载 vcvars64.bat 环境）
Qt include 路径来源（优先级从高到低）：
  --qt-include 参数 > 环境变量 QT_INCLUDE_DIR / QTDIR > 常见路径自动探测。
本脚本不硬编码任何绝对路径：仓库内路径均由脚本自身位置推导。
"""

import argparse
import glob
import os
import re
import shutil
import subprocess
import sys
import tempfile

# ---------------------------------------------------------------------------
# 路径常量：全部基于脚本自身位置推导，禁止硬编码绝对路径
# ---------------------------------------------------------------------------
SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
REPO_ROOT = os.path.dirname(SCRIPT_DIR)  # scripts/ 的上一级即仓库根目录
DEFAULT_SKILLS_DIR = os.path.join(REPO_ROOT, "dist", "mvvm-skills-pack", "skills")

# 框架头文件所在目录（相对仓库根），用于 -I 与预包含
DEFAULT_FRAMEWORK_DIRS = [
    "core", "core/actor", "core/mediator", "core/model", "core/policy",
    "core/viewmodel", "core/logging", "core/logging-ui", "core/binding",
    "core/qml", "app",
]

# 预包含头文件的推荐顺序（先依赖无关者，后依赖他人者；每个头文件自带
# #pragma once，顺序仅作确定性保证，不依赖严格拓扑排序）
FRAMEWORK_PREINCLUDE_ORDER = [
    "ISubscriptionPolicy.h", "AlwaysPolicy.h", "ValueChangedPolicy.h",
    "Observe.h", "Topic.h", "Mediator.h",
    "ActorObserve.h", "IModel.h", "BaseModel.h", "BaseViewModel.h",
    "LogEntry.h", "Logger.h", "Binding.h", "BindingHelper.h",
]

# 候选标准：Qt 5.15 在 MSVC 2019 下 C++17 通常可直接编译，失败则回退 C++14
STD_VARIANTS = ("c++17", "c++14")

# 围栏代码块匹配：```cpp / ```c++ / ```c，info 串后允许附加属性
FENCE_RE = re.compile(
    r"^ {0,3}```[ \t]*(cpp|c\+\+|c)(?=[ \t\r\n])[^\n]*\n(.*?)^ {0,3}```[ \t]*\r?$",
    re.MULTILINE | re.DOTALL,
)

CLASS_RE = re.compile(r"\bclass\s+\w+\s*:\s*(?:public|private|protected)\b")
HAS_MAIN_RE = re.compile(r"\bint\s+main\s*\(")

# Qt 预包含的两个候选方案：伞头文件 or 逐个头文件
QT_UMBRELLA = "#include <QtCore>\n#include <QtGui>\n#include <QtWidgets>\n"
QT_INDIVIDUAL = (
    "#include <QObject>\n#include <QString>\n#include <QVariant>\n"
    "#include <QColor>\n#include <QWidget>\n#include <QLabel>\n#include <QPushButton>\n"
)


# ---------------------------------------------------------------------------
# 小工具
# ---------------------------------------------------------------------------
def log(msg):
    """打印普通日志。"""
    print(msg)


def warn(msg):
    """打印警告日志（stderr，便于与正常输出区分）。"""
    print("[WARN] %s" % msg, file=sys.stderr)


def error(msg):
    """打印错误日志。"""
    print("[ERROR] %s" % msg, file=sys.stderr)


def sanitize(name):
    """把 skill 名清理为可用于临时文件名的安全字符串。"""
    return re.sub(r"[^A-Za-z0-9_.-]", "_", name)


def run(cmd, timeout=120, env=None):
    """
    执行外部命令并捕获输出。

    参数说明：
      - cmd：命令参数列表
      - timeout：超时秒数，超时视为失败
      - env：附加环境（None 表示继承当前进程环境）
    返回值：(返回码, 合并后的 stdout+stderr 文本)；超时返回 (-1, "timeout")
    """
    try:
        p = subprocess.run(cmd, capture_output=True, text=True,
                           timeout=timeout, env=env)
        return p.returncode, (p.stdout or "") + (p.stderr or "")
    except subprocess.TimeoutExpired:
        return -1, "command timeout after %ds" % timeout


def first_error_line(output):
    """
    从编译器输出中提取第一条 error/fatal 行，用于报告；超长截断。
    提取不到时回退到首行文本。
    """
    for line in output.splitlines():
        low = line.lower()
        if "error" in low or "fatal" in low:
            line = line.strip()
            return line[:240] if len(line) > 240 else line
    lines = [ln.strip() for ln in output.splitlines() if ln.strip()]
    if not lines:
        return "<编译器无输出>"
    first = lines[0]
    return first[:240] if len(first) > 240 else first


# ---------------------------------------------------------------------------
# 代码块提取与分类
# ---------------------------------------------------------------------------
def find_skill_files(skills_dir):
    """
    递归查找 skills 目录下所有 SKILL.md。

    参数说明：
      - skills_dir：SKILL.md 根目录
    返回值：SKILL.md 绝对路径列表；目录不存在返回 None
    """
    if not os.path.isdir(skills_dir):
        return None
    return sorted(glob.glob(os.path.join(skills_dir, "**", "SKILL.md"),
                            recursive=True))


def extract_blocks(md_files, skills_dir):
    """
    从所有 SKILL.md 中提取 cpp/c++/c 围栏代码块。

    每个块记录：来源文件、语言、代码文本、代码块在 SKILL.md 中的起始行号。
    """
    blocks = []
    for md in md_files:
        try:
            with open(md, "r", encoding="utf-8-sig", newline="") as f:
                content = f.read()
        except OSError as exc:
            warn("无法读取 %s：%s" % (md, exc))
            continue
        # 相对 skills 根目录显示路径（relpath 跨盘符会抛异常，故不相对仓库根）
        rel = os.path.relpath(md, skills_dir)
        for m in FENCE_RE.finditer(content):
            line_no = content[:m.start()].count("\n") + 1
            blocks.append({
                "file": md,
                "rel": rel,
                "lang": m.group(1),
                "code": m.group(2),
                "line": line_no,
            })
    return blocks


def classify_block(code):
    """
    自动判定代码块种类：
      - "h"   ：头文件（含 `class ... : public` 且含 `Q_OBJECT`）
      - "cpp" ：可包裹编译的 cpp 片段
      - None  ：无法作为独立翻译单元（单行宏片段，如 Q_PROPERTY(...)）
    """
    if not code.strip():
        return None
    if CLASS_RE.search(code) and "Q_OBJECT" in code:
        return "h"
    lines = [ln for ln in code.splitlines() if ln.strip()]
    # 单行片段且无分号/花括号（宏用法、注释等）：跳过
    if len(lines) <= 1 and ";" not in code and "{" not in code and "}" not in code:
        return None
    return "cpp"


def check_structural(code):
    """
    代码块完整性检查：括号/花括号/方括号配对，并忽略注释、字符串、
    字符字面量、原始字符串内的内容。用于在编译前快速发现被截断的块，
    也是 --skip-cpp 模式下的唯一检查。

    返回值：(是否平衡, 失败原因)
    """
    depth = paren = bracket = 0
    i, n = 0, len(code)
    state = "code"  # code / line / block / string / char / rawstring
    while i < n:
        c, nxt = code[i], code[i + 1] if i + 1 < n else ""
        if state == "code":
            if c == "/" and nxt == "/":
                state = "line"; i += 2; continue
            if c == "/" and nxt == "*":
                state = "block"; i += 2; continue
            if c == '"':
                state = "string"; i += 1; continue
            if c == "'":
                state = "char"; i += 1; continue
            # 原始字符串 R"( ... )"
            if c == "R" and nxt == '"' and code[i + 2:i + 3] == "(":
                end = code[i + 2:].find(')"')
                if end == -1:
                    return False, "原始字符串未闭合"
                i += 2 + end + 2
                continue
            if c == "{":
                depth += 1
            elif c == "}":
                depth -= 1
                if depth < 0:
                    return False, "多余的右花括号 '}'"
            elif c == "(":
                paren += 1
            elif c == ")":
                paren -= 1
                if paren < 0:
                    return False, "多余的右圆括号 ')'"
            elif c == "[":
                bracket += 1
            elif c == "]":
                bracket -= 1
                if bracket < 0:
                    return False, "多余的右方括号 ']'"
        elif state == "line":
            if c == "\n":
                state = "code"
        elif state == "block":
            if c == "*" and nxt == "/":
                state = "code"; i += 2; continue
        elif state == "string":
            if c == "\\":
                i += 2; continue
            if c == '"':
                state = "code"
            elif c == "\n":
                return False, "字符串未闭合"
        elif state == "char":
            if c == "\\":
                i += 2; continue
            if c == "'":
                state = "code"
            elif c == "\n":
                return False, "字符字面量未闭合"
        i += 1
    if state == "block":
        return False, "块注释未闭合"
    if state == "string":
        return False, "字符串未闭合"
    if state == "char":
        return False, "字符字面量未闭合"
    if depth or paren or bracket:
        return False, "括号不平衡（%d 花括号 / %d 圆括号 / %d 方括号未闭合）" % (
            depth, paren, bracket)
    return True, ""


# ---------------------------------------------------------------------------
# 编译环境：Qt include 探测、编译器探测、预包含头文件组装
# ---------------------------------------------------------------------------
def qt_subdirs(base):
    """返回 base 下形如 Qt* 的子目录（如 include/QtCore），用于 -I。"""
    out = []
    try:
        for name in sorted(os.listdir(base)):
            if name.startswith("Qt") and os.path.isdir(os.path.join(base, name)):
                out.append(os.path.join(base, name))
    except OSError:
        pass
    return out


def discover_qt_include(explicit):
    """
    收集 Qt include 目录（去重保序）：
      1. --qt-include 显式指定（含其下 Qt* 子目录）
      2. 环境变量 QT_INCLUDE_DIR / QTDIR
      3. 常见路径自动探测（C:\\Qt\\<版本>\\<kit>\\include、/usr/include/qt5 等）
    """
    roots = list(explicit)
    for d in explicit:
        roots += qt_subdirs(d)
    for var, join_include in (("QT_INCLUDE_DIR", False), ("QTDIR", True)):
        val = os.environ.get(var)
        if not val:
            continue
        base = os.path.join(val, "include") if join_include else val
        roots.append(base)
        roots += qt_subdirs(base)
    # 常见路径自动探测（仅在 Windows 上探测 C:\Qt；其余平台探测系统 Qt 路径）
    if os.name == "nt":
        qt_root = r"C:\Qt"
        if os.path.isdir(qt_root):
            for ver in sorted(os.listdir(qt_root), reverse=True):
                vdir = os.path.join(qt_root, ver)
                if not os.path.isdir(vdir):
                    continue
                for kit in sorted(os.listdir(vdir), reverse=True):
                    inc = os.path.join(vdir, kit, "include")
                    if os.path.isdir(inc):
                        roots.append(inc)
                        roots += qt_subdirs(inc)
                        break
    else:
        for p in ("/usr/include/qt5", "/usr/include/x86_64-linux-gnu/qt5",
                  "/usr/include/qt6", "/opt/Qt"):
            if os.path.isdir(p):
                roots.append(p)
                roots += qt_subdirs(p)
    seen, out = set(), []
    for r in roots:
        rn = os.path.normpath(r)
        if rn not in seen and os.path.isdir(rn):
            seen.add(rn)
            out.append(rn)
    return out


def detect_msvc():
    """
    通过 vswhere 定位 Visual Studio 安装目录，加载 vcvars64.bat 的环境变量。
    返回值：("msvc", vcvars_path, env) 或 None
    """
    pf = os.environ.get("ProgramFiles(x86)", r"C:\Program Files (x86)")
    vswhere = os.path.join(pf, "Microsoft Visual Studio", "Installer", "vswhere.exe")
    if not os.path.isfile(vswhere):
        return None
    try:
        r = subprocess.run(
            [vswhere, "-latest", "-products", "*",
             "-requires", "Microsoft.VisualStudio.Component.VC.Tools.x86.x64",
             "-property", "installationPath"],
            capture_output=True, text=True, timeout=60)
    except OSError:
        return None
    path = r.stdout.strip()
    if not path:
        return None
    vcvars = os.path.join(path, "VC", "Auxiliary", "Build", "vcvars64.bat")
    if not os.path.isfile(vcvars):
        return None
    env = load_vcvars_env(vcvars)
    if env is None:
        return None
    return ("msvc", vcvars, env)


def load_vcvars_env(vcvars):
    """
    运行 vcvars64.bat 并捕获它设置的环境变量，供后续 cl 子进程使用
    （cl 需要 INCLUDE/LIB/PATH 等才能找到 MSVC 标准库与链接器）。

    注意：必须用 shell=True 原样把命令交给 cmd /c —— 若用列表参数，
    subprocess 的 list2cmdline 会把内嵌引号转义成 \\"，导致 cmd 解析失败。
    """
    cmdline = 'call "%s" >nul 2>&1 && set' % vcvars
    try:
        p = subprocess.run(cmdline, shell=True, capture_output=True, text=True,
                           timeout=90)
    except OSError:
        return None
    if p.returncode != 0:
        return None
    env = dict(os.environ)
    for line in p.stdout.splitlines():
        if "=" not in line:
            continue
        k, v = line.split("=", 1)
        if re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*", k):
            env[k] = v
    return env


def detect_compiler(choice):
    """
    探测语法检查编译器，优先级：
      - clang++（PATH 上）
      - MSVC cl（经 vswhere + vcvars64.bat）
    返回值：{"type": "clang"|"msvc", "path": ...|"env": ...} 或 None
    """
    if choice in ("auto", "clang"):
        cc = shutil.which("clang++")
        if cc:
            return {"type": "clang", "path": cc}
        if choice == "clang":
            return None
    if choice in ("auto", "msvc"):
        found = detect_msvc()
        if found:
            return {"type": "msvc", "path": found[1], "env": found[2]}
    return None


def framework_headers():
    """
    收集要强制预包含的框架头文件（绝对路径列表，去重）：
      1. FRAMEWORK_PREINCLUDE_ORDER 中在框架目录内存在的头文件（保序）
      2. core/、app/ 下其余头文件（字母序，兜底）
    """
    ordered, seen = [], set()
    for rel in FRAMEWORK_PREINCLUDE_ORDER:
        for d in DEFAULT_FRAMEWORK_DIRS:
            p = os.path.join(REPO_ROOT, d, rel)
            if os.path.isfile(p) and p not in seen:
                seen.add(p)
                ordered.append(p)
                break
    for pattern in ("core/**/*.h", "app/*.h"):
        for p in sorted(glob.glob(os.path.join(REPO_ROOT, pattern), recursive=True)):
            if p not in seen:
                seen.add(p)
                ordered.append(p)
    return ordered


def framework_include_dirs(extra, skills_dir):
    """收集框架头文件所在目录（含仓库根），用于 -I，去重保序。"""
    dirs = [os.path.join(REPO_ROOT, d) for d in DEFAULT_FRAMEWORK_DIRS]
    dirs.append(REPO_ROOT)
    # 两套生成模板提供示例所引用的真实应用类、业务 Tag 和 QML 类型注册。
    for variant in ("framework-template", "framework-template-qml"):
        dirs.append(os.path.join(skills_dir, "core", "create-mvvm-project",
                                 "assets", variant, "demo", "sinewave"))
    dirs.extend(extra)
    seen, out = set(), []
    for d in dirs:
        dn = os.path.normpath(os.path.abspath(d))
        if dn not in seen and os.path.isdir(dn):
            seen.add(dn)
            out.append(dn)
    return out


def qt_section(name):
    """返回 Qt 预包含代码片段（伞头 or 逐个头文件）。"""
    return QT_UMBRELLA if name == "umbrella" else QT_INDIVIDUAL


def framework_section(headers):
    """返回框架头文件预包含代码片段。"""
    lines = ["", "// ---- 框架头文件（由 verify_skill_templates.py 自动预包含）----"]
    lines += ['#include "%s"' % h for h in headers]
    return "\n".join(lines) + "\n"


# ---------------------------------------------------------------------------
# 语法检查执行
# ---------------------------------------------------------------------------
def clang_syntax_cmd(cc, tu_path, inc_dirs, preinclude, std, as_c):
    """构造 clang++ -fsyntax-only 命令。"""
    cmd = [cc, "-fsyntax-only"]
    cmd += ["-x", "c"] if as_c else ["-x", "c++"]
    cmd += ["-std=" + std, "-include", preinclude]
    for d in inc_dirs:
        cmd += ["-I", d]
    cmd += ["--", tu_path]
    return cmd


def msvc_syntax_cmd(env, tu_path, inc_dirs, preinclude, std, as_c):
    """构造 MSVC cl /Zs（仅语法检查）命令；env 已含 vcvars 环境。"""
    cmd = ["cl", "/nologo", "/Zs", "/EHsc", "/utf-8", "/std:" + std]
    cmd += ["/TC"] if as_c else ["/TP"]
    cmd += ["/FI", preinclude]
    for d in inc_dirs:
        cmd += ["/I", d]
    cmd.append(tu_path)
    return cmd, env


def syntax_check(compiler, tu_path, inc_dirs, preinclude, std, as_c=False):
    """
    对单个翻译单元做语法检查（不链接、不生成二进制）。

    返回值：(通过?, 编译器输出文本)
    """
    if compiler["type"] == "msvc":
        cmd, env = msvc_syntax_cmd(compiler["env"], tu_path, inc_dirs,
                                   preinclude, std, as_c)
    else:
        cmd = clang_syntax_cmd(compiler["path"], tu_path, inc_dirs,
                               preinclude, std, as_c)
        env = None
    rc, out = run(cmd, env=env)
    return rc == 0, out


def probe(compiler, inc_dirs, preinclude_content, std, tmpdir):
    """
    探测给定 (std, Qt 预包含方案) 能否建立可用的编译环境：
    编译一个仅含预包含头文件的空翻译单元。

    返回值：(通过?, 输出文本)
    """
    probe_path = os.path.join(tmpdir, "probe.cpp")
    with open(probe_path, "w", encoding="utf-8", newline="\n") as f:
        f.write(preinclude_content + "\n")
    return syntax_check(compiler, probe_path, inc_dirs, probe_path, std)


def prepare_environment(compiler, inc_dirs, headers, no_framework, tmpdir, verbose):
    """
    分两阶段探测并确定最终编译参数：
      阶段1：仅 Qt 预包含能否编译（验证 Qt include 配置）；
      阶段2：Qt + 框架头文件预包含能否编译（验证框架头文件自洽）。

    返回值：
      (std, qt方案名, 是否含框架预包含, 阶段1错误输出或None)
      —— 若阶段1全失败返回 None，表示无法建立编译环境。
    """
    fallback = None
    qt_variants = (("umbrella", QT_UMBRELLA), ("individual", QT_INDIVIDUAL))
    for std in STD_VARIANTS:
        for name, qt_part in qt_variants:
            ok1, out1 = probe(compiler, inc_dirs, qt_part, std, tmpdir)
            if not ok1:
                if verbose:
                    warn("Qt 探测失败 (std=%s, %s)：%s"
                         % (std, name, first_error_line(out1)))
                continue
            if fallback is None:
                fallback = (std, name, False, out1)
            if headers and not no_framework:
                content = qt_part + framework_section(headers)
                ok2, out2 = probe(compiler, inc_dirs, content, std, tmpdir)
                if ok2:
                    return (std, name, True, None)
                # 保留框架预包含失败输出，供告警展示具体错误
                fallback = (std, name, False, out2)
                if verbose:
                    warn("框架预包含失败 (std=%s)：%s"
                         % (std, first_error_line(out2)))
            else:
                return (std, name, False, None)
    return fallback


# ---------------------------------------------------------------------------
# 主流程
# ---------------------------------------------------------------------------
def parse_args(argv):
    """解析命令行参数。"""
    p = argparse.ArgumentParser(
        prog="verify_skill_templates.py",
        description="MVVM Skills 防再生校验：遍历 SKILL.md 中的 C++ 代码块并做"
                    "语法检查，确保手写文档不会教出编译不过的代码。",
    )
    p.add_argument("--skills-dir", default=None, metavar="DIR",
                   help="SKILL.md 根目录（默认：<仓库>/dist/mvvm-skills-pack/skills）")
    p.add_argument("--qt-include", action="append", default=[], metavar="DIR",
                   help="Qt include 目录，可重复指定；也可用环境变量 "
                        "QT_INCLUDE_DIR / QTDIR，未指定时自动探测常见路径")
    p.add_argument("--framework-include", action="append", default=[], metavar="DIR",
                   help="附加框架 include 目录（默认自动加入仓库 core/ 等目录），可重复")
    p.add_argument("--no-framework-preinclude", action="store_true",
                   help="不自动预包含框架头文件（core/ 等），只预包含 Qt 头文件")
    p.add_argument("--strict", action="store_true",
                   help="严格模式：未配置 Qt include / 无可用编译器导致无法验证的"
                        "代码块也判定为失败")
    p.add_argument("--skip-cpp", action="store_true",
                   help="跳过编译，只做代码块结构完整性检查（括号配对等）")
    p.add_argument("--fragment", action="store_true",
                   help="显式声明 cpp 代码块按片段处理：自动包裹 #include <QObject> "
                        "+ int main(){} 壳再语法检查（默认已对无 main 的块自动包裹，"
                        "此参数仅为显式声明，行为一致）")
    p.add_argument("--compiler", choices=("auto", "clang", "msvc"), default="auto",
                   help="语法检查编译器：auto=优先 clang++，其次 MSVC cl（默认 auto）")
    p.add_argument("-v", "--verbose", action="store_true",
                   help="输出详细日志（含探测失败原因与编译器完整错误输出）")
    return p.parse_args(argv)


def main(argv=None):
    """程序入口：遍历 → 提取 → 分类 → 结构检查 → 语法检查 → 报告并退出。"""
    args = parse_args(argv)

    skills_dir = args.skills_dir or DEFAULT_SKILLS_DIR
    md_files = find_skill_files(skills_dir)
    if md_files is None:
        error("skills 目录不存在：%s（可用 --skills-dir 指定）" % skills_dir)
        return 2
    if not md_files:
        warn("在 %s 下未找到任何 SKILL.md" % skills_dir)
        return 0

    blocks = extract_blocks(md_files, skills_dir)
    if not blocks:
        log("未发现任何 ```cpp / ```c++ / ```c 代码块，无需校验。")
        return 0

    # 分类 + 结构完整性检查
    for b in blocks:
        b["kind"] = classify_block(b["code"])
        b["struct_ok"], b["struct_reason"] = check_structural(b["code"])
        b["status"] = None   # 最终状态：PASS / FAIL / SKIP
        b["reason"] = ""

    # ===== --skip-cpp 模式：只做结构完整性检查 =====
    if args.skip_cpp:
        for b in blocks:
            if b["kind"] is None:
                b["status"] = "SKIP"
                b["reason"] = "无法分类（宏/单行片段，不能作为独立翻译单元）"
            elif b["struct_ok"]:
                b["status"] = "PASS"
                b["reason"] = "结构完整（跳过编译）"
            else:
                b["status"] = "FAIL"
                b["reason"] = "结构不完整：" + b["struct_reason"]
        return report_and_exit(blocks, md_files, args,
                               env_desc="--skip-cpp（未调用编译器）")

    # ===== 编译环境准备 =====
    compiler = detect_compiler(args.compiler)
    qt_incs = discover_qt_include(args.qt_include)
    headers = [] if args.no_framework_preinclude else framework_headers()
    inc_dirs = qt_incs + framework_include_dirs(args.framework_include, skills_dir)

    env_desc = ""
    with tempfile.TemporaryDirectory(prefix="mvvm_skill_check_") as tmpdir:
        # 1) 无编译器
        if compiler is None:
            reason = "未找到可用的语法检查编译器（clang++ 或 MSVC cl）"
            return mark_unverified(blocks, reason, args, md_files)
        env_desc = "clang++ (%s)" % compiler["path"] if compiler["type"] == "clang" \
            else "MSVC cl（%s）" % compiler["path"]

        # 2) 无 Qt include
        if not qt_incs:
            reason = "未配置 Qt include 路径（用 --qt-include 或环境变量 QT_INCLUDE_DIR）"
            return mark_unverified(blocks, reason, args, md_files)

        # 3) 编译环境探测
        prepared = prepare_environment(compiler, inc_dirs, headers,
                                       args.no_framework_preinclude,
                                       tmpdir, args.verbose)
        if prepared is None:
            reason = ("无法建立可用的编译环境：Qt include 探测全部失败"
                      "（检查 --qt-include 路径是否正确）")
            return mark_unverified(blocks, reason, args, md_files)

        std, qt_name, with_framework, probe_out = prepared
        preinclude = qt_section(qt_name)
        if with_framework:
            preinclude += framework_section(headers)
        preinclude_path = os.path.join(tmpdir, "preinclude.h")
        with open(preinclude_path, "w", encoding="utf-8", newline="\n") as f:
            f.write(preinclude)

        if args.verbose:
            log("编译环境：%s，std=%s，Qt 方案=%s，框架预包含=%s，include 目录=%d 个"
                % (env_desc, std, qt_name,
                   "是(%d 个头文件)" % len(headers) if with_framework else "否",
                   len(inc_dirs)))
            if not with_framework and headers:
                warn("框架头文件预包含失败（示例：%s），代码块可能因缺少框架上下文"
                     "而误报失败" % first_error_line(probe_out))

        # ===== 逐个代码块语法检查 =====
        for idx, b in enumerate(blocks):
            if b["kind"] is None:
                b["status"] = "SKIP"
                b["reason"] = "无法分类（宏/单行片段，不能作为独立翻译单元）"
                continue
            if not b["struct_ok"]:
                b["status"] = "FAIL"
                b["reason"] = "结构不完整：" + b["struct_reason"]
                continue

            # 写入临时翻译单元（文件名含 skill 名，便于从编译器错误定位来源）
            skill_name = os.path.basename(os.path.dirname(b["rel"]))
            ext = "h" if b["kind"] == "h" else b["lang"]
            fname = "%s_%04d.%s" % (sanitize(skill_name), idx, ext)
            tu_path = os.path.join(tmpdir, fname)
            content = b["code"]
            if b["kind"] == "cpp" and not HAS_MAIN_RE.search(content):
                # 片段模式：追加 int main(){} 壳，使其可作独立翻译单元
                content += "\nint main() { return 0; }\n"
            with open(tu_path, "w", encoding="utf-8", newline="\n") as f:
                f.write(content)

            ok, out = syntax_check(compiler, tu_path, inc_dirs,
                                   preinclude_path, std, as_c=(b["lang"] == "c"))
            if ok:
                b["status"] = "PASS"
                b["reason"] = "语法检查通过"
            else:
                b["status"] = "FAIL"
                b["reason"] = first_error_line(out)
                if args.verbose:
                    warn("---- %s 完整输出 ----\n%s" % (b["rel"], out.strip()))

    return report_and_exit(blocks, md_files, args, env_desc)


def mark_unverified(blocks, reason, args, md_files):
    """环境不可用：所有可编译块标记为 SKIP(警告)；--strict 下视为失败。"""
    for b in blocks:
        if b["kind"] is None:
            b["status"] = "SKIP"
            b["reason"] = "无法分类（宏/单行片段，不能作为独立翻译单元）"
        else:
            b["status"] = "SKIP"
            b["reason"] = "无法验证：" + reason
    warn(reason + "，所有语法检查已跳过（--strict 将把未验证块判定为失败）")
    return report_and_exit(blocks, md_files, args, env_desc="未建立编译环境")


def report_and_exit(blocks, md_files, args, env_desc):
    """
    输出汇总报告并计算退出码：
      0 = 无失败；
      1 = 存在编译/结构失败，或 --strict 下存在未能验证的块。
    """
    counts = {"PASS": 0, "FAIL": 0, "SKIP": 0}
    for b in blocks:
        counts[b["status"]] += 1

    log("\n===== 校验报告 =====")
    log("SKILL.md 文件数：%d    代码块总数：%d    编译器：%s"
        % (len(md_files), len(blocks), env_desc or "无"))
    for idx, b in enumerate(blocks):
        tag = "[%s]" % b["status"]
        kind = b["kind"] or "?"
        log("%s %s:%d 块#%d [%s/%s]  %s"
            % (tag, b["rel"], b["line"], idx, kind, b["lang"],
               b["reason"]))
    log("汇总：通过 %d / 失败 %d / 跳过 %d"
        % (counts["PASS"], counts["FAIL"], counts["SKIP"]))

    if counts["FAIL"]:
        log("退出码：1（存在 %d 个失败代码块）" % counts["FAIL"])
        return 1
    if args.strict and counts["SKIP"] and any(
            b["status"] == "SKIP" and b["kind"] is not None for b in blocks):
        log("退出码：1（--strict：存在无法验证的代码块）")
        return 1
    log("退出码：0（全部通过）")
    return 0


if __name__ == "__main__":
    sys.exit(main())
