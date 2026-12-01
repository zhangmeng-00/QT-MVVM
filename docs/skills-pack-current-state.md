# MVVM Skills 包当前状态说明

> 用途：供你（用户）判断当前 Skills 包与最初设计（`docs/superpowers/specs/`）的偏差，决定后续修改方向。
> 初始审计日期：2026-08-13  
> 最后同步日期：2026-08-24
> 审计范围：`dist/mvvm-skills-pack/` 全部 skill + 包级文档，对照 `docs/superpowers/specs/` 原始设计规格

---

## 一、当前 Skills 包结构

```
dist/mvvm-skills-pack/skills/
├── core/         13 个  ← 原始设计 10 个 + QML 扩展新增 3 个
│   ├── create-mvvm-project          # 项目模板创建（新增 --qml 选项）
│   ├── refactor-to-mvvm-project     # 现有项目重构（新增 QML 迁移路径）
│   ├── design-mvvm-framework        # 总纲编排（新增 View 技术栈分流）
│   ├── design-mediator-message      # tag/type 契约（新增 Qt 通用类型优先原则）
│   ├── design-mediator-policy       # 订阅策略
│   ├── write-app-bootstrapper       # 应用层 Bootstrap + Widgets/QML 启动生命周期
│   ├── write-model                  # Model（未变）
│   ├── write-viewmodel              # ViewModel（新增 QML 注册指导 + 虚方法契约）
│   ├── write-view                   # Widgets View（已改虚方法契约）
│   ├── write-view-style             # QSS 样式（未变）
│   ├── write-qml-view               # ★QML 新增：QML View 编写
│   ├── design-qml-binding           # ★QML 新增：绑定模式决策
│   └── write-qml-style              # ★QML 新增：QML 主题化
├── companions/   2 个（与原始设计数量一致）
│   ├── ui-ux-pro-max                # UI/UX 建议
│   └── design-taste-frontend        # 设计审美
└── governance/   8 个（与设计一致，未增减）
    ├── project-design / project-planning / project-mvvm-contract
    ├── project-message-design / project-implementation
    ├── project-verification / project-review / project-retrospective
```

**附模板资产**：`core/create-mvvm-project/assets/` 下现有两个模板变体：
- `framework-template/`（Widgets：QApplication + core/binding）
- `framework-template-qml/`（QML：QGuiApplication + core/qml，不含 binding）

---

## 二、与最初设计的偏差清单

### A. 无偏差（正确落地，符合框架源码）

| 项 | 说明 |
|----|------|
| **write-viewmodel 契约修复** | `BaseViewModel` 已补齐与 `BaseModel` 一致的 `RegisterHandler(s)` 和 Enqueue/Drain 分发；派生 ViewModel 不再覆盖 `ObserveData` |
| **write-app-bootstrapper 路径** | 原始设计中的框架级 `ModelBootstrapper` 已由应用 target 内的 `Bootstrap.h/.cpp` 契约取代：`InstallAll` 在 View/QML 加载前通过 `AppContext::AddComponent<T>()` 装配全局 Model，`Shutdown` 在 `app.exec()` 返回后反向关闭资源并 `RemoveComponent`，清空状态且支持再次安装；Bootstrap 不放入 `app/`，也不创建 View/ViewModel |
| **write-view 虚方法契约** | 原始设计写"事件转发给 ViewModel 公共入口"。已改为"控件事件只调 BaseViewModel 虚方法（onClicked 等）"，与 12 个 `Q_INVOKABLE virtual` 方法一致 |
| **8 个 governance skill** | 齐全、职责一致、均有禁止事项+自查清单、frontmatter 仅 name/description |
| **project-mvvm-contract QML 红线** | 已加三条 QML 红线（View 不调 Model / JS 不写业务 / Bridge 白名单例外），符合你的要求 |
| **install 脚本** | 按目录复制，3 个新 QML skill 自动纳入，无需改动 |

### B. 高风险偏差（已修复）

| # | 位置 | 偏差点 | 严重度 |
|---|------|--------|--------|
| B1 | `MANIFEST.md` | ~~Core/Companion 清单和模板资产未同步 QML 扩展~~ → **已修复**：当前列出 13 个 core、2 个 companions、8 个 governance，并列出 `framework-template-qml/` | 已解决 |
| B2 | `README.md` | ~~数量、分组、QML 红线与流程未同步~~ → **已修复**：当前列出 13 core + 2 companions、QML 工作流、事件/数据双通道、EventIds、消息载荷优先级、Model/ViewModel 不同订阅注册契约与 QML 红线 | 已解决 |

### C. 中风险偏差（已修复）

