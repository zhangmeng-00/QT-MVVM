# MVVM 代码生成 Skill 详细设计

**创建日期**：2026-06-09
**状态**：待用户确认后实施

## 1. 目标

细化三个真正落代码的 skill：
- `write-model`
- `write-viewmodel`
- `write-view`

目标是让每个 skill 在生成代码时职责明确、模板完整、边界清晰，避免 Model/ViewModel/View 互相串层。

## 2. 通用前置条件

调用这三个 skill 前，若任务涉及跨层功能，应先已有：
- `design-mvvm-framework` 输出的组件职责。
- `design-mediator-message` 输出的 tag/type 契约。
- `design-mediator-policy` 输出的 Policy 决策。

单层小改可直接使用对应 skill，但仍需遵守本层边界和自查清单。

## 3. `write-model` 详细设计

### 3.1 Model 类型

`write-model` 应先判断 Model 类型：
- 业务 Model：处理业务规则、状态转换、聚合数据。
- 设备 Model：管理设备连接、采集、写入、重连。
- 数据源 Model：读取文件、数据库、网络或外部服务。
- 子 Model：由其他 Model 按业务条件启动，接收显式启动参数。
- 定时 Model：拥有 `QTimer` 或周期性任务。

不同类型都必须继承 `BaseModel`，不直接继承 `ActorObserve`。

### 3.2 输入契约

调用 `write-model` 时应提供：
- Model 名称和职责。
- 是否独立线程。
- 订阅 tag 清单。
- 发布 tag 清单。
- Policy 决策。
- tag/type 契约。
- 是否需要启动子 Model。
- 是否使用定时器或外部设备。
- shutdown 需要清理的资源。

### 3.3 输出结构

必须输出或修改：
- `ModelName.h`
- `ModelName.cpp`
- 构造函数。
- `modelName()`。
- `initialize()`。
- `shutdown()`。
- `SetupSubscriptions()`。
- `ObserveData()`。
- 私有 handler 或 helper 方法。
- 必要成员变量。

### 3.4 标准模式

构造函数：
- 只初始化成员。
- 不 `Subscribe()`。
- 不启动定时器。
- 不连接设备。

`initialize()`：
- 调用 `SetupSubscriptions()`。
- 如框架实际由 `AppContext::ConnectObserve()` 触发 `SetupSubscriptions()`，不得依赖 `initialize()` 才能完成订阅。

`SetupSubscriptions()`：
- 订阅 tag。
- 注册 handler 表。
- 推荐只保留 `tag -> 私有成员函数` 映射。
- lambda 只做转发，不写业务分支。
- 初始化必须发生在对象所属线程的资源，例如独立线程中的 `QTimer`。

`ObserveData()`：
```cpp
void ModelName::ObserveData(const QString& tag, const QVariant& value)
{
    Enqueue(tag, value);
}
```

handler：
- 推荐实现为私有成员函数，例如 `handleStartCommand(const QVariant& value)`。
- 私有 handler 函数第一行必须 `LOG_DEBUG`。
- 只处理当前 tag 的业务。
- 可读写成员变量。
- 可 `Publish()`。
- 可调用私有方法。
- 不直接调用 View/ViewModel/其他 Model。

推荐模式：
```cpp
RegisterHandlers({
    {"sine/cmd/start", [this](const QVariant& v) { handleStartCommand(v); }},
    {"sine/cmd/stop",  [this](const QVariant& v) { handleStopCommand(v); }},
});

void SineModel::handleStartCommand(const QVariant& value)
{
    LOG_DEBUG("SineModel",
              QString("sine/cmd/start = %1").arg(value.toBool() ? "true" : "false"));
    if (!value.toBool()) {
        return;
    }
    // 业务逻辑
}
```

### 3.5 Model 启动子 Model

允许 Model 启动子 Model，但必须：
- 通过 `AppContext` 或等价容器托管。
- 传递显式、最小、可测试的启动参数。
- 不让子 Model 反向读取父 Model 内部状态。
- 在规格中说明所有权和关闭顺序。

### 3.6 定时器和外部资源

定时器：
- 独立线程 Model 的 `QTimer` 必须在对象所属线程创建。
- 不在构造线程中创建后跨线程启动。

外部资源：
- 连接、文件、设备句柄在 `shutdown()` 中清理。
- handler 不做长时间阻塞。
- 长操作需要异步化或拆到外部 worker。

