# MediatorMVAQt Skills 实现计划

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 为 MediatorMVAQt 框架创建 8 个 Skills，指导外部贡献者快速上手并遵循统一开发规范

**Architecture:** 创建 `skills/mediator-mvvm/` 技能集，包含 `usage/` (框架使用指南) 和 `workflow/` (开发流程指南) 两类，共 8 个 Skill 文件

**Tech Stack:** Markdown (SKILL.md 格式)

---

## 文件结构

```
~/.claude/skills/mediator-mvvm/          # 技能集根目录
├── SKILL.md                             # 技能集说明（入口）
├── usage/
│   ├── SKILL.md                         # usage 类别说明
│   ├── mediator-usage/SKILL.md          # Mediator/Observe 消息通信
│   ├── model-development/SKILL.md       # 创建业务 Model
│   ├── viewmodel-development/SKILL.md   # 创建视图模型
│   ├── view-binding/SKILL.md            # View 与 ViewModel 绑定
│   └── modbus-module/SKILL.md           # Modbus 通信模块
└── workflow/
    ├── SKILL.md                         # workflow 类别说明
    ├── new-feature/SKILL.md             # 新功能开发流程
    ├── testing/SKILL.md                 # 测试策略
    └── architecture/SKILL.md            # 架构最佳实践
```

**技能内容模板**（每个 Skill 包含）：
1. 快速开始（5分钟入门）
2. 核心概念（必须掌握）
3. 代码模板（可直接复制）
4. 最佳实践（注意事项）
5. 常见问题（FAQ）

---

## Task 1: 创建技能集目录结构

**Files:**
- Create: `~/.claude/skills/mediator-mvvm/usage/`
- Create: `~/.claude/skills/mediator-mvvm/usage/mediator-usage/`
- Create: `~/.claude/skills/mediator-mvvm/usage/model-development/`
- Create: `~/.claude/skills/mediator-mvvm/usage/viewmodel-development/`
- Create: `~/.claude/skills/mediator-mvvm/usage/view-binding/`
- Create: `~/.claude/skills/mediator-mvvm/usage/modbus-module/`
- Create: `~/.claude/skills/mediator-mvvm/workflow/`
- Create: `~/.claude/skills/mediator-mvvm/workflow/new-feature/`
- Create: `~/.claude/skills/mediator-mvvm/workflow/testing/`
- Create: `~/.claude/skills/mediator-mvvm/workflow/architecture/`

- [ ] **Step 1: 创建目录结构**

```bash
mkdir -p ~/.claude/skills/mediator-mvvm/usage/{mediator-usage,model-development,viewmodel-development,view-binding,modbus-module}
mkdir -p ~/.claude/skills/mediator-mvvm/workflow/{new-feature,testing,architecture}
```

---

## Task 2: 创建 mediator-usage Skill

**Files:**
- Create: `~/.claude/skills/mediator-mvvm/usage/mediator-usage/SKILL.md`

- [ ] **Step 1: 编写 mediator-usage SKILL.md**

```markdown
---
name: mediator-usage
description: 掌握 Mediator/Observe 消息通信机制，用于组件间解耦通信
---

# Mediator Usage

## 1. 快速开始（5分钟入门）

Mediator 是框架的消息中枢，通过 Publish/Subscribe 实现组件解耦。

**核心代码：**
```cpp
// 发布消息
Publish("sensor/temperature", 25.5);