| # | 位置 | 偏差点 | 严重度 |
|---|------|--------|--------|
| C1 | `governance/project-mvvm-contract` | ~~QML 红线已加但调用清单未含 QML skills~~ → **已修复**：QML 路径明确调用 write-qml-view / design-qml-binding / write-qml-style | 已解决 |
| C2 | `governance/project-implementation` | ~~实施调用清单未含 QML skills~~ → **已修复**：QML 实施路径、EventIds、禁止具体 VM 业务调用规则已加入 | 已解决 |

### D. 低风险偏差（结构/一致性）

| # | 位置 | 偏差点 |
|---|------|--------|
| D1 | `create-mvvm-project` | 缺独立"触发场景/输入/输出契约"节（原设计要求输出模板来源/排除清单） |
| D2 | `design-mediator-policy` | 新增 Policy 要求缺"线程/重入约束"（原设计 split §2.2 明确要求） |
| D3 | `design-qml-binding` | 缺"输入契约/输出契约"节（其他 skill 有） |
| D4 | 全部 | 节顺序不统一（write-qml-view 自查清单在"不负责"之前；create-mvvm-project 无"不负责"独立节） |
| D5 | 全部 | 节命名不统一（输入契约/输出契约/推荐输出/推荐模式/使用流程/决策矩阵混用） |
| D6 | frontmatter | description 双语覆盖不均：原 8 个纯英文，create-mvvm-project、design-mvvm-framework + 3 个 QML skill 为英中双语 |
| D7 | `design-mediator-message` | 新增"类型选择原则"（Qt 通用类型优先）是增强，非原始设计内容 |
| D8 | 3 个新 QML skill | ~~缺 `agents/openai.yaml`~~ → **已修复**：write-qml-view、design-qml-binding、write-qml-style 均已补齐 Codex 元数据 | 已解决 |
| D9 | `write-qml-style` | ~~放 companions/ 与 write-view-style（core）不对称~~ → **已解决**：迁入 core/，Widgets/QML 两条 View 样式工作流对称，CoreOnly 安装包含完整 QML 能力 | 已解决 |
| D10 | `design-mediator-policy` | 原始设计要求的"线程/重入约束"未显式列出 |
| D11 | governance 4 个通用 skill | ~~project-design/planning/message-design 等未点名 Superpowers 具体 skill~~ → **已修复**：project-design/project-planning 已明确 brainstorming/writing-plans；其余 QML 编排规则已补齐 | 已解决 |

---

## 三、各项改动来源说明（帮助你判断哪些是有意为之）

以下偏差是**本次会话有意做的**，非偏离你最初设计：

| 改动 | 来源 | 判断 |
|------|------|------|
| 新增 3 个 QML skill | 你要求"扩展 QML 版本" | ✅ 有意，符合需求 |
| write-viewmodel/write-app-bootstrapper/write-view 修正 | P0 审计发现契约断裂 + 你要求虚方法契约 | ✅ 有意，符合框架实际 |
| design-mediator-message 类型原则 | 你要求"优先 Qt 通用类型" | ✅ 有意，符合需求 |
| project-mvvm-contract QML 红线 | 你要求 | ✅ 有意，符合需求 |
| framework-template-qml 变体 | QML 扩展 | ✅ 有意 |
| 应用层 Bootstrap 契约 | 已验证的 `demo/sinewave/Bootstrap.h/.cpp` 与 Widgets/QML 启动流程；AppContext 托管跨线程删除，日志在所属线程关闭 SQLite，QML 含 Logger tag 与失败清理 | ✅ 两个 create-mvvm-project 模板已于 2026-08-24 同步 |

**仍需要你判断的（结构偏好，非功能缺陷）**：
1. **D1-D7、D10**：是否统一所有 skill 的节结构、description 双语风格，以及 design-mediator-policy 的线程/重入约束。

---

## Lifecycle synchronization note (2026-08-24)

The verified Bootstrap contract now covers AppContext-owned cross-thread removal, reverse resource shutdown followed by `RemoveComponent()`, pointer/context reset, and reinstall support. The QML template sets the Logger tag and shuts down before returning on load failure. Both logging targets require Qt Sql; the QML template intentionally keeps only the no-UI `LogModel`. The seven lifecycle skills and the global Codex mirror are synchronized with the package.

## 四、建议的下一步（供你选择）

按优先级分组：

### 已执行（无争议遗漏）
1. MANIFEST/README 已同步 13 core + 2 companion + QML 模板/流程。
2. governance 已同步 QML skills 编排与 EventIds/消息类型规则。
3. 三个 QML skill 已补齐 agents/openai.yaml。

### 已执行（结构归位）
1. write-qml-style 已迁入 core/，与 write-view-style 对称；CoreOnly 安装覆盖完整 Widgets/QML View 样式能力。

### 待你决策
1. **description 双语统一**：全部改双语，或保留英文为主。
2. **节结构统一**：是否统一所有 skill 的"触发场景/输入契约/输出契约/不负责/自查清单"结构。
3. **design-mediator-policy 补线程/重入约束**。

请根据此说明判断还需要改哪里，我来执行。
