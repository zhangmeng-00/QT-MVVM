# Model 编写规范 Skill 设计

**创建日期**: 2026-06-05
**状态**: 待审批

---

## 1. 目标

创建一个 Skill，指导在 MediatorCore 框架中编写 `BaseModel` 子类。覆盖：继承选择、入口约定、tag→handler 映射、Publish 出口、生命周期管理，覆盖框架使用者和框架开发者两端。

### 1.1 兼容性要求

- **Claude（Cowork）**：注册为 Cowork Skill，在编写 Model 时自动触发
- **Codex / Superpowers**：同时注册进 Codex 的 skills 目录，作为规则文件被 Codex 识别
- SKILL.md 的 frontmatter 和内容格式需同时兼容两套系统

### 1.2 与 Superpowers 的协作方式

```
用户需求 "帮我写一个处理温度传感器数据的Model"
  │
  ├─ Superpowers 阶段（思考设计）
  │   ├─ 分析需求：需要监听哪些 tag？发布哪些 tag？
  │   ├─ 确定 Policy：Always / ValueChanged？
  │   ├─ 确定 Handler：每个 tag 做什么？
  │   └─ 输出设计小结
  │
  └─ write-model Skill 阶段（按规则编写）
      ├─ 按模板写出 .h / .cpp
      ├─ 每个 handler 内第一行 LOG_DEBUG
      ├─ ObserveData 只有一行 Enqueue
      └─ 输出最终代码文件
```

Superpowers 负责**思考设计**（分析需求、确定 tag 和 handler 映射），write-model skill 负责**按规则落地**（模板、日志、约束检查）。

---

## 2. 核心模式

### 2.1 入队 + 立即 drain

```
Mediator/Topic → ActorObserve::handleData (线程投递)
  → 子类 ObserveData(tag, value)
    → Enqueue({tag, value})          ← 只做入队，不做业务
    → Drain()                        ← 立即从队首取事件，匹配 handler，逐条执行
```

**防重入**：drain 过程中如果 handler 触发了新的 ObserveData，新事件正常入队，但不会启动嵌套 drain（由 `m_draining` 标志栏截）。外层 drain 循环自然处理完队列中所有事件。

```
drain: handler("temp") → Publish → Mediator → ... → 本对象 ObserveData("other")
  → Enqueue("other")
  → Drain() → 检测 m_draining=true → 跳过

drain 继续取队首 → 发现 "other" → 执行
```

### 2.2 ObserveData 职责最小化

```cpp
void MyModel::ObserveData(const QString& tag, const QVariant& value) override {
    Enqueue(tag, value);
}
```

不做任何业务判断，不写 if/else。

### 2.3 Handler 注册：两种方式共存

**声明式（推荐新代码使用）**：

```cpp
void MyModel::SetupSubscriptions() {
    Subscribe("cmd/start", QVariant(false), std::make_shared<AlwaysPolicy>());
    Subscribe("cmd/stop",  QVariant(false), std::make_shared<AlwaysPolicy>());

    RegisterHandlers({
        {"sensor/temp",  [this](const QVariant& v) { handleTemp(v.toDouble()); }},
        {"sensor/press", [this](const QVariant& v) { handlePressure(v.toDouble()); }},
        {"cmd/start",    [this](const QVariant&)    { start(); }},
        {"cmd/stop",     [this](const QVariant&)    { stop(); }},
    });
}
```

**程序式（动态注册，如 Modbus 点位）**：

```cpp
void ModbusModule::SetupSubscriptions() {
    for (const auto& point : m_points) {
        RegisterHandler(topicBase() + "/cmd/" + point.key,
            [this, &point](const QVariant& v) { writePoint(point, v); });
    }
}
```

### 2.4 强制日志

**每个 handler 内部第一行必须是 LOG_DEBUG**，记录 tag、value 和当前类名。模板：

```cpp
{"sensor/temp", [this](const QVariant& v) {
    LOG_DEBUG("MyModel", QString("sensor/temp = %1").arg(v.toDouble()));
    // 业务逻辑
}},
```

