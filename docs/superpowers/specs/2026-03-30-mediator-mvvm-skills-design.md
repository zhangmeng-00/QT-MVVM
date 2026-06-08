# MediatorMVAQt Skills 设计文档

## 1. 概述

本文档定义 MediatorMVAQt 框架的技能集（Skills），用于指导外部贡献者快速上手并遵循统一的开发规范。

### 1.1 背景

MediatorMVAQt 是一个基于 Qt5 的 MVVM 桌面应用框架，采用 Mediator、Observer、Actor 模式实现组件解耦。外部贡献者需要一个清晰、规范的技能文档来快速理解框架使用方法。

### 1.2 目标

- 降低外部贡献者的学习门槛
- 统一开发规范和代码风格
- 指导完整的新功能开发流程

---

## 2. 技能集架构

### 2.1 目录结构

```
skills/mediator-mvvm/
├── usage/                          # 框架使用指南
│   ├── mediator-usage.md           # Mediator/Observe 消息通信
│   ├── model-development.md         # 创建业务 Model
│   ├── viewmodel-development.md     # 创建视图模型
│   ├── view-binding.md             # View 与 ViewModel 绑定
│   └── modbus-module.md            # Modbus 通信模块
└── workflow/                       # 开发流程指南
    ├── new-feature.md              # 新功能开发流程
    ├── testing.md                   # 测试策略
    └── architecture.md              # 架构最佳实践
```

### 2.2 技能分类

| 分类 | Skill | 目的 |
|------|-------|------|
| **usage** | mediator-usage | 掌握消息通信机制 |
| **usage** | model-development | 创建业务 Model |
| **usage** | viewmodel-development | 创建视图模型 |
| **usage** | view-binding | View 与 ViewModel 绑定 |
| **usage** | modbus-module | 开发 Modbus 通信模块 |
| **workflow** | new-feature | 完整开发流程 |
| **workflow** | testing | 测试策略 |
| **workflow** | architecture | 架构最佳实践 |

---

## 3. Skill 规格定义

### 3.1 Skill 内容模板

每个 Skill 必须包含以下章节：

```markdown
## 1. 快速开始（5分钟入门）
   - 最少必要知识
   -  hello world 示例

## 2. 核心概念（必须掌握）
   - 关键概念解释
   - 架构图或流程图

## 3. 代码模板（可直接复制）
   - 可运行的代码模板
   - 关键代码注释

## 4. 最佳实践（注意事项）
   - 推荐做法
   - 常见错误

## 5. 常见问题（FAQ）
   - Q&A 形式
   - 典型问题解答
```

### 3.2 详细规格

#### 3.2.1 mediator-usage

**目的：** 掌握 Mediator/Topic/Observe 的消息通信机制

**核心内容：**
- Publish/Subscribe 语法
- Topic 管理机制
- Policy 选择（AlwaysPolicy vs ValueChangedPolicy）
- Tag 命名规范
- 线程安全注意事项

#### 3.2.2 model-development

**目的：** 掌握创建业务 Model 的标准步骤

**核心内容：**
- 继承 BaseModel 结构
- modelName() 实现
- initialize() 初始化模式
- SetupSubscriptions() 设置订阅
- ObserveData() 消息处理
- Publish() 发布消息

**模板：**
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

#### 3.2.3 viewmodel-development

**目的：** 掌握创建视图模型的标准步骤

**核心内容：**
- 继承 BaseViewModel 结构
- Q_PROPERTY 宏使用
- NOTIFY 信号声明
- 事件处理方法重写（onClicked, onValueChanged 等）
- 属性绑定

**模板：**
```cpp
class MyViewModel : public BaseViewModel {
    Q_OBJECT
    Q_PROPERTY(Type property READ property NOTIFY propertyChanged)

public:
    explicit MyViewModel(QObject* parent = nullptr)
        : BaseViewModel(parent) {
        Subscribe("tag", defaultValue, std::make_shared<AlwaysPolicy>(true));
    }

    Type property() const { return m_property; }

signals:
    void propertyChanged();

protected:
    void ObserveData(const QString& tag, const QVariant& value) override {
        // 处理订阅消息
    }

    void onClicked(const QString& senderId) override {
        // 处理按钮点击
    }

private:
    Type m_property;
};
```

