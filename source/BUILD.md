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

## 0.5.0 新增测试

上面的命令同时覆盖下列项目。

- `native/weather_test.c` 检查五种雪、动态风力和雪量的首尾、暂停、切换至仅底边时清理飞雪、眨眼与视线、灯光、脚印及八对上限。
- `prototype/tests/clock.test.mjs` 验证带日期的旧记录、重复通知、跨年与闰年二月天数、周一排首列和每日雪景的日期种子。
- `qa/embedded.mjs` 推进动画帧并检查五张雪景预览都有可见像素。另测冬景消息、试玩不入账、按月切换、正式完成后生成 1440 × 540 PNG 和有效下载链接。
- 实机运行时，在纯色测试窗口上选「全屏飘雪」，播放一次 15 秒试玩。分别在开场、中后段、结束前及休息期比较同一区域。点击木屋及雪层下方的控件，确认点击能到达。再用 1 分钟自定义专注检查日历、脚印和重启恢复。

冬景设置页使用已提交的两张预览图。修改 `native/village.h` 后，可在 Linux / WSL 的 source 目录使用 C 编译器与 ImageMagick 更新预览，再按上文重新构建应用。

```bash
cc -std=c11 -O2 qa/village_preview.c -lm -o /tmp/snowpause-village
for i in 0 1; do
  /tmp/snowpause-village "$i" | convert -size 704x352 -depth 8 rgba:- -strip "prototype/src/cabin$i.png"
done
```

## v0.6.0 新增测试

- 计时测试增加自动光线的时段边界、手动覆盖和默认值。界面测试为本地文件模拟一份独立存储，验证显示器、光线、散步开关及其持久化。
- 原生测试增加坡面雪量转移的对称性和总量、暂停、缩放时的轮廓插值、窗沿两端掉雪、遮挡和昼夜绘图。
- `qa/monitors_test.c` 用模拟的显示器列表和前台窗口驱动实际的 Win32 图层。它验证主屏、跟随、两屏同时绘制、负坐标、缩放、底边裁切、单屏全屏隐藏与断开副屏。不会修改显示器设置。程序会短暂显示透明测试层，请在交互式 Windows 桌面运行。

在 source 下先完成上面的常规构建，然后使用 Zig 生成独立测试程序。在 Windows PowerShell 中运行下列命令。

```powershell
zig cc -target x86_64-windows-gnu -O1 -Wall -Wno-unknown-pragmas -luuid -Inative -Isdk/build/native/include qa/monitors_test.c -luser32 -lshell32 -lole32 -lgdi32 -ldwmapi -lshlwapi -lwtsapi32 -s -o out/monitors_test.exe
.\out\monitors_test.exe
```

实机可把两位雪人隔开一个身位，再勾选「空闲和休息时，雪人会散步」。留出活动空间，观察一轮往返，下一轮开始时点「试玩 15 秒」。雪人应回到原位，专注期间不自动走动。单屏下三个屏幕选项都应只显示一个雪层。

## v0.7.0 雪人乐园

在 source 目录运行。以下原生测试只需 C11 和数学库。

```bash
cc -std=c11 -O2 native/play_test.c -lm -o /tmp/snowpause-play
/tmp/snowpause-play
```

- `native/play.h` 的时钟与 Win32 定时器分离。测试覆盖六球接力、落地判定、连续按键、漏帧、助推的帧率独立性、换向时的球心和转角、半径与地面接触。
- `native/grove.h` 与 `native/sculpt.h` 合成桌面图像。五种宽度各测试三处地点、三种活动和操作前后两种状态，共 90 帧，检查边界与预乘透明度。可加 `-fsanitize=address,undefined` 复测。
- `native/outing.h` 控制实际桌面窗口、参与者选择和结束恢复。`prototype/src/Playground.jsx` 管理操作面板。上述 `node qa/embedded.mjs` 也会检查切换活动、按键状态、成绩、重玩及常驻森林选项。
- 在 Windows 上用两位雪人开始活动，检查每次点击的响应，再直接更换场景，最后结束，确认两人原位恢复。收起全部雪人后手动开玩应临时邀请两位伙伴。将普通窗口放在雪场下方，直接点击火堆或雪球所在位置，下层窗口应收到点击。

当前源码包含十五张 WebP 预览图。修改渲染器后可用 Linux 或 WSL 的 ImageMagick 重绘，再重新构建前端。

