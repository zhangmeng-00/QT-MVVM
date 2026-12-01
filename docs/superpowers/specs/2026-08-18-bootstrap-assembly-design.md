# Bootstrap 全局组件装配设计

**创建日期**：2026-08-18  
**状态**：已实施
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
- 在 `Shutdown` 中按反向依赖顺序调用已有的 `shutdown()` / `stop()` / `flush()` / `close()`，随后调用 `AppContext::RemoveComponent()` 销毁组件。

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
- `InstallAll(ctx)` 只允许由主线程在事件循环启动前调用，不承诺并发调用安全。
- `installed` 只能在**全部组件成功组装后**置为 true。
- `AddComponent<T>()` 没有事务回滚能力。若组件构造抛出异常，异常必须向调用方传播，`installedContext` 保持空；调用方必须把它视为不可恢复的启动失败并终止启动，不得承诺在部分组装后重试。

### 4.2 生命周期规则

- 同线程对象：`AddComponent` 会设置 `AppContext` parent，生命周期由 parent 托管。
- 独立线程对象：`AddComponent` 会跳过 `setParent`，但必须记录在 `AppContext::m_components`；不得依赖跨线程 QObject parent。
- 不要额外调用 `ConnectObserve`：`AddComponent<T>` 已对 `Observe` 子类自动接入 Mediator。
- `Shutdown` 在 `app.exec()` 返回后按反向依赖顺序调用组件已有的 `shutdown()` / `stop()` / `flush()` / `close()`，再调用 `AppContext::RemoveComponent()` 销毁组件；独立线程组件的资源关闭必须在其所属线程执行。`AppContext::RemoveComponent()` 负责把跨线程组件迁移到调用线程后删除，避免跨线程 QObject 删除泄漏。
- `Shutdown` 必须清空 `CoreObjects` 指针和已安装上下文状态，允许重复调用，并允许关闭后重新 `InstallAll(ctx)`。
- `Shutdown` 不负责关闭 `AppContext` 或 Mediator 线程；Mediator 线程关闭由 `AppContext` 析构函数中的私有流程负责。

### 4.3 CoreObjects 使用规则

- `CoreObjects` 是装配结果，不是 Service Locator。
- getter 仅允许 `main.cpp`、Bootstrap 自身、诊断/兼容层使用。
- View / ViewModel 不得调用 `Bootstrap::userModel()` 一类 getter；跨层协作必须通过 Mediator tag。

---

## 5. 示例：Sinewave Demo

```cpp
namespace Bootstrap {

namespace {
CoreObjects core;
AppContext* installedContext = nullptr;
bool shutdownCompleted = false;
} // namespace

CoreObjects InstallAll(AppContext& ctx)
{
    if (installedContext != nullptr) {
        return core;
    }

    LogModel* const logModel = ctx.AddComponent<LogModel>(
        QStringLiteral("user/logging"),
        QStringLiteral("user/logList"),
        nullptr,
        true);

    SineModel* const sineModel = ctx.AddComponent<SineModel>(nullptr, true);
    core.logModel = logModel;
    core.sineModel = sineModel;
    installedContext = &ctx;
    shutdownCompleted = false;
    return core;
}

void Shutdown(AppContext& ctx)
{
    if (shutdownCompleted || installedContext != &ctx) {
        return;
    }

    if (core.sineModel) {
        SineModel* const sineModel = core.sineModel;
        if (QThread::currentThread() == sineModel->thread()) {
            sineModel->shutdown();
        } else {
            QMetaObject::invokeMethod(
                sineModel,
                [sineModel]() { sineModel->shutdown(); },
                Qt::BlockingQueuedConnection);
        }
        ctx.RemoveComponent(sineModel);
        core.sineModel = nullptr;
    }

    if (core.logModel) {
        LogModel* const logModel = core.logModel;
        if (QThread::currentThread() == logModel->thread()) {
            logModel->shutdown();
        } else {
            QMetaObject::invokeMethod(
                logModel,
                [logModel]() { logModel->shutdown(); },
                Qt::BlockingQueuedConnection);
        }
        ctx.RemoveComponent(logModel);
        core.logModel = nullptr;
    }
    shutdownCompleted = true;
    installedContext = nullptr;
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
7. `InstallAll` 的部分失败不会被描述为可重试；构造异常作为不可恢复的启动失败向上传播。
8. `Shutdown` 可重复调用，按反向顺序关闭并通过 `RemoveComponent` 销毁组件，清空静态状态且支持再次安装；不调用 `AppContext` 的私有 Mediator 关闭流程。
9. 使用 `LogModel` 的目标必须显式链接 Qt Sql；QML 模板只保留无 UI 的 `LogModel`，仍需 Qt Sql 依赖。