#### 3.2.4 view-binding

**目的：** 掌握 View 与 ViewModel 绑定方法

**核心内容：**
- Binding::BindProperty 语法
- 支持的控件和属性
- 绑定方向（ViewModel → View 单向）
- 初始值同步
- 动态绑定解除

**示例：**
```cpp
// 绑定标签文本
Binding::BindProperty(ui->label, "text", viewModel, "title");

// 绑定按钮启用状态
Binding::BindProperty(ui->pushButton, "enabled", viewModel, "canSave");

// 绑定列表模型
Binding::BindProperty(ui->listView, "model", viewModel, "dataModel");
```

#### 3.2.5 modbus-module

**目的：** 掌握创建 Modbus 通信模块的方法

**核心内容：**
- 继承 ModbusModuleBase
- buildReadUnit() 定义读取寄存器
- handleReadResult() 解析响应
- cmd/* 订阅处理
- state/* 发布

**模板：**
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
        // 解析寄存器，发布 state
    }

    void ObserveData(const QString& tag, const QVariant& value) override {
        if (tag.endsWith("/cmd/action")) {
            // 处理命令
        }
    }

private:
    int m_unitId;
    int m_baseReg;
};
```

#### 3.2.6 new-feature

**目的：** 指导完整的新功能开发流程

**流程步骤：**
1. **需求分析** — 确定 Model/ViewModel/View 职责
2. **创建 Model** — 按 model-development skill
3. **创建 ViewModel** — 按 viewmodel-development skill
4. **创建 View** — UI 设计与绑定
5. **绑定连接** — 按 view-binding skill
6. **测试验证** — 按 testing skill

**示例流程：开发一个温度显示功能**

```
1. 创建 TemperatureModel（发布 sensor/temperature）
2. 创建 TemperatureViewModel（订阅并显示）
3. 创建 TemperatureWidget（展示温度）
4. Binding::BindProperty 连接
5. 编写单元测试
```

#### 3.2.7 testing

**目的：** 定义测试策略和测试方法

**核心内容：**
- 单元测试框架选择
- Model 测试方法
- ViewModel 测试方法
- Mock Mediator 技巧
- 覆盖率目标（80%+）

**测试层次：**
| 层次 | 测试对象 | 目标 |
|------|----------|------|
| 单元测试 | Model 业务逻辑 | 覆盖率 80%+ |
| 单元测试 | ViewModel 逻辑 | 覆盖率 80%+ |
| 集成测试 | Mediator 消息流 | 验证发布订阅 |

#### 3.2.8 architecture

**目的：** 定义架构规范和最佳实践

**核心内容：**
- 不可变性原则（创建新对象而非修改）
- 文件组织规范（多个小文件 > 少量大文件）
- 线程模型选择（主线程 vs 独立线程）
- Tag 命名约定
- 错误处理规范

---

## 4. 实现计划

### 4.1 实现顺序

1. **mediator-usage** — 基础中的基础
2. **model-development** — Model 是数据源头
3. **viewmodel-development** — ViewModel 处理逻辑
4. **view-binding** — 连接 View 和 ViewModel
5. **new-feature** — 整合以上为完整流程
6. **modbus-module** — 特定领域指导
7. **testing** — 质量保障
8. **architecture** — 最佳实践总结

### 4.2 文件命名

所有 skill 文件使用 kebab-case：`mediator-usage.md`、`viewmodel-development.md`

---

## 5. 目标用户

**主要：** 外部贡献者
- 需要快速理解框架架构
- 需要遵循统一开发规范
- 需要明确的新功能开发步骤

---

*文档版本: 1.0*
*创建日期: 2026-03-30*
