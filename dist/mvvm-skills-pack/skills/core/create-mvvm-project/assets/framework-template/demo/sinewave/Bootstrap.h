#pragma once

class AppContext;
class LogModel;
class SineModel;

/*
 * Bootstrap
 *
 * 职责：在应用主线程、事件循环启动前装配 Sinewave Demo 的全局 Model。
 * 约束：仅管理组件级生命周期，不创建 View/ViewModel，也不关闭 AppContext 或 Mediator。
 */
namespace Bootstrap {

struct CoreObjects {
    LogModel* logModel = nullptr;
    SineModel* sineModel = nullptr;
};

/*
 * 安装全局 Model
 *
 * 参数说明：
 *   - context：托管组件的应用上下文
 *
 * 返回值：已安装组件的稳定指针快照；重复调用返回同一组对象。
 * 约束：必须在主线程且 QApplication 事件循环启动前调用；构造失败视为致命错误，不支持重试。
 */
CoreObjects InstallAll(AppContext& context);

/*
 * 关闭全局 Model
 *
 * 参数说明：
 *   - context：与 InstallAll 对应的应用上下文
 *
 * 副作用：按安装逆序关闭具有生命周期接口的组件；重复调用不会重复关闭。
 */
void Shutdown(AppContext& context);

}