### 3.7 错误与状态发布

Model 应通过 tag 发布状态和错误：
- `module/state/...`
- `module/error/...`
- `module/log/...` 或 Logger

不要通过直接调用 ViewModel 报错。

### 3.8 自查清单

- [ ] 是否继承 `BaseModel`。
- [ ] 构造函数是否只初始化。
- [ ] 订阅和 handler 是否在 `SetupSubscriptions()`。
- [ ] `RegisterHandlers()` 是否只做 tag 到私有函数的映射。
- [ ] `ObserveData()` 是否一行入队/dispatch。
- [ ] 私有 handler 第一行是否 `LOG_DEBUG`。
- [ ] 是否没有直接调用 View/ViewModel/其他 Model。
- [ ] 子 Model 是否由容器托管并接收显式参数。
- [ ] 定时器是否在对象所属线程创建。
- [ ] shutdown 是否清理外部资源。

## 4. `write-viewmodel` 详细设计

### 4.1 ViewModel 类型

`write-viewmodel` 应先判断 ViewModel 类型：
- 页面 ViewModel：服务一个顶层或页面级 View。
- 子组件 ViewModel：服务一个局部控件或子 View。
- 列表/表格 ViewModel：暴露 model 或列表数据。
- 图表 ViewModel：维护图表点、范围、颜色、显示状态。
- 表单 ViewModel：维护输入值、校验状态、提交命令。

### 4.2 输入契约

调用 `write-viewmodel` 时应提供：
- ViewModel 名称和对应 View。
- UI 状态属性清单。
- 用户事件清单。
- 订阅 tag 清单。
- 发布命令 tag 清单。
- tag/type 契约。
- Policy 决策。
- 初始值。

### 4.3 输出结构

必须输出或修改：
- `ViewModelName.h`
- `ViewModelName.cpp`
- `Q_PROPERTY`。
- getter。
- changed signal。
- 状态 update/set 方法。
- `SetupSubscriptions()`。
- handler 映射。
- 每个订阅 tag 对应的私有 handler 函数。
- `ObserveData()`。
- 用户事件入口 override 或公共转发方法。

### 4.4 SetupSubscriptions 规则

`SetupSubscriptions()` 只做两件事：
- `Subscribe(...)`。
- `RegisterHandlers({...})`。

`RegisterHandlers({...})`：
- 只保留 `tag -> 私有成员函数` 映射。
- lambda 只转发，不写业务逻辑、状态转换或分支判断。
- 具体业务放到私有 handler 函数。
- 私有 handler 第一行仍然必须 `LOG_DEBUG`。

推荐模式：
```cpp
void MainViewModel::SetupSubscriptions()
{
    Subscribe("business/status", QVariant(QStringLiteral("idle")),
              std::make_shared<AlwaysPolicy>(true));

    RegisterHandlers({
        {"business/status", [this](const QVariant& v) { handleBusinessStatus(v); }},
    });
}
```

### 4.5 Q_PROPERTY 规则

每个 UI 状态属性：
- 必须有 READ。
- 可变属性必须有 NOTIFY。
- getter 必须 const。
- update/set 方法必须避免重复 emit。
- 属性类型应适合 UI 消费，不把复杂业务对象直接暴露给 View。

示例：
```cpp
Q_PROPERTY(QString status READ status NOTIFY statusChanged)
```

### 4.6 状态更新规则

ViewModel 可做：
- 将 Model 状态转为 UI 可显示状态。
- 保存颜色、文本、启用状态、列表数据等 UI 状态。
- 轻量格式转换。

ViewModel 不做：
- 设备操作。
- 数据库操作。
- 长耗时计算。
- 直接调用 Model。
- 直接操作 View 控件。

### 4.7 用户事件规则

用户事件入口：
- 将按钮、滑块、输入事件转换为命令 tag。
- 可更新本地 UI 状态。
- 使用 `Publish()` 发命令。
- 不直接调用 Model。

### 4.8 订阅 handler 规则

订阅 handler：
- 必须实现为语义清晰的私有成员函数，例如 `handleBusinessStatus(const QVariant& value)`。
- 第一行 `LOG_DEBUG`。
- 读取 QVariant 并转换为 UI 状态。
- 调用私有 update 方法。
- 不直接操作控件。
- 不把业务逻辑写进 `RegisterHandlers({...})` 的 lambda。

### 4.9 自查清单

