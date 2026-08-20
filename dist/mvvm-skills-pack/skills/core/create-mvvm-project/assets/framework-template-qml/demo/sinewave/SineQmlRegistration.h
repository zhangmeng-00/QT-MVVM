#pragma once

/*
 * 注册 Sinewave QML 所需的全部类型。
 *
 * 统一注册入口避免 main_qml / main_dual 各自维护类型列表，
 * 从根源上防止 BaseViewModel 等依赖类型漏注册。
 */
void registerSineQmlTypes();
