---
name: write-qml-style
description: "Use when writing or improving QML styling for Qt Quick Views from a reference image, screenshot, UI style brief, ui-ux-pro-max, or design-taste-frontend output: Material/Universal themes, Palette, custom control styles, and style file organization; 用于 Qt Quick/QML View 的主题化与样式编写。"
---

# Write QML Style

## 职责

为 Qt Quick/QML View 编写或优化 QML 主题与样式。只负责视觉呈现，不负责 View 结构、ViewModel、Model 或业务逻辑。QML 路径不使用 QSS，使用 Material/Universal 主题、Palette 系统和自定义控件样式。

## 触发场景

- 用户提供参考图、截图或风格描述，希望提取视觉风格并生成 QML 主题配置。
- 用户要求优化现有 Qt Quick/QML UI 的观感，或统一控件样式。
- `write-qml-view` 已预留样式接口（如 Theme 引用、style 属性），需要填充实际样式。
- 需要为 QML 应用实现明暗主题切换（theme switcher）。
- `ui-ux-pro-max`、`design-taste-frontend` 给出视觉方向，需要将方向落成 QML 主题。

## 输入契约

编写前应明确：
- View 名与涉及的 QML 文件清单。
- 控件清单，例如 `Button`、`TextField`、`ComboBox`、`ListView`、`Dialog`、`ToolBar`。
- 参考图片、截图或风格描述。
- 明暗主题偏好：仅 Light、仅 Dark，还是同时需要并可切换。
- 品牌色、字号、控件密度和圆角偏好。
- 样式保存路径，例如 `qml/styles/`。
- 是全局应用主题，还是只影响某个 View 的局部样式。

## 样式机制（QML 特有，区别于 QSS）

QML 不使用 QSS 选择器与样式表字符串，而是通过主题附加属性、Palette 和组件化封装表达样式：

- **Material 主题（最常用）**：QtQuick.Controls 2 的 attached property，在顶层容器设置后作用于整个子树：

  ```qml
  import QtQuick.Controls 2.15
  import QtQuick.Controls.Material 2.15

  ApplicationWindow {
      Material.theme: Material.Dark
      Material.accent: "#2f6fed"
      Material.primary: "#20242a"
  }
  ```

- **Universal 主题**：风格类似 Fluent，使用 `Universal.theme` 与 `Universal.accent`：

  ```qml
  import QtQuick.Controls.Universal 2.15

  ApplicationWindow {
      Universal.theme: Universal.Light
      Universal.accent: "#2f6fed"
  }
  ```

- **Palette 系统**：QtQuick.Controls 2 提供 `palette` attached property（`palette.window`、`palette.text`、`palette.highlight` 等），同时推荐用自定义 `QtObject` 单例集中管理全部颜色与尺寸变量。
- **自定义控件样式**：通过子类化并重定义 `background` / `contentItem`，或把样式封装成 `Component` 复用，而不是写样式表字符串。
- **样式文件组织**：`qml/styles/` 目录按主题分文件（如 `Theme.qml`、`DarkTheme.qml`），顶层 View 通过属性引用。

## 规则

- 优先使用 Material 主题 + Palette 单例；需要 Fluent 风格时使用 Universal。
- 不用样式表达业务状态；业务状态由 ViewModel 暴露属性驱动 View 更新。
- 不通过 Model/ViewModel 加载样式或触发主题切换。
- 控件样式可继承、可覆盖：默认控件沿用主题，个别控件在本地覆盖 `background` / `contentItem`。
- 明暗主题切换通过顶层属性传播：在顶层设置 `Material.theme`，子控件自动跟随。
- 颜色、字号、间距、圆角统一走单例常量，不散落硬编码在控件上。
- 样式不得定义 EventIds 或业务事件行为：事件标识与事件处理归 QML View / C++ ViewModel（EventIds 单例契约 + BaseViewModel 虚方法），主题样式层不参与。

## 输出契约

必须输出：
- 样式文件内容：`Theme.qml` 单例 + 需要自定义的控件样式。
- 推荐保存路径，例如 `qml/styles/`，含 `qmldir` 单例注册方式。
- Material 主题配置（`Material.theme` / `Material.accent` / `Material.primary`），或 Universal 对应项。
- 覆盖的控件与状态清单（normal、hover/pressed、disabled 等）。
- 参考图中无法用 QML 样式直接实现的效果，说明替代方案（如图片纹理需由资源/代码支持）。

## 推荐模式

先建立主题单例 `qml/styles/Theme.qml`：

```qml
// 主题单例：集中管理颜色与尺寸，View 通过 Theme.xxx 引用
pragma Singleton
import QtQuick 2.15

QtObject {
    property color background: "#f5f7fb"   // 窗口背景
    property color primary: "#3578f6"      // 品牌主色（Material.primary 只能在
                                           // Control 作用域读取，单例中硬编码品牌色）
    property color accent: "#2f6fed"       // 强调色
    property color textColor: "#20242a"    // 正文色
    property color disabledText: "#9aa0aa" // 禁用文字色
    property int baseSize: 13              // 基准字号
    property int controlRadius: 4          // 控件圆角
    property int controlSpacing: 8         // 控件间距
}
```

在 `qml/styles/qmldir` 中注册为单例：

```text
singleton Theme 1.0 Theme.qml
```

View 中引用单例颜色：

```qml
import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Controls.Material 2.15

Rectangle {
    color: Theme.background

    Text {
        text: "Title"
        color: Theme.textColor
        font.pixelSize: Theme.baseSize
    }

    Button {
        text: "OK"
        Material.accent: Theme.accent
        radius: Theme.controlRadius
    }
}
```

明暗主题切换（顶层传播，业务开关由 ViewModel 暴露属性驱动）：

```qml
import QtQuick.Controls 2.15
import QtQuick.Controls.Material 2.15

ApplicationWindow {
    Material.theme: appViewModel.darkMode ? Material.Dark : Material.Light
    Material.accent: Theme.accent
    // 子控件无需逐个配置，自动跟随顶层主题
}
```

说明：`Material` / `Universal` 是 attached property，仅在 Control 及其实例作用域内生效，普通 `QtObject` 单例中不能读取 `Material.primary`。颜色统一放 Theme 单例，需要跟随主题变化的控件在本地重新绑定 `Material.xxx`。

## 不负责

- 不创建 View 控件结构（由 `write-qml-view` 负责）。
- 不创建 ViewModel 或 Model。
- 不写业务逻辑。
- 不用样式替代状态机或业务状态。
- 不强行复刻 QML 样式无法实现的图片效果。

## 自查清单

- [ ] 是否限定样式范围（全局主题 or 单 View 局部样式）。
- [ ] 是否列出需要设置样式的控件与交互状态。
- [ ] 是否避免业务逻辑进入样式，状态是否由 ViewModel 属性驱动。
- [ ] 是否说明保存路径、`qmldir` 注册与 View 引用方式。
- [ ] 是否区分 QML 可实现效果和需要代码支持的效果。
- [ ] 颜色、字号、间距是否统一走单例常量，无散落硬编码。
