#include "SineQmlRegistration.h"

#include "BaseViewModel.h"
#include "QmlViewModelRegistration.h"
#include "SineViewEventIdsQml.h"
#include "SineViewModel.h"

void registerSineQmlTypes()
{
    MEDIATOR_REGISTER_QML_VIEWMODEL(BaseViewModel,
                                    "MyFramework.Qml", 1, 0,
                                    "BaseViewModel");
    MEDIATOR_REGISTER_QML_VIEWMODEL(SineViewModel,
                                    "MyFramework.Qml", 1, 0,
                                    "SineViewModel");
    SineViewEventIdsQml::registerSingleton();
}
