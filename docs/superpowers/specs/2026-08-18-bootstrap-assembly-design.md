# Bootstrap 全局组件装配设计

**创建日期**：2026-08-18  
**状态**：已确认，待实施  
**命名**：`Bootstrap::InstallAll(AppContext&)` / `Bootstrap::Shutdown(AppContext&)`

---

## 1. 目标

为应用中的全局共享组件建立唯一、可检查的组装入口。该入口集中创建并接入 Model、设备驱动、后台服务、日志服务与显式配置，避免这些组件分散在 `main.cpp`、View 构造函数或业务代码中创建。

Bootstrap 不承担业务逻辑；它只声明“应用由哪些组件组成、以何种依赖顺序启动和停止”。

---

## 2. 总体启动流程

```text
main.cpp
  → QApplication / QGuiApplication
  → AppContext::instance()
  → Bootstrap::InstallAll(ctx)          // 全局 Model / 设备 / 服务
  → 顶层 View                            // View 自己创建自己的 ViewModel
  → app.exec()
  → Bootstrap::Shutdown(ctx)            // 停止 / Flush / Close（反向依赖顺序）
```

QML 路径额外要求：

```text
Bootstrap::InstallAll(ctx)
  → registerQmlTypes()                  // BaseViewModel / 具体 VM / EventIds
  → QQmlApplicationEngine::load()
  → QML View 创建自己的 ViewModel 并 ConnectObserve
```

---

## 3. Bootstrap 职责边界

### 3.1 可以做

- 使用 `AppContext::AddComponent<T>(显式参数)` 创建全局共享 Model、设备驱动、后台服务。
- 从显式配置对象取得设备构造参数，例如 `DeviceConfigs::mfc()`。
- 按依赖顺序创建组件：基础服务 → 日志服务 → 设备/采集 Model → 聚合/业务 Model。
- 在 `CoreObjects` 中返回组件指针快照，供启动、诊断或兼容层使用。
- 在 `Shutdown` 中按反向依赖顺序调用已有的 `shutdown()` / `stop()` / `flush()` / `close()`。

### 3.2 不可以做

- 不创建 View 或 ViewModel。
- 不把业务逻辑、设备轮询逻辑、Mediator tag 处理写进 Bootstrap。
- 不使用 `new + SetParentIfQObject + ConnectObserve` 三段式手动组装。
- 不在 Bootstrap 内硬编码地址、端口、设备编号、数据库路径等环境配置。
- 不让 View / ViewModel 通过 Bootstrap getter 获取 Model 并跨层直接调用。

---

## 4. 标准接口

```cpp
namespace Bootstrap {

struct CoreObjects {
    LogModel* logModel = nullptr;
    SineModel* sineModel = nullptr;
    // 按项目实际全局组件增加，不放 ViewModel / View。
};

CoreObjects InstallAll(AppContext& ctx);
void Shutdown(AppContext& ctx);

} // namespace Bootstrap
```

### 4.1 幂等规则

- 多次 `InstallAll(ctx)` 返回同一份 `CoreObjects`，不得重复创建组件或重复订阅。
- `g_installed` 只能在**全部组件成功组装后**置为 true。
- 如果组装过程中失败，必须保留可重试状态，不得留下“已安装但组件不完整”的标志。

### 4.2 生命周期规则

- 同线程对象：`AddComponent` 会设置 `AppContext` parent，生命周期由 parent 托管。
- 独立线程对象：`AddComponent` 会跳过 `setParent`，但必须记录在 `AppContext::m_components`；不得依赖跨线程 QObject parent。
- 不要额外调用 `ConnectObserve`：`AddComponent<T>` 已对 `Observe` 子类自动接入 Mediator。

### 4.3 CoreObjects 使用规则

- `CoreObjects` 是装配结果，不是 Service Locator。
- getter 仅允许 `main.cpp`、Bootstrap 自身、诊断/兼容层使用。
- View / ViewModel 不得调用 `Bootstrap::userModel()` 一类 getter；跨层协作必须通过 Mediator tag。

---

## 5. 示例：Sinewave Demo

```cpp
namespace Bootstrap {

CoreObjects InstallAll(AppContext& ctx)
{
    static CoreObjects core;
    static bool installed = false;
    if (installed) {
        return core;
    }

    auto* logModel = ctx.AddComponent<LogModel>(
        QStringLiteral("user/logging"),
        QStringLiteral("user/logList"),
        nullptr,
        true);

    auto* sineModel = ctx.AddComponent<SineModel>(nullptr, true);

    core.logModel = logModel;
    core.sineModel = sineModel;
    installed = true;
    return core;
}

void Shutdown(AppContext& ctx)
{
    Q_UNUSED(ctx);
    // 未来按反向依赖顺序调用组件已有 shutdown/flush/close。
}

} // namespace Bootstrap
```

`main.cpp` 只负责：

```cpp
AppContext& ctx = AppContext::instance();
Bootstrap::InstallAll(ctx);
auto* view = new SineView(); // View 自建并注册自己的 ViewModel
```

---

## 6. Skills 落实范围

| Skill | 必须落实的规则 |
|---|---|
| `write-app-bootstrapper` | 使用 Bootstrap::InstallAll / Shutdown；main 只做应用壳与顶层 View 创建；不创建 ViewModel。|
| `design-mvvm-framework` | 输出全局组件装配表、依赖顺序、配置来源、Shutdown 反向顺序。|
| `write-model` | 全局共享 Model 不在 View/VM 中创建；由 Bootstrap 通过 AddComponent 组装。|
| `write-view` / `write-qml-view` | View 只能创建自己的 ViewModel，不能创建或获取全局 Model。|
| `project-mvvm-contract` | 禁止 View/VM 调 Bootstrap getter；禁止 Bootstrap 创建 View/VM。|
| `project-implementation` | 新增全局组件时必须更新 Bootstrap 装配表与验证。|
| `create-mvvm-project` 模板 | 提供 Bootstrap.h/.cpp 骨架，Widgets/QML 模板均适用。|

---

## 7. 验证标准

1. `InstallAll` 多次调用不会重复创建组件或重复订阅。
2. 全局 Model 创建只出现在 Bootstrap，不出现在 View / ViewModel / QML 中。
3. Bootstrap 使用 `AddComponent`，不出现手动 `new + setParent + ConnectObserve` 组合。
4. View / ViewModel 不使用 Bootstrap getter。
5. Sinewave Widgets、QML、双视图三个入口均由 `Bootstrap::InstallAll` 组装 Model/日志链路。
6. `ctest`、Demo 冒烟、Skills/模板校验通过。
