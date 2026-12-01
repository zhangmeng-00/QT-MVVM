---
name: write-model
description: "编写 MediatorCore 框架的 BaseModel 子类 — 遵循入队+drain、tag→handler 映射、强制日志规范。先用 Superpowers 做设计（确定 tag 清单、handler 映射、Policy 选择），再按本 skill 规则落地代码。"
---

# write-model — MediatorCore Model 编写规范

## 设计先行（Superpowers）

在编写代码前，先用 Superpowers 思考并输出：

1. **需求分析**：这个 Model 监听哪些 tag？发布哪些 tag？
2. **Policy 选择**：每个订阅用什么 Policy？参见下面的 Policy 选择指南。
3. **Handler 映射**：每个 tag 对应哪个 handler，做什么业务？
4. **Tag 命名**：遵循约定的命名规则。

## 代码生成规则（本 Skill）

### 规则 1：继承 BaseModel

所有业务 Model 必须继承 `BaseModel`（而非直接继承 ActorObserve）。头文件模板：

```cpp
#pragma once
#include "BaseModel.h"

class <ModelName> : public BaseModel {
    Q_OBJECT
public:
    explicit <ModelName>(QObject* parent = nullptr);

    // IModel interface
    QString modelName() const override { return "<ModelName>"; }
    void initialize() override;
    void shutdown() override;

protected:
    void SetupSubscriptions() override;
    void ObserveData(const QString& tag, const QVariant& value) override;

private:
    // 业务成员变量
    // 每个 handler 对应的 private 方法（推荐）
};
```

### 规则 2：ObserveData 只有一行

```cpp
void <ModelName>::ObserveData(const QString& tag, const QVariant& value) {
    Enqueue(tag, value);
}
```

禁止在 ObserveData 中写任何业务逻辑或 if/else。

### 规则 3：Handler 注册

两个 API 可混用：

**声明式（推荐）**：`RegisterHandlers()` 接收初始化列表

**程序式**：`RegisterHandler(tag, handler)` 逐个注册，适合运行时动态生成的 tag（如 Modbus 点位枚举）

示例：

```cpp
void <ModelName>::SetupSubscriptions() {
    // 1. 订阅
    Subscribe("<tag>", QVariant(<defaultValue>), std::make_shared<AlwaysPolicy>());

    // 2. 声明式注册 handler 表
    RegisterHandlers({
        {"<tag>", [this](const QVariant& v) {
            LOG_DEBUG("<ModelName>", QString("<tag> = %1").arg(v.toString()));
            // 业务逻辑
        }},
        {"<anotherTag>", [this](const QVariant& v) {
            LOG_DEBUG("<ModelName>", QString("<anotherTag> = %1").arg(v.toString()));
            // 业务逻辑
        }},
    });
}
```

### 规则 4：每个 Handler 第一行必须是 LOG_DEBUG

格式：
```cpp
LOG_DEBUG("<ModelName>", QString("<tag> = %1").arg(v.toString()));
// 或针对特定类型
LOG_DEBUG("<ModelName>", QString("<tag> = %1").arg(v.toDouble()));
LOG_DEBUG("<ModelName>", QString("<tag> = %1").arg(v.toBool()));
```

### 规则 5：Handler 约束

**可以做**：
- 读写成员变量
- 调用 `Publish()` 发布状态到 Mediator
- 调用外部接口（如 `m_master->writeFloat()`）
- 调用其他 private 方法

**不可以**：
- 直接调用 View / ViewModel / 其他 Model 对象
- 执行长时间阻塞操作
- 假设 handler 执行顺序（队列保证 FIFO）

### 规则 6：Policy 选择

| 场景 | Policy |
|------|--------|
| 命令（执行一次） | `AlwaysPolicy` |
| 实时状态显示 | `AlwaysPolicy` 或 `AlwaysPolicy(true)` |
| 仅值变化时才更新 | `ValueChangedPolicy` |

### 规则 7：Tag 命名约定

```
{domain}/{resource}[/{action}]

cmd/start               # 控制命令
cmd/stop                # 控制命令
sensor/temperature      # 传感器数据
{module}/{instance}/state/{key}   # Modbus 状态
{module}/{instance}/cmd/{command} # Modbus 命令
```

### 规则 8：生命周期

```cpp
<ModelName>::<ModelName>(QObject* parent)
    : BaseModel(parent)
{
    // 只做成员初始化，不订阅、不 ConnectObserve
}

void <ModelName>::initialize() {
    SetupSubscriptions();  // 在对象线程执行后才订阅
}

void <ModelName>::shutdown() {
    // 清理资源，如关闭连接、停止定时器
}
```

构造函数中禁止调用 Subscribe。

---

## 使用流程

```
用户: "帮我写一个 SensorModel，监听 sensor/temp 和 sensor/pressure，
      收到数据后做阈值判断，超过阈值则发布 alarm/{sensor} 告警"

Superpowers（设计思考）：
  1. 需求分析：
     - 订阅 tag: sensor/temp (double), sensor/pressure (double)
     - 发布 tag: alarm/temperature (bool), alarm/pressure (bool)
  2. Policy: AlwaysPolicy（需要实时）
  3. Handler 映射: sensor/temp → handleTemp, sensor/pressure → handlePressure
  4. 业务逻辑: temp > 80°C 则 Publish alarm/temperature=true

Claude + write-model（生成代码）：
  → 按模板输出 SensorModel.h / SensorModel.cpp
  → ObserveData 只有一行 Enqueue
  → 每个 handler 第一行 LOG_DEBUG
```

---

## 检查清单

生成代码后，逐项自查：

- [ ] 继承 BaseModel（非直接 ActorObserve）
- [ ] ObserveData 只有一行 `Enqueue(tag, value)`
- [ ] 每个 handler 第一行是 LOG_DEBUG
- [ ] 订阅在 SetupSubscriptions() 中（非构造函数）
- [ ] Policy 选择合理
- [ ] Tag 命名符合约定
- [ ] 构造函数只做成员初始化
- [ ] Handler 不直接跨层调用
