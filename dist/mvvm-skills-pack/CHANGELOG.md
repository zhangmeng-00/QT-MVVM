# MVVM Skills Pack 修改日志

## 2026-12-02 · CHG-20261202-008

合入 007 的 AppContext 所属线程检查及托管采样测试。两个模板保留 tests-only 模式，带示例时采样测试链接 MediatorRuntime。已停止的所属线程恢复事件循环后可重试移除。

## 2026-12-02 · CHG-20261202-005

以十二月框架与 Qt 5.15.2 正弦示例为基线，同步 Widgets/QML 模板和技能。业务 Tag 归应用所有；订阅使用实际载荷的类型样板；明确托管组件与外部观察者的释放责任。Qt Charts 的独立 QML 窗口使用 QApplication。只生成测试时，两套模板均保留 TopicPolicyTests，按实际应用目标登记 SinewaveDemoTests。安装与生成命令见 [包说明](README.md)。

候选范围为技能包，框架整合和正式安装另行复核。
