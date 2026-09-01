#include <QApplication>

#include "AppContext.h"
#include "Bootstrap.h"
#include "Logger.h"
#include "SineView.h"

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("SinewaveDemo");

    // ============================================================
    // 1. AppContext — 创建 Mediator 及其后台线程
    // ============================================================
    AppContext& ctx = AppContext::instance();

    Bootstrap::InstallAll(ctx);
    Logger::instance()->setPublishTag(QStringLiteral("user/logging"));

    // ============================================================
    // 4. SineView — 主界面（主线程）
    //    内部创建：SineViewModel + LogListView(含 LogListViewModel)
    //    并自动 ConnectObserve 到 Mediator
    // ============================================================
    SineView* sineView = new SineView();
    sineView->show();

    int result = app.exec();

    // 清理
    delete sineView;
    Bootstrap::Shutdown(ctx);

    return result;
}
