# 雪间 · SnowPause

一个给 Windows 用的桌面番茄钟。专注时，雪落在窗口上沿。休息时，积雪慢慢融化，你可以拖动雪球堆一位小伙伴，或者在雪地里写字，留下一张贺卡。

**[下载 Windows x64 最新版](https://github.com/conanxin/SnowPause/releases/latest)**　·　[构建说明](source/BUILD.md)　·　[反馈问题](https://github.com/conanxin/SnowPause/issues)　·　[MIT](LICENSE)

<p>
<img src="docs/timer.png" width="390" alt="雪间主面板，雪夜木屋、25 分钟计时器与专注按钮">
<img src="docs/settings.png" width="390" alt="桌面雪景，展示四种雪、三档对比度与四种显示范围">
</p>

## 在桌面上堆一位雪人

打开「堆雪人」，选两层或三层、挑一个造型，点「放下第一颗雪球」。从面板旁边的雪球开始，按住鼠标左右滚动，或直接点击加一层。堆好后，单击打招呼，拖动换位置，右键可以换装、缩放和推倒。位置、大小与装扮会自动保留。

<p>
<img src="docs/snowman.png" width="380" alt="雪人面板里的三套装扮、身形、缩放和穿透设置">
</p>

默认每次保留一位。若遮住了工作区，打开「雪人也穿透鼠标」，此时仍能从面板操作。推倒会移除这位雪人。桌面雪花始终允许鼠标穿透。

## 窗沿上的雪

- 风向和风力会变化。近处的细雪和粉雪有旋转的六枝结晶，远处的雪粒更小更淡。雪量由疏到密，鼠标会带动附近的粒子。
- 每个窗沿独立记录雪面起伏。慢慢移动窗口，雪跟着走。快速拖动，部分积雪会抖落。把鼠标沿着窗沿的雪快速划过，可以扫开一条缺口。
- 专注进度决定基础雪厚，实际飘落的雪粒对落点附近增厚。休息时停雪、融化。浏览器版只提供基本天气预览，桌面互动需运行 Windows 版。

<img src="docs/banks.png" width="700" alt="实机同一窗口从初雪、积雪到快拖抖落和鼠标扫雪后的五个时刻">

[与原版 Snow Focus 的功能对照及尚待补齐的部分](docs/COMPARISON.md)

## 第一次使用

1. 在 [Releases](https://github.com/conanxin/SnowPause/releases/latest) 的 Assets 里下载文件名以 `SnowPause_Windows_x64_` 开头的 ZIP，完整解压。
2. 双击 `SnowPause.exe`。请将同目录下的 `SnowPause.html` 和 `WebView2Loader.dll` 一起保留。
3. 点击右下角的「试玩 15 秒」。15 秒后进入 30 秒休息，试玩不会计入当天统计。
4. 想看窗沿上的积雪，可以先把一个工作窗口从最大化还原，给上沿留一点空间。

支持 Windows x64，使用 Microsoft Edge [WebView2 Runtime](https://developer.microsoft.com/microsoft-edge/webview2/)。已在 Windows 10 22H2 主屏、100% 缩放下实测。其他 DPI、Windows 11 和独占全屏游戏仍待更多设备验证。直接打开 HTML 可在浏览器中预览，系统托盘与跨窗口飘雪需要运行 Windows 程序。

## 让雪在白底上看得见

在「桌面雪景」中选择**轻柔、清晰、醒目**。白底网页和文档适合「醒目」，深色桌面可以试试「轻柔」。雪花用冰蓝色边缘和明亮的内芯同时适配两种背景，程序无需截屏或读取网页内容。

<img src="docs/contrast.png" width="788" alt="同一雪层覆盖纯白和深蓝色两种背景的实际效果">

| 选择 | 雪落在哪里 |
| --- | --- |
| 智能避让 | 避开普通窗口的内容区，在窗沿积雪。主工作窗口最大化时只在两侧和底部下雪，把中央留给正文。 |
| 仅底边 | 屏幕工作区下方，适合希望减少动效时使用。 |
| 全屏飘雪 | 覆盖主屏工作区，可穿透鼠标点击、拖动和滚轮。 |
| 关闭雪景 | 继续计时和提醒，停止桌面绘制。 |

当其他前台应用占满整个主屏（如全屏放映）时，以上雪层自动隐藏。最大化与全屏是两个不同状态。

## 日常使用

- 选择 25 或 50 分钟，也可以自定义专注、短休和每四轮的长休时长。
- 拖动顶部插画移动面板。减号收进托盘，左键恢复，右键开始、暂停、继续或隐藏雪景。再次运行程序可以唤回已有实例。
- 细雪、粉雪、霰粒、风雪各有不同速度和轨迹。落雪、壁炉、松林风声三条环境音可叠加。
- 空闲或休息时，打开「雪地写字」，画完后生成并保存 PNG。退出前请先保存笔迹。
- 无需账号。设置、当日统计和雪人配置保存在本机目录 `%LOCALAPPDATA%\SnowPause`，默认不设置开机自启。

## 开发

[Win32 宿主](source/native/app.c) 负责透明窗口、托盘和会话事件。[渲染器](source/native/weather.h) 使用预乘 BGRA 像素。最大化时只绘制两条窄边和一条底边。计时、音频和手写界面由 [React](source/prototype/src) 与本地 WebView2 实现。

安装 Node.js 22.12+、Zig 0.14.1 后，从项目根目录构建。

```powershell
cd source
.\build.ps1
```

Linux 或 WSL 可运行 `bash source/build.sh`。输出目录为 `source/out`。更多测试命令见 [BUILD.md](source/BUILD.md)。

## English

SnowPause is a Windows x64 Pomodoro timer with click-through snowfall. Snow builds on window ledges as you focus and melts during breaks. Build a snowman, dress it, drag it around or sweep snow from a window ledge. The default mode keeps the middle of a maximized document clear. The interface is in Simplified Chinese. Download the Windows ZIP from [Releases](https://github.com/conanxin/SnowPause/releases/latest), extract it and open `SnowPause.exe`. The app uses WebView2 and stores settings locally.

## 致谢

创意灵感来自 Esther 不二的 [Snow Focus](https://github.com/esthersjw/snow-focus)。雪间是独立实现的 Windows 项目。项目使用 [MIT 许可证](LICENSE)，第三方组件说明见 [licenses](licenses)。
