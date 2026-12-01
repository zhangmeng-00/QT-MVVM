#include "Bootstrap.h"

#include "AppContext.h"
#include "SineModel.h"

#include <QMetaObject>
#include <QString>
#include <QThread>

namespace {

Bootstrap::CoreObjects coreObjects;
AppContext* installedContext = nullptr;
bool shutdownCompleted = false;

}

Bootstrap::CoreObjects Bootstrap::InstallAll(AppContext& context)
{
    if (installedContext != nullptr) {
        Q_ASSERT_X(installedContext == &context,
                   "Bootstrap::InstallAll",
                   "Bootstrap is already installed for another AppContext");
        return coreObjects;
    }

    SineModel* const sineModel = context.AddComponent<SineModel>(nullptr, true);

    coreObjects.sineModel = sineModel;
    installedContext = &context;
    shutdownCompleted = false;
    return coreObjects;
}

void Bootstrap::Shutdown(AppContext& context)
{
    if (shutdownCompleted || installedContext != &context) {
        return;
    }

    if (coreObjects.sineModel != nullptr) {
        SineModel* const sineModel = coreObjects.sineModel;
        if (QThread::currentThread() == sineModel->thread()) {
            sineModel->shutdown();
        } else {
            QMetaObject::invokeMethod(
                sineModel,
                [sineModel]() { sineModel->shutdown(); },
                Qt::BlockingQueuedConnection);
        }
        context.RemoveComponent(sineModel);
        coreObjects.sineModel = nullptr;
    }

    shutdownCompleted = true;
    installedContext = nullptr;
}