// 订阅消息
Subscribe("sensor/temperature", QVariant(0), std::make_shared<AlwaysPolicy>());
```

**消息流程：**
```
Publisher → Mediator → Topic → Policy过滤 → Subscriber
```

---

## 2. 核心概念

### 2.1 Publish/Subscribe
- **Publish**: 发布消息到指定 tag
- **Subscribe**: 订阅指定 tag 的消息
- **Tag 格式**: `模块/类型/子类型` (如 `sensor/temperature`)

### 2.2 Topic
- 按 tag 聚合订阅者
- 管理订阅者生命周期
- 消息分发给所有订阅者

### 2.3 Policy（订阅策略）
| Policy | 行为 |
|--------|------|
| AlwaysPolicy | 每次发布都通知 |
| ValueChangedPolicy | 值变化时才通知 |
| AlwaysPolicy(true) | Sticky 模式，新订阅者立即收到最近值 |

---

## 3. 代码模板

### 3.1 发布消息
```cpp
class MyModel : public BaseModel {
    void publishData(double value) {
        Publish("mymodule/data/value", value);
    }
};
```

### 3.2 订阅消息
```cpp
class MyModel : public BaseModel {
    void initialize() override {
        SetupSubscriptions();
        Subscribe("sensor/temperature", QVariant(0),
                  std::make_shared<AlwaysPolicy>());
    }

protected:
    void ObserveData(const QString& tag, const QVariant& value) override {
        if (tag == "sensor/temperature") {
            // 处理温度数据
        }
    }
};
```

### 3.3 Tag 命名规范
```
sensor/temperature      # 传感器数据
model/state/value       # 模型状态
cmd/start               # 控制命令
user/logging            # 日志系统
module/instance/state/* # Modbus 模块
```

---

## 4. 最佳实践

- **Tag 命名**: 使用小写、斜杠分隔、有意义的层次
- **Policy 选择**: 实时显示用 AlwaysPolicy，节省资源用 ValueChangedPolicy
- **Sticky 模式**: 新界面需要显示当前状态时用 AlwaysPolicy(true)
- **线程安全**: 不要在 ObserveData 中执行阻塞操作

---

## 5. 常见问题

**Q: 订阅后收不到消息？**
A: 检查是否调用了 `ConnectObserve()` 将订阅者连接到 Mediator

**Q: 消息丢失怎么办？**
A: 使用 `AlwaysPolicy(true)` 重播最近值

**Q: 如何调试消息流？**
A: 订阅 `user/logging` 查看日志输出
```

- [ ] **Step 2: Commit**

```bash
git add ~/.claude/skills/mediator-mvvm/usage/mediator-usage/SKILL.md
git commit -m "skills: 添加 mediator-usage skill"
```

---

## Task 3: 创建 model-development Skill

**Files:**
- Create: `~/.claude/skills/mediator-mvvm/usage/model-development/SKILL.md`

- [ ] **Step 1: 编写 model-development SKILL.md**

```markdown
---
name: model-development
description: 创建业务 Model 的标准步骤，包括继承结构、初始化、订阅设置
---

# Model Development

## 1. 快速开始（5分钟入门）

业务 Model 继承 `BaseModel`，它已经继承了 ActorObserve + IModel，具备消息串行处理能力。

**最小模板：**
```cpp
class MyModel : public BaseModel {
    Q_OBJECT
public:
    explicit MyModel(QObject* parent = nullptr)
        : BaseModel(parent) {}

    QString modelName() const override { return "MyModel"; }

    void initialize() override {
        SetupSubscriptions();
    }

protected:
    void ObserveData(const QString& tag, const QVariant& value) override {
        // 处理订阅消息
    }
};
```

---

## 2. 核心概念

### 2.1 BaseModel 继承结构
```
BaseModel
├── ActorObserve    # 消息串行处理、线程归属
└── IModel          # 模型标识、生命周期
```

### 2.2 生命周期
- **initialize()**: 模型初始化，设置订阅
- **shutdown()**: 模型清理，资源释放

### 2.3 消息处理
- **ObserveData()**: 处理收到的订阅消息
- **Publish()**: 发布消息到 Mediator

---

## 3. 代码模板

### 3.1 完整 Model 示例
```cpp
class UserModel : public BaseModel {
    Q_OBJECT
public:
    explicit UserModel(QObject* parent = nullptr)
        : BaseModel(parent) {}

    QString modelName() const override { return "UserModel"; }

    void initialize() override {
        SetupSubscriptions();
        // 设置其他初始化
    }

    void shutdown() override {
        // 清理资源
    }

    QString debugInfo() const override {
        return QString("UserModel: %1 users").arg(m_users.size());
    }

protected:
    void ObserveData(const QString& tag, const QVariant& value) override {
        if (tag == "command/reset") {
            m_users.clear();
            Publish("user/count", 0);
        }
    }

public:
    void addUser(const QString& name) {
        m_users.append(name);
        Publish("user/count", m_users.size());
    }

private:
    QStringList m_users;
};
```

### 3.2 使用示例
```cpp
// 在 Bootstrap 或工厂中创建
UserModel* userModel = new UserModel(parent);
AppContext::instance().ConnectObserve(userModel);
userModel->initialize();
```

---

## 4. 最佳实践

- **单一职责**: 每个 Model 只负责一个业务领域
- **不可变性**: 发布新数据时创建新对象，不修改现有对象
- **线程安全**: 不要在 Model 中操作 UI 元素
- **命名规范**: `XXXModel` (如 `UserModel`, `SensorModel`)

---

## 5. 常见问题

**Q: Model 应该在哪里创建？**
A: 在 `Bootstrap::InstallAll()` 中创建并连接

**Q: 如何让 Model 运行在独立线程？**
A: 传入 `useSeparateThread = true` 给 BaseModel 构造函数

**Q: Model 之间的通信？**
A: 通过 Mediator 的 Publish/Subscribe，不直接引用
```

- [ ] **Step 2: Commit**

```bash
git add ~/.claude/skills/mediator-mvvm/usage/model-development/SKILL.md
git commit -m "skills: 添加 model-development skill"
```

---

## Task 4: 创建 viewmodel-development Skill

**Files:**
- Create: `~/.claude/skills/mediator-mvvm/usage/viewmodel-development/SKILL.md`

- [ ] **Step 1: 编写 viewmodel-development SKILL.md**

```markdown
---
name: viewmodel-development
description: 创建视图模型 ViewModel 的标准步骤，包括 Q_PROPERTY、事件处理、属性绑定
---

# ViewModel Development

## 1. 快速开始（5分钟入门）

ViewModel 继承 `BaseViewModel`，处理 UI 事件和业务逻辑转换。

**最小模板：**
```cpp
class MyViewModel : public BaseViewModel {
    Q_OBJECT
    Q_PROPERTY(QString title READ title NOTIFY titleChanged)

public:
    explicit MyViewModel(QObject* parent = nullptr)
        : BaseViewModel(parent) {
        Subscribe("model/data", QVariant(""), std::make_shared<AlwaysPolicy>(true));
    }

    QString title() const { return m_title; }

signals:
    void titleChanged();

protected:
    void ObserveData(const QString& tag, const QVariant& value) override {
        if (tag == "model/data") {
            m_title = value.toString();
            emit titleChanged();
        }
    }

    void onClicked(const QString& senderId) override {
        if (senderId == "btnConfirm") {
            // 处理确认按钮点击
        }
    }

private:
    QString m_title;
};
```

---

## 2. 核心概念

### 2.1 Q_PROPERTY
- Qt 的属性系统，用于绑定
- 格式: `Q_PROPERTY(Type name READ getter NOTIFY signal)`
- 必须声明对应的 signal

### 2.2 事件处理方法
| 方法 | 触发时机 |
|------|----------|
| onClicked(senderId) | 按钮点击 |
| onPressed(senderId) | 按钮按下 |
| onToggled(checked, senderId) | 复选框/单选框切换 |
| onValueChanged(value, senderId) | 数值改变 |
| onTextChanged(text, senderId) | 文本改变 |

### 2.3 订阅与发布
- ViewModel 通常订阅 Model 发布的数据
- ViewModel 不直接发布数据，而是通过命令

---

## 3. 代码模板

### 3.1 带计算的属性
```cpp
class OrderViewModel : public BaseViewModel {
    Q_OBJECT
    Q_PROPERTY(int total READ total NOTIFY totalChanged)
    Q_PROPERTY(QString formattedTotal READ formattedTotal NOTIFY totalChanged)

public:
    OrderViewModel(QObject* parent = nullptr)
        : BaseViewModel(parent) {
        Subscribe("order/items", QVariant(0), std::make_shared<AlwaysPolicy>());
    }

    int total() const { return m_total; }
    QString formattedTotal() const {
        return QString("$%1").arg(m_total, 0, 'f', 2);
    }

signals:
    void totalChanged();

protected:
    void ObserveData(const QString& tag, const QVariant& value) override {
        if (tag == "order/items") {
            m_total = value.toInt();
            emit totalChanged();
        }
    }

    void onClicked(const QString& senderId) override {
        if (senderId == "btnCalculate") {
            // 计算逻辑
        }
    }

private:
    int m_total = 0;
};
```

### 3.2 列表数据
```cpp
class ListViewModel : public BaseViewModel {
    Q_OBJECT
    Q_PROPERTY(QStringList items READ items NOTIFY itemsChanged)

public:
    QStringList items() const { return m_items; }

signals:
    void itemsChanged();

protected:
    void ObserveData(const QString& tag, const QVariant& value) override {
        if (tag == "model/itemList") {
            m_items = value.toStringList();
            emit itemsChanged();
        }
    }

private:
    QStringList m_items;
};
```

---

## 4. 最佳实践

- **只读属性**: 使用 `Q_PROPERTY` 的 `READ` 只读，不写 `WRITE`
- **信号通知**: 属性变化时必须 emit 对应的 NOTIFY 信号
- **senderId**: 利用 senderId 区分同一个事件处理方法中的不同来源
- **Sticky 订阅**: 新界面需要初始化数据时用 `AlwaysPolicy(true)`

---

## 5. 常见问题

**Q: ViewModel 可以发布消息吗？**
A: 可以，但通常 ViewModel 只订阅和转发命令，实际数据发布由 Model 完成

**Q: 如何区分多个按钮的点击事件？**
A: 在 UI 中设置不同的 `objectName`，在 `onClicked(senderId)` 中判断

**Q: 属性不更新怎么办？**
A: 检查是否正确 emit 了 NOTIFY 信号
```

- [ ] **Step 2: Commit**

```bash
git add ~/.claude/skills/mediator-mvvm/usage/viewmodel-development/SKILL.md
git commit -m "skills: 添加 viewmodel-development skill"
```

---

## Task 5: 创建 view-binding Skill

**Files:**
- Create: `~/.claude/skills/mediator-mvvm/usage/view-binding/SKILL.md`

- [ ] **Step 1: 编写 view-binding SKILL.md**

```markdown
---
name: view-binding
description: View 与 ViewModel 属性绑定的语法和支持的控件
---

# View Binding

## 1. 快速开始（5分钟入门）

使用 `Binding::BindProperty()` 将 ViewModel 的属性绑定到 View 的属性。

**基础语法：**
```cpp
Binding::BindProperty(viewWidget, "propertyName", viewModel, "viewModelProperty");
```

**示例：**
```cpp
// 绑定标签文本
Binding::BindProperty(ui->label, "text", viewModel, "title");

// 绑定按钮启用状态
Binding::BindProperty(ui->btnConfirm, "enabled", viewModel, "canSubmit");
```

---

## 2. 核心概念

### 2.1 单向绑定
- ViewModel → View (单向)
- ViewModel 属性变化自动更新 View
- 用户操作 View 通过事件处理反馈到 ViewModel

### 2.2 绑定时机
- 绑定时自动同步初始值
- 属性变化时自动更新
- ViewModel 销毁时自动解除绑定

---

## 3. 代码模板

### 3.1 基础绑定
```cpp
void MainWindow::setupBindings() {
    auto vm = m_viewModel.get();

    // 文本绑定
    Binding::BindProperty(ui->labelTitle, "text", vm, "title");
    Binding::BindProperty(ui->lineEditName, "text", vm, "inputText");

    // 状态绑定
    Binding::BindProperty(ui->btnSubmit, "enabled", vm, "canSubmit");
    Binding::BindProperty(ui->checkBoxOption, "checked", vm, "isChecked");

    // 数值绑定
    Binding::BindProperty(ui->progressBar, "value", vm, "progress");
    Binding::BindProperty(ui->spinBoxCount, "value", vm, "count");
}
```

### 3.2 列表绑定
```cpp
// 绑定列表模型
Binding::BindProperty(ui->listView, "model", viewModel, "itemList");
Binding::BindProperty(ui->comboBox, "model", viewModel, "options");
```

---

## 4. 支持的控件和属性

| 控件 | 支持的属性 |
|------|------------|
| QLabel | text, enabled, visible |
| QLineEdit | text, enabled, readOnly |
| QPushButton | text, enabled, visible |
| QWidget | enabled, visible |
| QProgressBar | value, minimum, maximum |
| QSlider | value, minimum, maximum |
| QSpinBox | value |
| QCheckBox | checked, enabled |
| QRadioButton | checked |
| QAbstractItemView | model |

---

## 5. 最佳实践

- **在构造函数或 setupUI 中绑定**: 尽早建立绑定
- **使用 unique connection**: 避免重复绑定
- **objectName**: 为需要绑定的控件设置有意义的 objectName
- **初始值**: 绑定时自动同步，无需手动设置

---

## 6. 常见问题

**Q: 绑定不生效？**
A: 检查 ViewModel 属性是否正确定义了 NOTIFY 信号

**Q: 如何解除绑定？**
A: Binding 会自动在 ViewModel 销毁时解除，也可手动调用相关方法

**Q: 可以绑定到计算属性吗？**
A: 可以，只要计算属性有 NOTIFY 信号即可
```

- [ ] **Step 2: Commit**

```bash
git add ~/.claude/skills/mediator-mvvm/usage/view-binding/SKILL.md
git commit -m "skills: 添加 view-binding skill"
```

---

## Task 6: 创建 modbus-module Skill

**Files:**
- Create: `~/.claude/skills/mediator-mvvm/usage/modbus-module/SKILL.md`

- [ ] **Step 1: 编写 modbus-module SKILL.md**

```markdown
---
name: modbus-module
description: 创建 Modbus 通信模块的步骤，包括寄存器定义、数据解析、命令处理
---

# Modbus Module Development

## 1. 快速开始（5分钟入门）

Modbus 模块继承 `ModbusModuleBase`，描述要读哪些寄存器、解析数据、发布状态。

**最小模板：**
```cpp
class MyModule : public ModbusModuleBase {
public:
    MyModule(int instanceId, int unitId, int baseReg, QObject* parent)
        : ModbusModuleBase("mymodule", instanceId, parent),
          m_unitId(unitId), m_baseReg(baseReg) {
        Subscribe(topicBase() + "/cmd/action", QVariant(), std::make_shared<AlwaysPolicy>());
    }

    QModbusDataUnit buildReadUnit() override {
        return QModbusDataUnit(QModbusDataUnit::HoldingRegisters, m_baseReg - 1, m_stride);
    }

    void handleReadResult(const QModbusDataUnit& unit) override {
        float value = parseFloat(unit.value(0), unit.value(1));
        Publish(topicBase() + "/state/value", value);
    }

    void ObserveData(const QString& tag, const QVariant& value) override {
        if (tag.endsWith("/cmd/action")) {
            // 处理命令
        }
    }

private:
    int m_unitId;
    int m_baseReg;
    static constexpr int m_stride = 10;
};
```

---

## 2. 核心概念

### 2.1 ModbusModuleBase 职责
- **不创建连接**: 连接由 ModbusMasterModel 管理
- **不轮询调度**: 轮询由 ModbusMasterModel 统一调度
- **只描述读什么**: buildReadUnit() 返回要读的寄存器
- **只解析数据**: handleReadResult() 解析响应并发布 state

### 2.2 Tag 命名
```
模块名/实例/state/value    # 状态发布
模块名/实例/cmd/action     # 命令订阅
```

### 2.3 数据解析
- 浮点数通常占用 2 个寄存器
- 使用 `parseFloat(regHigh, regLow)` 解析

---

## 3. 代码模板

### 3.1 完整模块示例
```cpp
class PidPressureModule : public ModbusModuleBase {
public:
    PidPressureModule(int instanceId, int unitId, int baseReg, QObject* parent)
        : ModbusModuleBase("pid_pressure", instanceId, parent),
          m_unitId(unitId), m_baseReg(baseReg) {
        // 订阅控制命令
        Subscribe(topicBase() + "/cmd/set_sp", QVariant(0.0), std::make_shared<AlwaysPolicy>());
        Subscribe(topicBase() + "/cmd/enable", QVariant(false), std::make_shared<AlwaysPolicy>());
    }

    QModbusDataUnit buildReadUnit() override {
        // 读取 10 个寄存器: PV, SP, MV, ...
        return QModbusDataUnit(QModbusDataUnit::HoldingRegisters, m_baseReg - 1, 10);
    }

    void handleReadResult(const QModbusDataUnit& unit) override {
        // 解析并发布 PV (Process Value)
        float pv = parseFloat(unit.value(0), unit.value(1));
        Publish(topicBase() + "/state/pv", pv);

        // 解析并发布 SP (Set Point)
        float sp = parseFloat(unit.value(2), unit.value(3));
        Publish(topicBase() + "/state/sp", sp);

        // 解析并发布 MV (Manipulated Value)
        float mv = parseFloat(unit.value(4), unit.value(5));
        Publish(topicBase() + "/state/mv", mv);
    }

    void ObserveData(const QString& tag, const QVariant& value) override {
        if (tag.endsWith("/cmd/set_sp")) {
            m_master->writeFloat(m_unitId, m_baseReg + 2, value.toDouble());
        } else if (tag.endsWith("/cmd/enable")) {
            m_master->writeBool(m_unitId, m_baseReg + 4, value.toBool());
        }
    }

private:
    int m_unitId;
    int m_baseReg;
};
```

### 3.2 在 ModbusMasterModel 中注册
```cpp
// 在 ModbusMasterModel::initialize() 中
void ModbusMasterModel::initialize() {
    SetupSubscriptions();

    // 注册模块
    auto pidModule = new PidPressureModule(0, 1, 1000, this);
    registerModule(pidModule);
}
```

---

## 4. 最佳实践

- **寄存器布局文档化**: 在代码注释中记录寄存器布局
- **错误处理**: handleReadResult 中检查数据有效性
- **原子发布**: 相关状态一次 Publish，避免不一致
- **模块独立性**: 每个模块专注一个物理设备或功能单元

---

## 5. 常见问题

**Q: 如何处理多字节数据类型？**
A: 使用 `parseFloat()`, `parseInt32()`, `parseUInt32()` 等辅助函数

**Q: 读取失败怎么办？**
A: ModbusMasterModel 处理重试和错误，模块只需关注正常数据解析

**Q: 如何同时读写？**
A: 读由 ModbusMasterModel 统一调度；写在 ObserveData 中通过 m_master->write*() 执行
```

- [ ] **Step 2: Commit**

```bash
git add ~/.claude/skills/mediator-mvvm/usage/modbus-module/SKILL.md
git commit -m "skills: 添加 modbus-module skill"
```

---

## Task 7: 创建 new-feature Skill

**Files:**
- Create: `~/.claude/skills/mediator-mvvm/workflow/new-feature/SKILL.md`

- [ ] **Step 1: 编写 new-feature SKILL.md**

```markdown
---
name: new-feature
description: 新功能开发的完整流程，从需求分析到测试验证
---

# New Feature Development Flow

## 1. 快速开始（5分钟入门）

新功能开发遵循: Model → ViewModel → View → 绑定 → 测试 的流程。

**示例: 开发温度显示功能**

```
1. 创建 TemperatureModel (发布 sensor/temperature)
2. 创建 TemperatureViewModel (订阅并转换显示格式)
3. 创建 TemperatureWidget (UI 显示)
4. Binding 连接
5. 单元测试
```

---

## 2. 核心流程

### 2.1 步骤概览
```
需求分析 → 创建 Model → 创建 ViewModel → 创建 View → 绑定 → 测试
```

### 2.2 需求分析
- 确定数据来源 (哪个 Model)
- 确定显示逻辑 (ViewModel 如何转换)
- 确定 UI 布局 (View 结构)
- 确定用户交互 (哪些事件)

---

## 3. 代码模板

### 3.1 Step 1: 创建 Model
```cpp
// model/TemperatureModel.h
class TemperatureModel : public BaseModel {
    Q_OBJECT
public:
    explicit TemperatureModel(QObject* parent = nullptr)
        : BaseModel(parent) {}

    QString modelName() const override { return "TemperatureModel"; }

    void initialize() override {
        SetupSubscriptions();
    }

    void setTemperature(double temp) {
        m_temperature = temp;
        Publish("sensor/temperature", temp);
    }

protected:
    void ObserveData(const QString& tag, const QVariant& value) override {
        // 处理命令
    }

private:
    double m_temperature = 0.0;
};
```

### 3.2 Step 2: 创建 ViewModel
```cpp
// viewmodel/TemperatureViewModel.h
class TemperatureViewModel : public BaseViewModel {
    Q_OBJECT
    Q_PROPERTY(QString display READ display NOTIFY displayChanged)

public:
    explicit TemperatureViewModel(QObject* parent = nullptr)
        : BaseViewModel(parent) {
        Subscribe("sensor/temperature", QVariant(0.0), std::make_shared<AlwaysPolicy>(true));
    }

    QString display() const { return QString("%1°C").arg(m_temperature, 0, 'f', 1); }

signals:
    void displayChanged();

protected:
    void ObserveData(const QString& tag, const QVariant& value) override {
        if (tag == "sensor/temperature") {
            m_temperature = value.toDouble();
            emit displayChanged();
        }
    }

    void onClicked(const QString& senderId) override {
        if (senderId == "btnRefresh") {
            // 请求刷新
        }
    }

private:
    double m_temperature = 0.0;
};
```

### 3.3 Step 3: 创建 View
```cpp
// view/TemperatureWidget.h
class TemperatureWidget : public QWidget {
    Q_OBJECT
public:
    explicit TemperatureWidget(QWidget* parent = nullptr);

private:
    QLabel* m_labelTemp;
    QPushButton* m_btnRefresh;
    TemperatureViewModel* m_viewModel;
};
```

### 3.4 Step 4: 绑定
```cpp
// TemperatureWidget.cpp
TemperatureWidget::TemperatureWidget(QWidget* parent)
    : QWidget(parent), m_viewModel(new TemperatureViewModel(this)) {
    setupUI();
    Binding::BindProperty(m_labelTemp, "text", m_viewModel, "display");
    Binding::BindProperty(m_btnRefresh, "objectName", m_viewModel, "btnRefresh"); // for event routing
}
```

### 3.5 Step 5: 注册到 Bootstrap
```cpp
// Bootstrap.h
void Bootstrap::InstallBusinessModels(AppContext& ctx) {
    ctx.ConnectObserve(new TemperatureModel(this));
}
```

---

## 4. 最佳实践

- **先 Model**: 确保数据源正确
- **后 ViewModel**: 专注业务逻辑转换
- **最后 View**: UI 布局可以独立调整
- **及时测试**: 每层创建后进行单元测试

---

## 5. 常见问题

**Q: 功能跨多个模块怎么办？**
A: 拆分为多个小功能，每个遵循此流程

**Q: 需要改现有 Model 怎么办？**
A: 在现有 Model 中添加订阅/发布，遵循开闭原则

**Q: 测试从哪里开始？**
A: 从 Model 开始，先测数据层
```

- [ ] **Step 2: Commit**

```bash
git add ~/.claude/skills/mediator-mvvm/workflow/new-feature/SKILL.md
git commit -m "skills: 添加 new-feature skill"
```

---

## Task 8: 创建 testing Skill

**Files:**
- Create: `~/.claude/skills/mediator-mvvm/workflow/testing/SKILL.md`

- [ ] **Step 1: 编写 testing SKILL.md**

```markdown
---
name: testing
description: 测试策略和测试方法，包括单元测试、Mock 技巧、覆盖率目标
---

# Testing Guide

## 1. 快速开始（5分钟入门）

测试目标: 覆盖率 80%+，每层独立测试。

**测试层次:**
| 层次 | 测试对象 | 目标 |
|------|----------|------|
| 单元测试 | Model 业务逻辑 | 覆盖率 80%+ |
| 单元测试 | ViewModel 逻辑 | 覆盖率 80%+ |
| 集成测试 | Mediator 消息流 | 验证发布订阅 |

---

## 2. 核心概念

### 2.1 测试框架
Qt 常用测试框架:
- Qt Test (Qt 内置)
- Google Test (跨平台)

### 2.2 Mock Mediator
测试时需要 Mock Mediator 来隔离依赖:
```cpp
class MockMediator : public Mediator {
public:
    void Publish(const QString& tag, const QVariant& value) override {
        m_messages.append({tag, value});
    }

    QVector<QPair<QString, QVariant>> m_messages;
};
```

### 2.3 测试隔离原则
- 每个测试独立运行
- 不依赖测试执行顺序
- 清理所有副作用

---

## 3. 代码模板

### 3.1 Model 单元测试
```cpp
// tests/TestTemperatureModel.cpp
class TestTemperatureModel : public QObject {
    Q_OBJECT

private slots:
    void init() {
        m_model = new TemperatureModel();
        m_mediatorMock = new MockMediator();
        m_model->setMediator(m_mediatorMock); // 依赖注入
    }

    void cleanup() {
        delete m_model;
        delete m_mediatorMock;
    }

    void testPublishTemperature() {
        m_model->setTemperature(25.5);

        // 验证发布的消息
        QCOMPARE(m_mediatorMock->m_messages.size(), 1);
        QCOMPARE(m_mediatorMock->m_messages[0].first, "sensor/temperature");
        QCOMPARE(m_mediatorMock->m_messages[0].second.toDouble(), 25.5);
    }
};
```

### 3.2 ViewModel 单元测试
```cpp
// tests/TestTemperatureViewModel.cpp
class TestTemperatureViewModel : public QObject {
    Q_OBJECT

private slots:
    void init() {
        m_viewModel = new TemperatureViewModel();
        m_mediatorMock = new MockMediator();
        m_viewModel->setMediator(m_mediatorMock);
    }

    void testDisplayFormat() {
        // 模拟收到温度数据
        m_viewModel->ObserveData("sensor/temperature", QVariant(25.5));

        // 验证格式化输出
        QCOMPARE(m_viewModel->display(), QString("25.5°C"));
    }
};
```

### 3.3 集成测试
```cpp
// tests/TestMediatorIntegration.cpp
class TestMediatorIntegration : public QObject {
    Q_OBJECT

private slots:
    void testPublishSubscribe() {
        Mediator mediator;
        MockObserver observer;

        mediator.ConnectObserve(&observer);
        observer.Subscribe("test/tag", QVariant(), std::make_shared<AlwaysPolicy>());

        mediator.Publish("test/tag", QVariant(42));

        // 验证消息被接收
        QTRY_VERIFY(observer.m_receivedMessages.size() == 1);
    }
};
```

---

## 4. 最佳实践

- **TDD**: 先写测试，再写实现
- **Arrange-Act-Assert**: 清晰的测试结构
- **单一断言**: 每个测试验证一个行为
- **覆盖率**: 目标 80%+，重点覆盖业务逻辑

---

## 5. 常见问题

**Q: 如何测试私有方法？**
A: 使用 `QTest::qExec(this, 0, args)` 或重构为可测试设计

**Q: Mediator 单例如何测试？**
A: 使用依赖注入，通过 `setMediator()` 注入 Mock

**Q: UI 测试怎么办？**
A: 使用 Qt Test 的 GUI 测试，或手动探索性测试
```

- [ ] **Step 2: Commit**

```bash
git add ~/.claude/skills/mediator-mvvm/workflow/testing/SKILL.md
git commit -m "skills: 添加 testing skill"
```

---

## Task 9: 创建 architecture Skill

**Files:**
- Create: `~/.claude/skills/mediator-mvvm/workflow/architecture/SKILL.md`

- [ ] **Step 1: 编写 architecture SKILL.md**

```markdown
---
name: architecture
description: 架构规范和最佳实践，包括不可变性、文件组织、线程模型选择
---

# Architecture Best Practices

## 1. 快速开始（5分钟入门）

核心原则: **不可变性**、**小文件**、**清晰边界**

**必须遵守:**
- 创建新对象而非修改现有对象
- 文件小于 800 行
- 每个类/文件单一职责

---

## 2. 核心概念

### 2.1 不可变性原则
```cpp
// 错误: 修改现有对象
void updateTemperature(Model* model, double newTemp) {
    model->temperature = newTemp; // 副作用！
}

// 正确: 创建新副本
Model updateTemperature(const Model& model, double newTemp) {
    Model copy = model;
    copy.temperature = newTemp;
    return copy;
}
```

### 2.2 文件组织原则
- **多个小文件 > 少量大文件**
- 典型文件: 200-400 行
- 最大文件: 800 行
- 按功能组织，非按类型

### 2.3 线程模型选择
| 场景 | 线程模型 |
|------|----------|
| UI 交互 | 主线程 (default) |
| Modbus 通信 | 独立线程 |
| 高速数据处理 | 独立线程 |
| 文件 I/O | 独立线程 |

---

## 3. 代码模板

### 3.1 正确的不可变更新
```cpp
class UserModel : public BaseModel {
    Q_OBJECT
    Q_PROPERTY(QStringList users READ users NOTIFY usersChanged)

public:
    QStringList users() const { return m_users; }

    // 正确: 返回新列表，不修改现有列表
    void addUser(const QString& name) {
        QStringList newList = m_users;  // 复制
        newList.append(name);
        m_users = newList;              // 替换
        emit usersChanged();
    }

signals:
    void usersChanged();

private:
    QStringList m_users;
};
```

### 3.2 清晰的模块边界
```cpp
// 好的设计: 每个模块专注单一职责
class TemperatureSensor {
    // 只负责温度传感器数据获取
};

class TemperatureDisplay {
    // 只负责温度显示逻辑
};

class TemperatureController {
    // 只负责温度控制
};
```

---

## 4. 最佳实践

### 4.1 文件组织
```
model/                      # 按业务领域
├── UserModel.h/cpp
├── SensorModel.h/cpp
└── modbus/
    ├── ModbusMasterModel.h/cpp
    └── modules/
        ├── PressureModule.h/cpp
        └── FlowModule.h/cpp
```

### 4.2 类设计
- **单一职责**: 每个类只做一件事
- **清晰接口**: public 方法数 ≤ 20
- **可测试性**: 依赖注入，便于 Mock

### 4.3 命名规范
| 类型 | 规范 | 示例 |
|------|------|------|
| Model | XXXModel | UserModel |
| ViewModel | XXXViewModel | UserViewModel |
| View | XXXWidget | UserWidget |
| Module | XXXModule | PressureModule |

---

## 5. 常见问题

**Q: 文件太大了怎么办？**
A: 拆分为多个小文件，按职责分离

**Q: 如何处理共享状态？**
A: 通过 Mediator 发布/订阅，不共享可变状态

**Q: 何时用独立线程？**
A: 阻塞操作 (I/O、网络、Modbus) 用独立线程；UI 更新必须在主线程
```

- [ ] **Step 2: Commit**

```bash
git add ~/.claude/skills/mediator-mvvm/workflow/architecture/SKILL.md
git commit -m "skills: 添加 architecture skill"
```

---

## Task 10: 创建 SKILL.md 入口文件

**Files:**
- Create: `~/.claude/skills/mediator-mvvm/SKILL.md`
- Create: `~/.claude/skills/mediator-mvvm/usage/SKILL.md`
- Create: `~/.claude/skills/mediator-mvvm/workflow/SKILL.md`

- [ ] **Step 1: 创建 mediator-mvvm 主入口**

```markdown
---
name: mediator-mvvm
description: MediatorMVAQt 框架开发指南，包含框架使用和开发流程
---

# MediatorMVAQt Skills

MediatorMVAQt 是一个基于 Qt5 的 MVVM 桌面应用框架。

## 技能集结构

### usage/ (框架使用指南)
- [mediator-usage](usage/mediator-usage/SKILL.md) - Mediator/Observe 消息通信
- [model-development](usage/model-development/SKILL.md) - 创建业务 Model
- [viewmodel-development](usage/viewmodel-development/SKILL.md) - 创建视图模型
- [view-binding](usage/view-binding/SKILL.md) - View 与 ViewModel 绑定
- [modbus-module](usage/modbus-module/SKILL.md) - Modbus 通信模块

### workflow/ (开发流程指南)
- [new-feature](workflow/new-feature/SKILL.md) - 新功能开发流程
- [testing](workflow/testing/SKILL.md) - 测试策略
- [architecture](workflow/architecture/SKILL.md) - 架构最佳实践

## 快速开始

1. 阅读 [mediator-usage](usage/mediator-usage/SKILL.md) 了解消息机制
2. 阅读 [model-development](usage/model-development/SKILL.md) 创建第一个 Model
3. 阅读 [new-feature](workflow/new-feature/SKILL.md) 开发完整功能
```

- [ ] **Step 2: 创建 usage 入口**

```markdown
---
name: mediator-mvvm-usage
description: MediatorMVAQt 框架使用指南
---

# Framework Usage Guide

## 内容

- [mediator-usage](mediator-usage/SKILL.md) - Mediator/Observe 消息通信
- [model-development](model-development/SKILL.md) - 创建业务 Model
- [viewmodel-development](viewmodel-development/SKILL.md) - 创建视图模型
- [view-binding](view-binding/SKILL.md) - View 与 ViewModel 绑定
- [modbus-module](modbus-module/SKILL.md) - Modbus 通信模块

## 学习路径

1. **mediator-usage** - 理解消息通信机制（必须首先学习）
2. **model-development** - 创建数据层
3. **viewmodel-development** - 创建逻辑层
4. **view-binding** - 连接视图和视图模型
5. **modbus-module** - 特定领域开发
```

- [ ] **Step 3: 创建 workflow 入口**

```markdown
---
name: mediator-mvvm-workflow
description: MediatorMVAQt 开发流程指南
---

# Workflow Guide

## 内容

- [new-feature](new-feature/SKILL.md) - 新功能开发流程
- [testing](testing/SKILL.md) - 测试策略
- [architecture](architecture/SKILL.md) - 架构最佳实践

## 学习路径

1. **new-feature** - 完整开发流程
2. **testing** - 测试方法
3. **architecture** - 架构规范
```

- [ ] **Step 4: Commit**

```bash
git add ~/.claude/skills/mediator-mvvm/SKILL.md
git add ~/.claude/skills/mediator-mvvm/usage/SKILL.md
git add ~/.claude/skills/mediator-mvvm/workflow/SKILL.md
git commit -m "skills: 添加 mediator-mvvm 技能集入口文件"
```

---

## 执行摘要

共 10 个 Task，创建 8 个 Skill 文件 + 3 个入口文件：

| Task | 文件 |
|------|------|
| 1 | 创建目录结构 |
| 2 | usage/mediator-usage/SKILL.md |
| 3 | usage/model-development/SKILL.md |
| 4 | usage/viewmodel-development/SKILL.md |
| 5 | usage/view-binding/SKILL.md |
| 6 | usage/modbus-module/SKILL.md |
| 7 | workflow/new-feature/SKILL.md |
| 8 | workflow/testing/SKILL.md |
| 9 | workflow/architecture/SKILL.md |
| 10 | SKILL.md 入口文件 (3个) |

---

*Plan version: 1.0*
*Created: 2026-03-30*
