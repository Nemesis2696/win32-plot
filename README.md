# win32-plot

Windows 原生窗口画板，C++、Win32 API、GDI。不使用 MFC、Qt 等框架。

可画线段和矩形。工具栏按钮可切换当前工具。拖拽时显示预览，窗口可缩放。按下后在客户区外松开也能结束绘制。用双缓冲减轻闪烁。

## 编译运行

在本目录用 MinGW：

```text
g++ -Wfatal-errors plot.cpp -o plot.exe -mwindows -municode -lmsimg32
.\plot.exe
```

入口是 `wWinMain`，需要 `-municode`。运行时从当前目录读取 `icons\` 下的位图，请在仓库根目录启动。

## 图标

工具栏图标来自 [Lucide](https://lucide.dev/)，ISC License。说明见 `icons/ATTRIBUTION.txt`。