- [ ] 是否继承 `BaseViewModel`。
- [ ] 每个属性是否有 READ 和 NOTIFY。
- [ ] update/set 是否避免重复 emit。
- [ ] `SetupSubscriptions()` 是否只包含 `Subscribe(...)` 和 `RegisterHandlers({...})`。
- [ ] `RegisterHandlers()` 是否只做 tag 到私有函数的映射。
- [ ] lambda 是否只转发、不写业务逻辑。
- [ ] 用户事件是否只 Publish 命令 tag。
- [ ] 订阅 handler 是否更新 ViewModel 状态而非 View。
- [ ] 私有 handler 第一行是否 `LOG_DEBUG`。
- [ ] 是否没有直接调用 Model/View。
- [ ] 是否遵循 tag/type/Policy 契约。

## 5. `write-view` 详细设计

### 5.1 View 类型

`write-view` 应先判断 View 类型：
- 顶层 View：由 `main.cpp` 创建。
- 页面 View：由父 View 嵌套。
- 子组件 View：服务一个局部 UI。
- 图表 View：允许 UI-only 的绘图刷新。
- 表单 View：控件输入和校验提示展示。

### 5.2 输入契约

调用 `write-view` 时应提供：
- View 名称。
- 对应 ViewModel 类型。
- 控件清单。
- 布局结构。
- Binding 清单。
- 用户事件转发清单。
- 子 View 清单。
- 样式表配置需求。

### 5.3 输出结构

必须输出或修改：
- `ViewName.h`
- `ViewName.cpp`
- 构造函数。
- 析构函数。
- `setupUI()`。
- `setupDefaultStyle()`。
- `setupBindings()`。
- `setupConnections()`。
- 样式表接口。
- 必要的 UI-only 更新方法。

### 5.4 构造流程

推荐顺序：
1. 创建 ViewModel。
2. `setupUI()`。
3. `setupDefaultStyle()`。
4. `setupBindings()`。
5. `setupConnections()`。
6. `AppContext::ConnectObserve(m_viewModel)`。
7. 如需要，发布默认 UI 参数。

### 5.5 ViewModel 创建规则

View 创建自己的 ViewModel：
```cpp
m_viewModel(new MyViewModel(this))
```

ViewModel 注册：
```cpp
AppContext::instance().ConnectObserve(m_viewModel);
```

启动器和 main 不统一创建 ViewModel。

### 5.6 Binding 规则

使用 `Binding::BindProperty()`：
- ViewModel 属性 -> View 控件属性。
- 不做 Model -> View 绑定。
- 复杂 UI 更新可通过 ViewModel signal 连接到 View 的 UI-only 方法。

### 5.7 事件转发规则

控件事件：
- 只转发给 ViewModel 公共事件入口。
- 不写业务判断。
- 不直接 Publish，除非框架明确允许 View 作为 Observe；默认不允许。

### 5.8 样式表接口规则

View 必须预留：
- `setStyleSheetPath(const QString& path)` 或等价接口。
- `setCustomStyleSheet(const QString& styleSheet)` 或等价接口。
- `setupDefaultStyle()`。

要求：
- 默认样式可作为 fallback。
- 外部或父 View 可覆盖样式。
- 空路径、读取失败、空样式字符串不崩溃。
- Model/ViewModel 不参与样式表加载。

### 5.9 允许的 UI-only 逻辑

View 可包含：
- 图表刷新。
- 控件显示格式。
- 布局切换。
- 颜色、样式、可见性更新。

View 不可包含：
- 业务规则。
- 设备或数据源操作。
- Model 调用。
- 跨层状态计算。

### 5.10 自查清单

- [ ] View 是否创建自己的 ViewModel。
- [ ] ViewModel 是否注册到 AppContext。
- [ ] 构造流程是否清晰。
- [ ] Binding 是否从 ViewModel 到 View。
- [ ] 控件事件是否转发给 ViewModel。
- [ ] 是否预留样式表接口。
- [ ] UI-only 逻辑是否没有业务含义。
- [ ] 是否没有直接调用 Model。

## 6. 验收标准

- 三个 skill 的详细设计覆盖输入、输出、模板结构和禁止事项。
- Model/ViewModel/View 的边界足够清晰。
- View 中允许的 UI-only 逻辑与禁止的业务逻辑有明确区分。
- Model 定时器、外部资源、子 Model 启动规则明确。
- ViewModel 的属性、事件、订阅 handler 规则明确。
