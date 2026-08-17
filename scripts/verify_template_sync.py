#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
verify_template_sync.py — 校验工作区源码与 framework-template 模板的同步
=======================================================================

模块职责
--------
1. 对比工作区核心目录（core/、app/、ext/、model/）与框架模板（默认
   dist/mvvm-skills-pack/skills/core/create-mvvm-project/assets/framework-template/）
   的对应子目录；
2. 逐文件分类差异：完全一致 / 仅 EOL·BOM·行尾空白 / 内容差异 / 仅一侧存在；
3. 支持 allowlist（有意差异白名单）与 --exclude（完全忽略），把"文档化的
   刻意差异"与"真正的漂移"区分开；
4. 输出分类汇总报告，并以退出码表达校验结果。

为什么需要它（防漂移）
----------------------
模板是"一键生成新项目"的底稿：生成出的项目必须与工作区框架源码一致，
否则按模板生成的项目会带上陈旧/错误的框架代码。审计曾发现 41 个文件
仅存在 BOM/行尾差异（可接受），但也可能出现真内容差异（不可接受）。
本脚本让"Phase 2/3 的源码改动必须同步到模板"这一要求可自动检查。

退出码约定
----------
0 : 无内容级差异（差异全部在 allowlist 中），且（--strict 下）无仅-EOL 差异
1 : 存在内容差异 / 仅一侧存在的文件（非 allowlist）；
   或 --strict 下存在仅-EOL 差异
2 : 用法错误（模板目录 / 比较根 / allowlist 文件不存在）

默认比较范围
------------
仅 core/、app/、ext/、model/ 四个子目录（相对比较根）。
仓库根级文件（CMakeLists.txt、CMakePresets.json、README.md 等）、demo/、
tests/ 均不在默认范围——根级 CMakeLists.txt 存在文档化的 ARCH 差异，
demo/tests 属于项目专属骨架，刻意不纳入校验。

QML 变体说明
------------
脚本默认只对比 framework-template（Widgets 变体）。若以
--template .../framework-template-qml 传入 QML 变体，脚本按目录名自动
切换内置 allowlist 到"QML 变体差异集"（ext/binding、ext/logging 等
Widgets 专属扩展为 QML 变体的刻意排除项），避免误报。对比 QML 变体时
如需额外豁免，可再用 --allowlist 追加。