```bash
cc -std=c11 -O2 qa/park_preview.c -lm -o /tmp/snowpause-park
for place in 0 1 2; do
  for activity in 1 2 3 4 5; do
    mode=$activity
    case "$activity" in
      1) t=1.09 ;;
      2) t=9.8 ;;
      3) t=4.35 ;;
      4) t=6.38 ;;
      5) mode=4; t=18.5 ;;
    esac
    /tmp/snowpause-park "$place" "$mode" "$t" | convert -size 720x260 -depth 8 rgba:- -quality 85 -strip "prototype/src/park$place$activity.webp"
  done
done
```

## v0.8.0 森林漫游

沿用上面的构建及测试命令。预览生成器的第四个可选参数为光线，1、2、3 代表白天、晨昏和夜晚。模式 0 绘制常驻森林，模式 4 在给定秒数绘制漫游。预览图编号 5 对应漫游 18.5 秒的捡柴阶段。

- `native/trail.h` 计算漫游时间、接球和柴火余量，向原有打雪仗、围炉动画传入局部时钟。操作带上当前阶段号，延迟到达的点击不能误用到下一阶段。
- `native/wildlife.h` 负责动物姿态、跳跃、云、星光、冰面波纹和极光。常驻森林的低频定时器仅在可见且空闲或休息时启用。
- `native/play_test.c` 覆盖不操作走完全程、提前接受邀请、两球、捡柴上限、用完余柴、重复操作及过期点击。原有 90 帧加上 5 种宽度 × 3 个场景 × 10 个漫游时点，共检查 240 帧。面板模拟见 `qa/embedded.mjs`。
- `qa/monitors_test.c` 还检查了在副屏发起时按雪人中心距离选伴、活动切换后保持同屏、自动出发与取消、进入专注和暂停时停用动画、离开全屏后恢复。
- 实机复测时可堆三位不同造型的雪人，让第三位靠近第一位。选择第一位开始漫游，观察同伴选择、切景、点击穿透和三位归位。再单独打开自动漫游，在待机时等约 30 秒，开始计时应立即收起。用普通全屏窗口检查避让。

## v0.9.0 到点提醒与冬日村庄

沿用前面的构建命令和测试程序。修改铃声不需要额外安装音频库。Windows 端在进程内合成三音 PCM，运行时加载系统 WinMM。普通浏览器预览使用原来的 Web Audio 轻铃。

- 在 `prototype/src/clock.js` 计算到期前的毫秒数。开始、暂停、继续和进入休息时，`App.jsx` 把剩余时间和下一条提醒交给 `native/reminder.h`。Win32 定时器和页面完成信号共用一次触发标志。统计、收藏与自动开始下一轮仍由前端管理。
- `qa/monitors_test.c` 的提醒测试不发声，覆盖独立到期、取消、长休息、重复消息、全关、全屏延迟和窗口不抢焦点。按上面的 Windows 编译和执行命令测试。
- 实机可在「声音与提醒」点「测试提醒」，再自定专注与短休各 1 分钟，开始后收至托盘。检查两次不同提示、打开按钮和计数。关闭轻铃再做一次 15 秒试玩，检查画面提醒。手动结束不应触发到点提示。
- `native/hamlet.h` 绘制四座小屋与住户。`native/neighbors.h` 在完成漫游时记录两位常驻雪人的共同次数。`native/play_test.c` 增加 45 帧村庄渲染检查。原有 15 张预览图之外新增 5 张，重绘时把上面的地点循环改为 `for place in 0 1 2 3; do`。可用 `/tmp/snowpause-park 3 0 10 1` 输出白天村庄的 RGBA 数据。

## v0.10.0 休息快捷操作与村庄冰灯

- `prototype/src/clock.js` 的 `extraRest` 区分正在休息与已结束的休息，保留原融雪进度。只有自然完成的休息才可以从提醒卡重新开始。计时单测和 `qa/embedded.mjs` 分别验证计时状态和面板消息。
- `native/reminder.h` 中的 `actionsFor` 供按钮绘制与点击判断共同使用。桌面消息仍由主面板执行计时变更。Windows 集成测试增加卡片命中、补响取消、试灯结束、专注互斥和漫游跨越休息结束的情形。
- `native/hamlet.h` 根据当天轮数绘制冰灯、流星和极光。沿用前文的构建与测试命令。渲染测试在五个尺寸、三种光线、三个时点及零至八盏灯下检查 405 帧村庄图像。预览工具增加第五个参数表示轮数。

```bash
cc -std=c11 -O2 qa/park_preview.c -lm -o /tmp/snowpause-park
/tmp/snowpause-park 3 0 5.05 3 8 | convert -size 720x260 -depth 8 rgba:- village.png
```

