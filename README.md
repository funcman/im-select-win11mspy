im-select-win11mspy
---
适用于Windows11的微软拼音的输入法中英文状态切换器，修改自项目[elsejj/im-select](https://github.com/elsejj/im-select)。

## 简介

**Visual Studio Code** 的常用扩展 **vscodevim** 可以让 VS Code 获得 Vim 的编辑体验。
但对中文用户来说有一个常见痛点：按 ESC 进入 NORMAL 模式后，输入法可能仍停留在中文状态，导致后续 Vim 指令输入不顺畅（例如被微软拼音拦截）。

vscodevim 本身提供了输入法切换机制，但需要配合外部切换程序才能真正生效。
本项目就是为这一场景设计的 Windows 输入法切换工具，主要面向中文用户。

***仅在Windows 11 Pro 25H2上测试使用，但不代表Windows的其他版本不适用，请自行测试使用。***

## 工作机制

1. 在 Vim INSERT 模式下按 ESC 返回 NORMAL 模式时，vscodevim 会调用本程序：
	- 先读取并暂存切换前的输入法状态。
	- 再将输入法切换为 NORMAL 模式所需状态。

2. 在 Vim NORMAL 模式下按 i、a 等命令进入 INSERT 模式时，vscodevim 会再次调用本程序：
	- 将先前暂存的输入法状态传回。
	- 由本程序恢复到对应的中英文状态。

## 构建

### CMake

```shell
md build
cd build
cmake ..
cmake --build . --config Release
```

### XMake

```shell
xmake f -m release
xmake
xmake run im-select-win11mspy
```
## 使用

在vscode的settings.json里添加如下配置：
```json
    "vim.autoSwitchInputMethod.enable": true,
    "vim.autoSwitchInputMethod.defaultIM": "NON-ZH",
    "vim.autoSwitchInputMethod.obtainIMCmd": "C:\\im-select-win11mspy.exe",
    "vim.autoSwitchInputMethod.switchIMCmd": "C:\\im-select-win11mspy.exe {im}"
```
当然这是我的配置，你可以根据你的实际情况（程序放置位置等）修改使用。