内置默认 allowlist（有意差异）
------------------------------
- ext/qml/** ：QML 桥接扩展，归属 framework-template-qml 变体；
  Widgets 模板刻意不含。
- ext/CMakeLists.txt ：工作区版本含 MEDIATOR_ENABLE_QML 门控（引用
  ext/qml 子目录），Widgets 模板刻意采用无 QML 门控的版本。
- build/、dist/、outputs/、docs/、.git/、.codegraph/、.omo/ 等仓库根级
  运行时产物（默认比较范围外，防御性列出，防止比较范围扩大时误报）。
QML 变体下自动追加：ext/binding/**、ext/logging/**、ext/CMakeLists.txt。

依赖：纯 Python 3 标准库，无第三方依赖；不硬编码绝对路径
（仓库内路径均由脚本自身位置推导）。
"""

import argparse
import fnmatch
import os
import sys

# Windows 控制台默认 GBK 编码，强制 stdout/stderr 用 UTF-8 输出，
# 保证中文报告在重定向/管道场景下不乱码（Python 3.7+ 支持，旧版静默跳过）。
try:
    sys.stdout.reconfigure(encoding="utf-8")
    sys.stderr.reconfigure(encoding="utf-8")
except (AttributeError, ValueError):
    pass

# ---------------------------------------------------------------------------
# 路径常量：全部基于脚本自身位置推导，禁止硬编码绝对路径
# ---------------------------------------------------------------------------
SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
REPO_ROOT = os.path.dirname(SCRIPT_DIR)  # scripts/ 的上一级即仓库根目录
DEFAULT_TEMPLATE = os.path.join(
    REPO_ROOT, "dist", "mvvm-skills-pack", "skills", "core",
    "create-mvvm-project", "assets", "framework-template",
)

# 参与同步校验的工作区核心子目录（相对比较根；与任务约定一致）
DEFAULT_SUBDIRS = ("core", "app", "ext", "model")

# ---------------------------------------------------------------------------
# 内置默认 allowlist（有意差异）
# 路径模式相对"比较根"书写（即 core/app/ext/model 所在目录），
# 支持 fnmatch glob：`**` 匹配任意层级，`dir/**` 亦覆盖 dir 本身。
# ---------------------------------------------------------------------------
DEFAULT_ALLOWLIST = [
    # 仓库根级运行时产物（默认比较范围外，防御性列出）
    "build/**", "dist/**", "outputs/**", "docs/**",
    ".git/**", ".codegraph/**", ".omo/**",
    # framework-template（Widgets 变体）刻意排除：
    #   ext/qml —— QML 桥接扩展，归属 framework-template-qml 变体；
    #   ext/CMakeLists.txt —— 工作区版含 MEDIATOR_ENABLE_QML 门控（引用
    #     ext/qml 子目录），Widgets 模板刻意采用无 QML 门控的版本。
    "ext/qml/**",
    "ext/CMakeLists.txt",
]

# QML 变体（--template 指向 framework-template-qml 时自动启用）：
# Widgets UI 扩展（binding/logging）为 QML 变体刻意排除项。
QML_VARIANT_ALLOWLIST = [
    "build/**", "dist/**", "outputs/**", "docs/**",
    ".git/**", ".codegraph/**", ".omo/**",
    "ext/binding/**",
    "ext/logging/**",
    "ext/CMakeLists.txt",
]


# ---------------------------------------------------------------------------
# 小工具
# ---------------------------------------------------------------------------
def log(msg):
    """打印普通日志（stdout）。"""
    print(msg)


def warn(msg):
    """打印警告日志（stderr，便于与正常输出区分）。"""
    print("[WARN] %s" % msg, file=sys.stderr)


def error(msg):
    """打印错误日志（stderr）。"""
    print("[ERROR] %s" % msg, file=sys.stderr)


def to_slash(path):
    """把路径统一为正斜杠形式，保证跨平台模式匹配一致。"""
    return path.replace("\\", "/")


def pattern_matches(patterns, relpath):
    """
    判断 relpath（正斜杠相对路径）是否命中任一 glob 模式。

    参数说明：
      - patterns：glob 模式列表（`**` 匹配任意层级）
      - relpath：要匹配的相对路径（正斜杠）
    返回值：命中任一模式返回 True
    """
    rp = to_slash(relpath)
    for pat in patterns:
        p = to_slash(pat)
        # 目录前缀模式：`dir/**` 同时覆盖 dir 本身与其下任意层级
        if p.endswith("/**"):
            prefix = p[:-3].rstrip("/")
            if rp == prefix or rp.startswith(prefix + "/"):
                return True
        elif fnmatch.fnmatch(rp, p):
            return True
    return False


def default_allowlist_for(template_dir):
    """
    按模板目录名选择内置 allowlist：
      目录名含 "qml" 视为 QML 变体（framework-template-qml），
      返回 QML_VARIANT_ALLOWLIST；否则返回 Widgets 变体默认列表。
    """
    name = os.path.basename(os.path.normpath(template_dir)).lower()
    if "qml" in name:
        return list(QML_VARIANT_ALLOWLIST)
    return list(DEFAULT_ALLOWLIST)


def read_allowlist_file(path):
    """
    读取允许列表文件：每行一个 glob 模式；`#` 开头为注释，空行忽略。

    返回值：模式列表；文件不存在返回 None（由调用方报错退出）。
    """
    if not os.path.isfile(path):
        return None
    patterns = []
    with open(path, "r", encoding="utf-8-sig") as f:
        for raw in f:
            line = raw.strip()
            if not line or line.startswith("#"):
                continue
            patterns.append(line)
    return patterns


def collect_files(root):
    """
    收集 root 下全部文件，返回 dict：相对路径(正斜杠) -> 绝对路径。
    目录不存在时返回空 dict（调用方据此判断单侧缺失）。
    """
    out = {}
    if not os.path.isdir(root):
        return out
    for dp, _dn, fn in os.walk(root):
        for name in fn:
            ap = os.path.join(dp, name)
            out[to_slash(os.path.relpath(ap, root))] = ap
    return out


def normalize_bytes(data):
    """
    把文件字节规范化为可比较的文本行：去 BOM、统一换行、去行尾空白。
    非 UTF-8 文本无法规范化，返回 None（交由调用方按内容差异处理）。
    """
    try:
        text = data.decode("utf-8-sig")
    except UnicodeDecodeError:
        return None
    return [ln.rstrip(" \t\r") for ln in text.splitlines()]


def compare_files(wpath, tpath):
    """
    比较工作区文件与模板文件。

    返回值：(kind, 说明文本)，kind ∈
      "identical"   字节完全一致
      "eol_only"    规范化后一致（仅 BOM / 行尾 / 行尾空白差异）
      "content_diff"规范化后仍不同（真实内容差异）
    """
    with open(wpath, "rb") as f:
        wb = f.read()
    with open(tpath, "rb") as f:
        tb = f.read()
    if wb == tb:
        return "identical", ""
    wn, tn = normalize_bytes(wb), normalize_bytes(tb)
    if wn is None or tn is None:
        return "content_diff", "非 UTF-8 文本，无法规范化比较"
    if wn == tn:
        return "eol_only", "仅 BOM / 行尾 / 行尾空白差异"
    return "content_diff", "内容差异（规范化后仍不同）"


# ---------------------------------------------------------------------------
# 比较主流程
# ---------------------------------------------------------------------------
def run_compare(args, allowlist):
    """
    遍历 DEFAULT_SUBDIRS 下两侧文件并分类。

    返回值：dict，键为分类名，值为条目列表
      "identical" 计数、 "eol" / "content" / "ws_only" / "tpl_only" /
      "allowlisted" 条目列表（条目 = (相对路径, 说明)）
    """
    buckets = {
        "identical": 0,
        "eol": [],
        "content": [],
        "ws_only": [],
        "tpl_only": [],
        "allowlisted": [],
    }
    for subdir in DEFAULT_SUBDIRS:
        wdir = os.path.join(args.compare_root, subdir)
        tdir = os.path.join(args.template, subdir)
        if not os.path.isdir(wdir) and not os.path.isdir(tdir):
            warn("子目录两侧均不存在，跳过：%s" % subdir)
            continue
        wfiles = collect_files(wdir)
        tfiles = collect_files(tdir)
        # 先应用 --exclude：完全忽略的文件不参与比较与报告
        if args.exclude:
            wfiles = {k: v for k, v in wfiles.items()
                      if not pattern_matches(args.exclude, subdir + "/" + k)}
            tfiles = {k: v for k, v in tfiles.items()
                      if not pattern_matches(args.exclude, subdir + "/" + k)}

        for rel in sorted(set(wfiles) | set(tfiles)):
            full_rel = subdir + "/" + rel
            if rel in wfiles and rel in tfiles:
                kind, reason = compare_files(wfiles[rel], tfiles[rel])
                if kind == "identical":
                    buckets["identical"] += 1
                elif kind == "eol_only":
                    buckets["eol"].append((full_rel, reason))
                else:  # content_diff：命中 allowlist 视为有意差异
                    if pattern_matches(allowlist, full_rel):
                        buckets["allowlisted"].append((full_rel, reason))
                    else:
                        buckets["content"].append((full_rel, reason))
            elif rel in wfiles:
                entry = (full_rel, "仅工作区存在（模板缺失）")
                if pattern_matches(allowlist, full_rel):
                    buckets["allowlisted"].append(entry)
                else:
                    buckets["ws_only"].append(entry)
            else:
                entry = (full_rel, "仅模板存在（工作区缺失）")
                if pattern_matches(allowlist, full_rel):
                    buckets["allowlisted"].append(entry)
                else:
                    buckets["tpl_only"].append(entry)
    return buckets


def dump_list(title, items):
    """打印分类清单（空则打印"无"）。"""
    log("[%s] %d 个" % (title, len(items)))
    for rel, why in items:
        log("  %s  --  %s" % (rel, why))


def report_and_exit(buckets, args):
    """
    输出汇总报告并计算退出码：
      内容级差异（content / ws_only / tpl_only，非 allowlist）→ 1；
      --strict 下存在仅-EOL 差异 → 1；否则 → 0。
    """
    n_content = len(buckets["content"])
    n_ws = len(buckets["ws_only"])
    n_tpl = len(buckets["tpl_only"])
    n_eol = len(buckets["eol"])
    n_fail = n_content + n_ws + n_tpl

    log("")
    log("===== 模板同步校验报告 =====")
    log("模板目录：%s" % os.path.abspath(args.template))
    log("比较根：%s" % os.path.abspath(args.compare_root))
    log("比较范围：%s" % ", ".join(DEFAULT_SUBDIRS))
    log("")
    dump_list("内容差异", buckets["content"])
    dump_list("仅工作区存在", buckets["ws_only"])
    dump_list("仅模板存在", buckets["tpl_only"])
    dump_list("仅 EOL/BOM 差异", buckets["eol"])
    dump_list("允许列表（有意差异，不计失败）", buckets["allowlisted"])
    log("汇总：内容差异 %d / 仅EOL %d / 仅工作区 %d / 仅模板 %d / "
        "allowlist %d / 完全一致 %d"
        % (n_content, n_eol, n_ws, n_tpl, len(buckets["allowlisted"]),
           buckets["identical"]))

    if n_fail:
        log("退出码：1（存在 %d 个内容级差异，需同步到模板）" % n_fail)
        return 1
    if args.strict and n_eol:
        log("退出码：1（--strict：存在 %d 个仅 EOL/BOM 差异）" % n_eol)
        return 1
    log("退出码：0（无内容级差异%s）"
        % ("（含 %d 个仅 EOL/BOM 差异）" % n_eol if n_eol else ""))
    return 0


# ---------------------------------------------------------------------------
# 参数解析与入口
# ---------------------------------------------------------------------------
def parse_args(argv):
    """解析命令行参数。"""
    p = argparse.ArgumentParser(
        prog="verify_template_sync.py",
        description="校验工作区源码（core/app/ext/model）与 framework-template "
                    "模板的同步，防止源码改动未同步到模板。",
    )
    p.add_argument("--template", default=DEFAULT_TEMPLATE, metavar="DIR",
                   help="模板目录（默认：<仓库>/dist/mvvm-skills-pack/skills/core/"
                        "create-mvvm-project/assets/framework-template）")
    p.add_argument("--compare-root", default=REPO_ROOT, metavar="DIR",
                   help="工作区比较根目录（默认：仓库根），其下 core/app/ext/model "
                        "参与比较")
    p.add_argument("--strict", action="store_true",
                   help="严格模式：仅 EOL/BOM 差异也返回退出码 1")
    p.add_argument("--exclude", action="append", default=[], metavar="PATTERN",
                   help="完全忽略的路径模式（fnmatch glob，`**` 匹配任意层级），"
                        "可重复指定，如 '**/binding_autogen.cpp'")
    p.add_argument("--allowlist", action="append", default=[], metavar="FILE",
                   help="追加允许列表文件（每行一个 glob 模式，# 注释），可重复；"
                        "命中视为有意差异，不计入失败")
    p.add_argument("--no-default-allowlist", action="store_true",
                   help="不使用内置默认 allowlist（此时所有差异均按真实差异报告）")
    return p.parse_args(argv)


def main(argv=None):
    """程序入口：参数解析 → 收集 allowlist → 比较 → 报告并退出。"""
    args = parse_args(argv)

    if not os.path.isdir(args.template):
        error("模板目录不存在：%s（可用 --template 指定）" % args.template)
        return 2
    if not os.path.isdir(args.compare_root):
        error("比较根目录不存在：%s（可用 --compare-root 指定）" % args.compare_root)
        return 2

    # 组装 allowlist：内置（可禁用）+ 用户追加文件
    allowlist = [] if args.no_default_allowlist else \
        default_allowlist_for(args.template)
    for f in args.allowlist:
        patterns = read_allowlist_file(f)
        if patterns is None:
            error("allowlist 文件不存在：%s" % f)
            return 2
        allowlist += patterns

    buckets = run_compare(args, allowlist)
    return report_and_exit(buckets, args)


if __name__ == "__main__":
    sys.exit(main())