实机复测可先试灯，再选“等我确认”，打开轻铃和补响，运行 1 分钟专注与 1 分钟休息。收进托盘后分别观察两张卡片和补响。另一轮用试玩测试两分钟加时、再休息、漫游、回到主面板和试玩不入账。

## v0.11.0 一周灯火

- `prototype/src/history.js` 按本机日历日期定位周一，使用当地中午推进日期，避免夏令时切换时丢失一天。图表读取原有每日汇总，周报和示例都不回写历史。用 `TZ=America/New_York node --test prototype/tests/clock.test.mjs` 可复测跨夏令时。
- `prototype/src/weekCard.js` 把周统计与本机渲染的村庄图层合成到 1440 × 1080 画布。`qa/embedded.mjs` 模拟日历操作，会在 qa 目录生成 test-week.png 和 test-week-sample.png，用于检查实际导出尺寸和图文布局。
- `native/outing.h` 接收一到七个数值为 1 至 8 的灯数，不需要具体日期、统计或图像。单日回放与整周回放共用计时器和鼠标穿透窗口，切换日期或停止回放会恢复原场景。Windows 集成测试覆盖时间边界、锁屏、专注、主动取消与玩雪切换。
- 图层已放入源码。修改村庄后，使用以下命令生成三层透明的 WebP，再按上面的步骤构建应用。

```bash
cc -std=c11 -O2 qa/week_art.c -lm -o /tmp/snowpause-week
/tmp/snowpause-week | convert -size 1080x1170 -depth 8 rgba:- -quality 94 -strip prototype/src/week-art.webp
```

## v0.12.0 村庄成长

- 前端从已有日历和收藏推导成长进度。测试包含两份历史的重叠、无效日期、跨日与五个解锁节点。嵌入页测试检查预览不入账，常驻只展示已解锁的景物。
- Windows 场景接收 0 到 5 的阶段编号。15 秒临时预览沿用现有绘制时钟，每 5 秒切换一次光线。时间到、停止、专注、锁屏或切换活动时撤销临时状态。日历回放使用原始村庄。
- 修改村庄绘图后，在 source 目录使用以下命令重新生成成长页的六张预览，再构建面板。最后一个参数是成长阶段，省略时为 0。

```bash
cc -std=c11 -O3 qa/park_preview.c -lm -o /tmp/park
for i in 0 1 2 3 4 5; do
  /tmp/park 3 0 13 3 0 "$i" | convert -size 720x260 -depth 8 rgba:- -quality 91 -strip "prototype/src/grow$i.webp"
done
```

## v0.13.0 雪人生活

- `native/household.h` 读写本机档案和相约次数。既有的 Walks 与新增的 Visits 分开保存，在雪人生活中合计。两位雪人只有正常走完 12 秒才计一次。
- `native/invitations.h` 处理邀请和作息，复用村庄窗口与动画计时器。`native/social.h` 由桌面和示例绘图共用。自动相约默认关闭，专注、锁屏、全屏或活动冲突时让出桌面。
- 运行上文列出的前端、原生绘图和 Windows 窗口测试。Windows 测试使用临时文件，覆盖旧记录、中文名字、取消和正常结算、跨午夜作息、移除雪人和恢复常驻场景。还会模拟系统睡眠、测试活动间隔，确认相约两位雪人在切换到森林时把桌面位置交还。
- 从 source 目录运行以下命令重新生成场景示例。前三个参数依次选择活动、光线和起始秒数，单帧输出为 RGBA。第四个参数大于 1 时按每秒 30 帧输出 BGRA 视频帧。

```bash
cc -std=c11 -O3 qa/life_preview.c -lm -o /tmp/life
for q in "1 1 7.5" "2 2 7.47" "3 3 6.2"; do
  set -- $q
  /tmp/life "$@" | convert -size 1440x520 -depth 8 rgba:- -resize 720x260 -quality 90 -strip "prototype/src/visit$1.webp"
done
```

## v0.14.0 雪人记忆与村庄日记

- 原生层在两位真实居民完成相约或森林漫游后调用 `rememberPair`。每次向 `VillageDiary.log` 追加一条 UTF-8 记录。每行按竖线分隔，依次为版本 v1、本地完成日期、时间、活动编号、自动标记、累计同行次数，以及双方各自的位置与代次、姓名和性格。日期沿用专注日历的本地键。推倒时在 Village.ini 的 Generation 节更新代次。
- `prototype/src/diary.js` 根据双方身份及累计次数去重。礼物和信件由同一份记录生成，不另计友谊。首次记录、累计第 5 次和每 7 次的信按每对每天最多一封处理。试读页与正常记录隔离。
- 沿用前面的 Node、嵌入式面板和 Win32 测试命令。窗口测试创建临时文件，验证旧友谊、改名、重堆、取消、自动相约、双人漫游、损坏行及分批读取。手动验证时先交换一次礼物，再打开日记、礼物和来信，重启后对照人数、件数与已读状态。