如果 handler 内有多条执行路径（如提前 return、错误分支），只需在入口处记录一次。

---

## 3. 完整模板

### 3.1 头文件

```cpp
#pragma once
#include "BaseModel.h"

class MyModel : public BaseModel {
    Q_OBJECT
public:
    explicit MyModel(QObject* parent = nullptr);

    // IModel interface
    QString modelName() const override { return "MyModel"; }
    void initialize() override;
    void shutdown() override;

protected:
    void SetupSubscriptions() override;
    void ObserveData(const QString& tag, const QVariant& value) override;

private:
    // 业务成员变量
};
```

### 3.2 实现文件 MyModel.cpp

```cpp
#include "MyModel.h"
#include "AlwaysPolicy.h"
#include "ValueChangedPolicy.h"
#include "Logger.h"

MyModel::MyModel(QObject* parent)
    : BaseModel(parent)
{
}

void MyModel::initialize() {
    SetupSubscriptions();  // 在对象线程执行后才订阅
}

void MyModel::shutdown() {
    // 清理资源
}

void MyModel::SetupSubscriptions() {
    // 1. 订阅
    Subscribe("cmd/start", QVariant(false), std::make_shared<AlwaysPolicy>());

    // 2. 注册 handler 表
    RegisterHandlers({
        {"cmd/start", [this](const QVariant& v) {
            LOG_DEBUG("MyModel", QString("cmd/start = %1").arg(v.toBool()));
            // 业务逻辑
        }},
    });
}

void MyModel::ObserveData(const QString& tag, const QVariant& value) {
    Enqueue(tag, value);
}
```

---

## 4. Handler 约束

**可以做**：
- 读写成员变量
- 调用 `Publish()` 发布状态变化
- 通过闭包捕获调用外部接口（如 Modbus write）

**不可以**：
- 直接调用 View / ViewModel / 其他 Model 对象
- 执行长时间阻塞操作（导致事件队列堆积）
- 假设 handler 执行顺序（队列保证 FIFO）

---

## 5. Policy 选择指南

| 场景 | Policy |
|------|--------|
| 命令（执行一次） | `AlwaysPolicy` |
| 实时状态 | `AlwaysPolicy` 或 `AlwaysPolicy(true)`（新订阅者立即获得当前值） |
| 仅变化时更新 | `ValueChangedPolicy` |

---

## 6. 命名约定

```
Tag: {domain}/{resource}[/{action}]

sensor/temperature      # 传感器数据
cmd/start               # 控制命令
pid_pressure/0/state/pv # Modbus 模块状态
pid_pressure/0/cmd/set_sp # Modbus 模块命令
```

---

## 7. 文件结构与双系统安装

### 7.1 Skill 目录结构

```
skills/write-model/
  SKILL.md               — 技能说明文档
  templates/
    Model.h.tmpl         — 头文件模板
    Model.cpp.tmpl       — 实现文件模板
```

### 7.2 双系统注册

**Claude (Cowork) 注册**：
- 保存到 Cowork skills 目录（可通过 `save_skill` 工具）

**Codex / Superpowers 注册**：
- 同时复制到 `$CODEX_HOME/skills/write-model/`
- Codex 通过 frontmatter 的 `description` 字段匹配触发

### 7.3 SKILL.md 格式要求

Frontmatter 需同时兼容两套系统：
```yaml
---
name: write-model
description: "编写 MediatorCore 框架的 BaseModel 子类 — 遵循入队+drain、tag→handler 映射、强制日志的规范"
---
```

内容需同时作为 Superpowers 规则检查清单和 Claude 的代码生成指令。

---

## 8. 验收标准

- Skill 同时安装在 Cowork 和 Codex 两套系统中，均可被触发
- Superpowers 先做设计（分析需求、确定 tag→handler 映射、选 Policy），write-model 再做代码生成
- 生成的代码中 ObserveData 只有一行 `Enqueue`
- 每个 handler 第一行都是 LOG_DEBUG
- Policy 选择符合场景
- Tag 命名遵循约定
- 生命周期方法被正确 override
