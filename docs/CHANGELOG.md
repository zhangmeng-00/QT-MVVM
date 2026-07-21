# 修改日志

## 2026-07-21

### 变更范围
- 发布前审查并整理 MVVM skills 分发包。
- 修复分发包内 core/governance skills 的中文乱码。
- 将 skill `description` 统一调整为 `Use when...` 触发格式。
- 将 companion skill 目录 `taste-skill` 重命名为 `design-taste-frontend`，保持目录名与 skill name 一致。
- 清理 `ui-ux-pro-max` 中不应发布的 Python `__pycache__`。
- 将包内 README 改写为适合 GitHub 发布的项目首页。
- 将根目录 `LICENSE` 复制到分发包根目录。
- 调整 `create_project.py`，生成含中文的文本文件时写出 UTF-8 BOM。
- 重新生成 `dist/mvvm-skills-pack.zip`。

### 主要修改
- 分发包结构：
  - `dist/mvvm-skills-pack/README.md`
  - `dist/mvvm-skills-pack/MANIFEST.md`
  - `dist/mvvm-skills-pack/LICENSE`
  - `dist/mvvm-skills-pack.zip`
- MVVM core skills：
  - `create-mvvm-project`
  - `refactor-to-mvvm-project`
  - `design-mvvm-framework`
  - `design-mediator-message`
  - `design-mediator-policy`
  - `write-app-bootstrapper`
  - `write-model`
  - `write-viewmodel`
  - `write-view`
  - `write-view-style`
- governance skills：
  - `project-design`
  - `project-planning`
  - `project-mvvm-contract`
  - `project-message-design`
  - `project-implementation`
  - `project-verification`
  - `project-review`
  - `project-retrospective`
- companion skills：
  - `design-taste-frontend`
  - `ui-ux-pro-max`

### 验证
- 等价 skill 结构校验通过：20 个 `SKILL.md`，20 个唯一 skill name，目录名与 frontmatter `name` 一致。
- `create_project.py` 临时创建项目通过，确认项目名替换、未选择 demo 时不复制 demo，生成 README 带 UTF-8 BOM。
- 安装脚本验证通过：Codex 默认安装 20 个 skills，Claude Code `-CoreOnly` 安装 10 个，OpenCode `-NoCompanions` 安装 18 个。
- 编码检查通过：分发包内 134 个文本文件均可严格 UTF-8 解码，含中文文件均带 BOM。
- zip 检查通过：`dist/mvvm-skills-pack.zip` 共 141 个条目，包含 20 个 `SKILL.md`、README、MANIFEST、LICENSE 和三套安装脚本。

### 备注
- 官方 `quick_validate.py` 仍因当前 Python 环境缺少 `yaml` 模块无法运行，本次使用不依赖 PyYAML 的等价结构校验替代。
- `design-taste-frontend` 作为 optional companion 体积较大，后续可考虑拆成独立 companion/vendor 包。

## 2026-06-05

### 变更范围
- 统一 Observe 层业务入口命名，减少 `handleData` / `ObserveData` 双入口混淆。
- 为退订信号增加 QVariant 参数，支持按 `typeName + tag` 精确匹配退订。
- 修复 Logger 便捷宏，补全 `LOG_FATAL` 并使用 `do { ... } while (0)` 包装。
- 删除 `ActorObserve` 中未使用的 `onActorInvoke` slot。
- 更新 README，使其更准确描述当前代码库状态。

### 备注
- 相关修改保持向后兼容：`handleData` 仍可被子类重写，旧的 `Unsubscribe(tag)` 行为保留。
- `Topic::m_lastValue` 保留，用于 `ValueChangedPolicy` 的新旧值比较。

## 2026-04-29

### 变更范围
- 整理架构文档，保留根目录 `README.md` 作为主要架构说明。
- 修复 Mediator/Topic 核心消息链中的 sticky replay 与退订边界问题。
- 修复 Modbus 模块订阅时序问题，并为 `ModbusMasterModel` 增加基础空指针防护。
- 新增 Qt Test 测试骨架，覆盖核心消息链、Policy 和 Modbus 基础防护。
- 整理 Modbus 构建边界，让主程序和 Modbus 测试共用 `MediatorModbus` 目标。

### 验证
- `TopicPolicyTests`、`ModbusModuleTests` 与完整 `ctest` 通过。
- 用户已在本机 VSCode 中确认 `MediatorMVAQt` 主程序构建成功。

## 2026-04-02

### 变更范围
- 将 x86/x64 与 Debug/Release 构建切换统一到 `CMakePresets.json`。
- 在根 `CMakeLists.txt` 中补充架构与 Qt 路径校验。
- 更新 VS Code 工程配置和 Superpowers 设计/实施文档。

### 备注
- 本地构建输出、IDE 配置和临时文件未纳入提交范围。

## 2026-03-24

### 变更范围
- 统一 Mediator Topic 的 tag 定义，减少业务和核心代码中的硬编码字符串。
- 同步完善当前框架实现对应的架构文档。
- 本次提交仅包含源码与文档，不包含构建产物和本地临时文件。
