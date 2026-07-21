# 项目级 Skills 编排设计

**创建日期**：2026-06-18

## 目标

在 MVVM skills 包内创建一组 governance skills，用于约束 AI 在大型程序设计、计划、实现、验证和复盘时的行为。这组 skills 不替代现有 MVVM/Superpowers skills，而是作为可分发的约束与编排层。

## 设计原则

- 项目级 skills 负责流程、边界、文档位置、验证纪律和项目特有约束。
- 现有 MVVM skills 负责具体架构设计和代码落地。
- Superpowers skills 负责规格、计划、验证等通用工作流。
- 不复制大量专项规则，避免和全局 skills 产生双源漂移。

## 项目级 Skill 清单

| Skill | 职责 | 主要调用现有 skills |
| --- | --- | --- |
| `project-design` | 从零设计大型程序、架构调整、模块拆分前的治理约束 | `superpowers:brainstorming`、`design-mvvm-framework`、`create-mvvm-project`、`refactor-to-mvvm-project` |
| `project-planning` | 多步骤任务计划、todo 维护和阶段验证计划 | `superpowers:writing-plans`、`design-mvvm-framework` |
| `project-mvvm-contract` | 当前项目 MVVM 分层红线和调用方向约束 | `design-mvvm-framework`、`write-model`、`write-viewmodel`、`write-view` |
| `project-message-design` | 项目内 Mediator tag/type/policy 契约编排 | `design-mediator-message`、`design-mediator-policy` |
| `project-implementation` | 进入代码阶段前后的项目纪律 | `write-app-bootstrapper`、`write-model`、`write-viewmodel`、`write-view`、`write-view-style` |
| `project-verification` | 完成前验证、构建/测试/行为证据和文档评审 | `superpowers:verification-before-completion` |
| `project-review` | 阶段完成或用户要求 review 时的问题优先审查 | `superpowers:requesting-code-review` |
| `project-retrospective` | 用户纠正、返工、失败后沉淀经验 | `superpowers:receiving-code-review` |

## 目录

governance skills 写入 MVVM skills 包：

```text
dist/mvvm-skills-pack/
  skills/
    governance/
      project-design/
      project-planning/
      project-mvvm-contract/
      project-message-design/
      project-implementation/
      project-verification/
      project-review/
      project-retrospective/
```

## 关键约束

- 大型程序从零设计：先用 `project-design`，再调用 `design-mvvm-framework` 和 Superpowers 规格流程。
- 现有项目重构：先用 `project-design` 或 `project-mvvm-contract` 判断范围，再调用 `refactor-to-mvvm-project`。
- 新项目创建：先确认规格，再调用 `create-mvvm-project`。
- 进入代码实现：必须已有 `docs/todo.md` 可验证计划。
- 完成前：必须调用验证流程，不能只凭主观判断声称完成。

## 验收标准

- 8 个 governance skills 均存在 `SKILL.md`。
- 每个 `SKILL.md` frontmatter 只包含 `name` 与 `description`。
- 每个项目级 skill 都明确“应调用的现有 skills”。
- 每个项目级 skill 都有禁止事项和自查清单。
- 不复制全局 MVVM 专项 skill 的完整模板，避免规则漂移。
