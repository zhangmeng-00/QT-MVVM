# 运行正弦波示例

从 Widgets 开始。点击「启动」，状态变为 `running`，约一秒后能看到一个完整的正弦周期。点击「暂停」，状态变为 `paused`，曲线停在当前点。把「显示缓冲点数」调到 10，图表立即保留最新 10 点。点击「继续」，点列从暂停处向前滚动。点击「停止」保留最后一帧，再启动时从 0 秒开始。

## 构建和启动

在仓库根目录打开 PowerShell。需要 CMake、Visual Studio 2019 的 x64 C++ 工具链和 Qt 5.15.2 MSVC x64，Qt 安装中包含 Charts、Qt Quick Controls 2 和 QML Charts 插件。

```powershell
$qt = 'C:/Qt/5.15.2/msvc2019_64'
$env:Path = "$qt/bin;$env:Path"
cmake -S . -B build/sine -G "Visual Studio 16 2019" -A x64 "-DCMAKE_PREFIX_PATH=$qt" -DMEDIATOR_ENABLE_QML=ON
cmake --build build/sine --config Debug --target SinewaveDemo SinewaveQmlDemo SinewaveDualDemo
./build/sine/demo/sinewave/Debug/SinewaveDemo.exe
```

| 同一构建目录中的程序 | 打开后可以做什么 |
| --- | --- |
| `SinewaveDemo.exe` | 用 Widgets 按钮启动、暂停、继续或停止采样，在右侧调节信号与缓冲。 |
| `SinewaveQmlDemo.exe` | 在独立 QML 窗口中完成相同操作。[窗口壳](sinewave/qml/Main.qml) 加载[通用页面](sinewave/qml/SineView.qml)。 |
| `SinewaveDualDemo.exe` | 同时打开 Widgets 和 QML。可并排摆放两窗，在一侧启动，在另一侧暂停或调整缓冲。关闭两窗退出。 |

`sensordemo/` 保留历史局部源码，缺少完整头文件和 CMake 目标。本仓库可运行的应用入口均在 [sinewave](sinewave)。

## 从一次点击追到曲线

1. Widgets 的 `clicked` 或 QML 的 `onClicked` 传入 `SineViewEventIds::StartButton`。[Widgets View](sinewave/SineView.cpp) · [QML View](sinewave/qml/SineView.qml)
2. `SineViewModel::onClicked` 将事件翻译成 `SineTags::Start`，通过 Mediator 发送布尔命令。查看[应用 Tag 契约](sinewave/app/Tags.h)和 [ViewModel](sinewave/SineViewModel.cpp)。
3. `SineModel::handleStartCommand` 启动定时器并发布 `running`。每 50 ms 计算一个点，发布含 `t`（秒）和 `y`（幅值）的消息。初始信号为 1 Hz、幅值 1、相位 0°。调整频率会改变信号；采样率固定为 20 Hz，高频设置可能出现混叠。[Model](sinewave/SineModel.cpp)
4. ViewModel 的 `handlePoint` 保留最近 N 点并发出 `pointsChanged`。两个 View 读取同一属性刷新折线，X 轴跟踪最近 2 秒。N 的范围为 10～500，默认 100。缩短容量立即裁剪，调大后随新样本填充。状态经 `status` 属性绑定显示。

## 从空目录生成

在仓库根目录运行以下命令，目标路径应为新的目录。生成目录中自带示例应用契约 `demo/sinewave/app/Tags.h`。

```powershell
$script = 'dist/mvvm-skills-pack/skills/core/create-mvvm-project/scripts/create_project.py'
python $script --name WaveWidgets --target ../WaveWidgets --include-demo
python $script --name WaveQml --target ../WaveQml --include-demo --qml
foreach ($project in '../WaveWidgets', '../WaveQml') {
    cmake -S $project -B "$project/build" -G "Visual Studio 16 2019" -A x64 "-DCMAKE_PREFIX_PATH=$qt"
    cmake --build "$project/build" --config Debug --target SinewaveDemo
}
& '../WaveQml/build/demo/sinewave/Debug/SinewaveDemo.exe'
```

两个生成工程均使用 `SinewaveDemo` 目标。替换最后一行中的工程目录即可运行 Widgets 版。
