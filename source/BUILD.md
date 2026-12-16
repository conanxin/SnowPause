# 雪间的构建与测试

应用由一个本地 HTML 和一个 Win32 宿主组成。已编译的文件在上一级目录。无需编译即可使用。前端使用 React、Vite 和 Phosphor。图像已内置，音轨由 Web Audio 实时合成。系统层用 Win32 C、WebView2 SDK 和 GDI。native/EventToken.h 是用于交叉编译的单字段结构体声明。编译目标为 x86_64-windows-gnu。

## 重新构建

从 source 目录运行。前置工具为 Node.js 22.12 以上及 Zig 0.14.1。PowerShell 脚本从 NuGet 取 Microsoft.Web.WebView2 1.0.2903.40，然后把三项产物放在 source/out 文件夹。

```powershell
.\build.ps1
```

也可以在 Linux 或 WSL 中，用下列命令交叉编译。需要 zig、curl、unzip 和 Node.js。

```bash
bash build.sh
```

## 复现测试

```bash
node --test prototype/tests/clock.test.mjs
cc -std=c11 -O2 native/weather_test.c -lm -o weather_test
./weather_test
(cd qa && npm ci)
node qa/embedded.mjs
```

最后一条读取构建过程中生成的 source/SnowPause.html，用 jsdom 加本地 Canvas 模拟 WebView 消息、笔迹与生成 PNG，输出 qa/test-postcard.png。模拟不包含真实的 Win32 窗口或 WebView2 Runtime。

## 关键文件

- native/app.c 管理托盘、隐藏和恢复、会话事件、窗口矩形、WebView2 消息和图层合成。
- native/weather.h 提供与平台解耦的像素绘制、遮挡测试和雪层形状。
- prototype/src/clock.js 提供计时状态、休息和轮次。
- prototype/src/Write.jsx 提供深度图、笔迹回放、贺卡编码和导出。
- prototype/src/snow.jsx 仅渲染插画中的雪和浏览器预览。
- pack.mjs 将 Vite 构建结果打包成离线单文件。

- native/buddy.h 管理雪人的独立窗口、鼠标操作、本地布局保存及全屏隐藏。native/sculpt.h 提供程序绘制的雪人造型。
- native/weather_test.c 还覆盖了落点沉积、窗口移动、扫雪、暂停和两种身形的像素测试。请使用 64 位环境构建。

## 0.4.0 新增测试

- `weather_test.c` 在一次更新中穿过两条窗沿，验证首个可见落点、遮挡和暂停。另有固定步长下的重力、风吹雪量转移及表情、围巾的像素回归测试。
- `prototype/src/winter.js` 用累计完成数与已开礼物数计算收藏。计时测试覆盖试玩、重复打开和收集第二套。
- `qa/embedded.mjs` 测试切换雪人和群体收起、拆礼物、附邮票生成 PNG，逐像素核对返回编辑后的画布。
- 实机可用两扇错开的窗口，让下方窗沿露在上方窗口底部以下。点「试玩 15 秒」，积雪明显后把上窗快速横移，观察下方雪层。再用 1 分钟正式专注测试发放礼物。试玩不发正式礼物。