## v0.15.0 村庄四季与节日

- 日历沿用专注日历的本地日期。春、夏、秋、冬分别从 3、6、9、12 月开始。春节优先使用[香港天文台年历](https://www.hko.gov.hk/en/gts/time/conversion.htm)核对的 2025–2040 年正月初一，其他年份尝试系统 Intl 农历。没有相应历法时不猜测日期。2 月 29 日生日在平年的 2 月 28 日庆祝。
- 面板发送 season 和两个数字（季节、节日）更新常驻场景。sight 只覆盖 15 秒的预览，复用 tour 计时器和已解锁等级。季节编号依次为冬、春、夏、秋（0–3），节日编号依次为平日、圣诞、元旦、春节、生日（0–4）。日历回放沿用原有雪景。
- 生日与节日记录保存在本机 WebView2 的 sp-birthdays 和 sp-celebrations 中，以年份、节日和居民身份去重。重新堆雪人会换身份。生日同日遇节日分别收礼，公共节日优先装饰村景。预览不发礼物，日记只在显示时合并庆祝和同行记录，不改变友情次数或专注时长。
- 除前文测试外，在 source 目录执行以下命令生成八张示意图，再构建面板。图片展示完整村庄，桌面展示实际进度。最后一个参数大于 1 时按每秒 30 帧输出 BGRA。

```bash
cc -O3 -std=c11 qa/season_preview.c -lm -o /tmp/season
for i in 0 1 2 3 4 5 6 7; do
  l=3; case $i in 1) l=1;; 3|7) l=2;; esac
  /tmp/season "$i" "$l" 6.3 1 | convert -size 1440x520 -depth 8 rgba:- -resize 720x260 -quality 88 -strip "prototype/src/season$i.webp"
done
```

## v0.16.0 村庄天气与昼夜

- `prototype/src/climate.js` 是纯函数：按本地日期、季节和四个时段（0–6、6–12、12–18、18–24 点）给出天气，种子只来自日期和时段，所以同一时段重开结果不变。凌晨会沿用前一晚的天气一段时间，但不会把冬季风雪带进春天。月相用 29.530588853 天的平均朔望月近似。面板只在天气、月相或「减少动态」变化时发送 `climate <天气 0-4> <月相 0-99> <减少动态 0/1>`。
- `native/climate.h` 与平台无关，桌面、15 秒预览和测试共用一套状态机。雨势 2.5 秒升起、2 秒散去。居民从当前位置走到门口约 3 秒，再用 0.6 秒淡入屋内，伞跟着手臂。离开桌面超过 1.5 秒（专注、锁屏、隐藏）或开启减少动态时直接跳到当前状态，不补播。雨、雾和雪按场景透明度遮罩，不会画到桌面空白处。云和雾每秒最多重绘 4 次并缓存在背景副本里。
- `wxsight <0-4>` 开始天气预览，`wxsight stop` 停止。预览使用独立的 `park.peek`，不改常驻天气、季节、成长和灯数；时间到、停止、开始专注、全屏、锁屏、切换四季预览或开始玩雪都会结束预览并恢复原场景。
- 日记 v2 行在 v1 的 12 个字段后追加一个天气字段（0–4）。事件 ID 仍由双方身份和同行次数组成，v1 与 v2 写下的同一事件只算一次。旧记录不显示天气。

除前文命令外，`native/play_test.c` 新增天气状态机和 5 种尺寸 × 4 季 × 3 种光线 × 5 种天气的遮罩检查，`prototype/tests/clock.test.mjs` 新增 7 项，`qa/monitors_test.c` 新增预览生命周期与减少动态检查，`qa/embedded.mjs` 新增天气页交互。在 source 目录用以下命令重新生成面板里的五张天气图（需要 Python 与 Pillow），再构建面板。

```bash
bash qa/sky_pictures.sh
cc -std=c11 -O3 qa/weather_preview.c -lm -o /tmp/sky
python3 qa/weather_sheet.py /tmp/sky /tmp/sky-sheet.png "1 1 4 60 4" "2 2 6 60 4" "3 3 6 60 4" "4 0 5 60 4"
```

`weather_preview` 的参数依次为天气、季节、秒数、帧数、月相（1–100）和居民数。帧数为 -1 时输出 1440 宽的单帧 RGBA，大于 1 时按每秒 30 帧输出 BGRA。
