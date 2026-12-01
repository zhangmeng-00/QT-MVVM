# Optional Logging and Framework Docs Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Remove logging from the standard core/runtime boundary, split it into optional Core/UI targets, and rewrite framework documentation to match the real architecture.

**Architecture:** Keep `MediatorCore` limited to messaging, actors, policies, BaseModel and BaseViewModel. Move `LogEntry` and `Logger` into optional `MediatorLoggingCore`; keep SQLite persistence and Widgets presentation in `MediatorLoggingUi`. Target creation and consumer migration are atomic so every checkpoint remains buildable.

**Tech Stack:** C++17, Qt 5.15, CMake, Qt Core/Widgets/SQL/QML, Qt Test.

---

### Task 1: Atomically split logging targets and migrate consumers

**Files:**
- Create: `ext/logging-core/CMakeLists.txt`, `ext/logging-core/LogEntry.h`, `ext/logging-core/Logger.h`, `ext/logging-core/Logger.cpp`
- Modify: `CMakeLists.txt`, `core/CMakeLists.txt`, `app/CMakeLists.txt`, `ext/CMakeLists.txt`, `ext/logging/CMakeLists.txt`
- Modify: `ext/logging/LogModel.*`, `ext/logging/LogListViewModel.*`, `demo/sinewave/SineModel.*`, `demo/sinewave/SineViewModel.*`, `demo/sinewave/Bootstrap.*`
- Modify: `demo/sensordemo/CMakeLists.txt` and only Sensor components that currently log
- Modify: `tests/CMakeLists.txt`, `tests/MediatorBenchmark.cpp`, `tests/BaseViewModelTests.cpp`, `tests/LogListViewModelTests.cpp`, `tests/BootstrapTests.cpp`
- Delete after migration: `core/model/LogEntry.h`, `app/log/Logger.h`, `app/log/Logger.cpp`

- [ ] Add `MEDIATOR_ENABLE_LOGGING_CORE=OFF` and `MEDIATOR_ENABLE_LOGGING_UI=OFF`; use an internal effective Core flag when UI is ON without rewriting the user cache.
- [ ] Make Qt discovery conditional: Core always; Widgets for Binding/demos/UI; SQL for LoggingUi; Qml/Quick for QML; Network/SerialBus only for active consumers.
- [ ] Create `MediatorLoggingCore`, public build include directory `ext/logging-core`, installed headers under `include/MediatorLoggingCore`, plus install/export/package rules; provide no legacy alias.
- [ ] Rename the existing UI target to `MediatorLoggingUi`, link LoggingCore/Binding/Widgets/SQL, and add matching install/export rules.
- [ ] Move LogEntry/LogLevel/metatype declarations and Logger. Preserve `logEmitted` and console output as LoggingCore behavior.
- [ ] Remove Logger singleton and `LOG_*` macros. Only existing logging call sites gain an optional trailing `Logger* logger = nullptr`; forward-declare where possible and check null before calls.
- [ ] Keep Logger in the AppContext thread. Install Logger before dependents; shutdown/remove dependents first, then Logger. Treat RemoveComponent failure as shutdown failure and retain the pointer.
- [ ] Refactor `MediatorBenchmark` to a core-native payload and make `BaseViewModelTests` logging-independent. Gate actual logging tests behind logging options.
- [ ] Test Logger publication, null injection, SQLite persistence, list publication/ViewModel updates, Logger and LogModel `QPointer` invalidation, and a second install/use/shutdown cycle.
- [ ] Configure/build/test `CORE=OFF UI=OFF`, `CORE=ON UI=OFF`, and `CORE=OFF UI=ON`; each exposes only expected dependencies.
- [ ] Do not commit unless separately authorized.

### Task 2: Synchronize templates and skills

**Files:**
- Modify: `dist/mvvm-skills-pack/skills/core/create-mvvm-project/SKILL.md`
- Modify: `dist/mvvm-skills-pack/skills/core/create-mvvm-project/scripts/create_project.py`
- Modify template roots: `.../assets/framework-template/` and `.../assets/framework-template-qml/`
- Modify: `dist/.../skills/core/write-model/SKILL.md`, `write-viewmodel/SKILL.md`, `write-app-bootstrapper/SKILL.md`
- Modify: `dist/.../skills/governance/project-mvvm-contract/SKILL.md`, `project-implementation/SKILL.md`, `project-verification/SKILL.md`
- Modify: `dist/mvvm-skills-pack/MANIFEST.md`, `scripts/verify_template_sync.py`, `scripts/verify_skill_templates.py`

- [ ] Delete template `core/model/LogEntry.h` and `app/log/Logger.*`; add LoggingCore to both templates.
- [ ] Widgets template supports optional LoggingCore/UI. QML template may support LoggingCore but must not copy/link `LogListView` or default-enable LoggingUi.
- [ ] Remove skill rules that require handler-first `LOG_DEBUG`; document optional explicit injection.
- [ ] Update creation options and manifests for new targets and paths.
- [ ] Run both verification scripts; expected PASS.
- [ ] Configure generated Widgets templates with logging OFF and UI ON; configure generated QML templates with logging OFF and Core ON/UI OFF.
- [ ] Do not commit unless separately authorized.

### Task 3: Rewrite framework documentation

**Files:**
- Modify: `README.md`
- Modify: `docs/使用说明.md`
- Create: `docs/framework-architecture.md`
- Modify: `docs/todo.md`, `docs/skills-pack-current-state.md` only where current-state evidence changes

- [ ] README: positioning, exact boundaries, shortest integration flow, switches, minimal example, and detailed-doc links.
- [ ] Usage guide: Model/ViewModel/Widgets/QML/EventIds/messages/Policy/Bootstrap; examples use the same `RegisterHandler(s)` queue dispatch for BaseModel and BaseViewModel, never obsolete direct data-entry overrides.
- [ ] Present `user/logging` and `user/logList` only as logging-extension contracts.
- [ ] Architecture guide: dependencies, class relationships, message flow, queues, threads, lifecycle, extension admission and test boundaries.
- [ ] State Modbus is absent and logging is optional; scan docs against actual targets/paths/switches.
- [ ] Do not commit unless separately authorized.

### Task 4: Full verification and release consistency

**Files:**
- Modify: `docs/todo.md` with exact evidence
- Modify generated release manifest/archive only if repository workflow requires it

- [ ] Matrix A: LoggingCore OFF, LoggingUi OFF; no logging target built/linked.
- [ ] Matrix B: LoggingCore ON, LoggingUi OFF; LoggingCore links only MediatorCore/Qt Core, no Widgets/SQL.
- [ ] Matrix C: LoggingCore OFF, LoggingUi ON; effective Core activation and UI tests pass.
- [ ] Matrix D: QML ON, LoggingUi OFF; QML tests pass and no Widgets logging View is copied/linked.
- [ ] Inspect link interfaces: Core -> Qt Core; Runtime -> Core/Qt Core; LoggingCore -> Core/Qt Core; LoggingUi -> LoggingCore/Binding/Widgets/SQL.
- [ ] Scan tracked active source/CMake/templates/skills for `LogEntry`, `Logger`, `Logger::instance`, and `LOG_(DEBUG|INFO|WARN|ERROR|FATAL)`; exclude build/IDE/archive/history paths and confirm only optional logging occurrences remain.
- [ ] Scan active build files for Modbus references; expected zero.
- [ ] Record exact commands/results/failures/risks in `docs/todo.md`, run `git diff --check`, and inspect scoped diff.
- [ ] Do not commit unless separately authorized.
