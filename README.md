# 雪间 · SnowPause

一个给 Windows 用的桌面番茄钟。专注时，雪落在窗口上沿。休息时，积雪慢慢融化，你可以拖动雪球堆几个小伙伴，或者在雪地里写字，留下一张贺卡。

**[下载 Windows x64 最新版](https://github.com/conanxin/SnowPause/releases/latest)**　·　[开发记录与实测](docs/DEVELOPMENT.md)　·　[构建说明](source/BUILD.md)　·　[反馈问题](https://github.com/conanxin/SnowPause/issues)　·　[MIT](LICENSE)

<p>
<img src="docs/timer.png" width="390" alt="雪间主面板，雪夜木屋、25 分钟计时器与专注按钮">
<img src="docs/dusk.png" width="390" alt="晨昏光线下的主面板">
</p>

## v0.16.0 · 村庄天气与昼夜

同一座村庄会下雨、起雾、飘雪，也有月亮和夜晚。从 **首页 → 四季 → 天气与昼夜** 进入。顶部一行写着此刻的村庄，例如“冬夜 · 晴夜 · 居民在屋内”。

<p>
<img src="docs/weather-rain.png" width="400" alt="春雨里撑伞的雪人">
<img src="docs/weather-storm.png" width="400" alt="夏季雷阵雨，雪人走到屋檐下">
<img src="docs/weather-fog.png" width="400" alt="秋雾里远景变淡，近处的灯还亮着">
<img src="docs/weather-night.png" width="400" alt="冬夜的月相与窗灯">
</p>

| 天气 | 村里会看到 | 雪人怎么做 |
| --- | --- | --- |
| 春雨 | 斜斜的细雨，地上一圈圈涟漪 | 撑开伞继续走，雨停后收伞 |
| 夏季雷阵雨 | 云层压低、雨势变大，远处云层偶尔慢慢亮起 | 走到自家门口进屋，雨小了再出门。默认没有雷声，也不闪屏 |
| 秋雾 | 远山和树先淡下去，近处屋子和窗灯仍清楚 | 放慢脚步，只在家门口附近走 |
| 冬季风雪 | 雪粒被风吹斜，屋里透出暖光 | 结伴回屋，窗里能看见围炉的身影 |
| 晴夜与清晨 | 按日期变化的月相、星光和窗灯 | 夜里都在屋里，醒着的窗亮着，睡着的窗是暗的。天亮后醒来的居民先出门 |

天气在本机离线模拟。按本地日期、季节和每天四个时段（凌晨、上午、午后、夜里）确定，同一时段重开不会变，半数以上的时段是晴天。天气只出现在村庄里，不会改变专注时长、桌面落雪和铃声，也不会增加友情、礼物、来信或专注轮数。月相是可复现的近似周期，只作装饰。

- **天气预览**：选春雨、夏雷、秋雾、冬雪或晴夜，点「天气预览 · 15 秒」。预览结束或点停止后，常驻村庄、成长进度和设置原样恢复。
- **村庄天气**：「自动」跟随日期和时段，「晴朗」让村庄一直放晴。
- **减少动态**：开启后，常驻村庄改为静止画面，仍保留雨丝、雾气或雪粒这样的天气提示，资源占用也更低。
- 两位雪人正常完成相约时，日记会顺带记下当时的时段和天气，例如「散步 23:01 · 夜里 · 晴」。旧记录保持原样，不补猜天气。

[本版开发记录与 Windows 实测](docs/DEVELOPMENT.md) · [代码变更](https://github.com/conanxin/SnowPause/compare/v0.15.0...v0.16.0)

## v0.15.0 · 村庄四季与节日

点 **首页 → 四季**，选择春樱、夏萤、秋枫或冬雪，再点 **桌面预览**。15 秒里，日光会从白天过渡到黄昏，再到夜晚。喜欢这座村庄，就把它放到桌面左下角或右下角，让它跟着日期换季。

<p>
<img src="source/prototype/src/season1.webp" width="400" alt="春天的樱花树与草坡">
<img src="source/prototype/src/season2.webp" width="400" alt="仲夏夜的向日葵和萤火虫">
<img src="source/prototype/src/season3.webp" width="400" alt="秋日黄昏的枫树林">
<img src="source/prototype/src/season0.webp" width="400" alt="冬夜的松林与积雪">
</p>

**圣诞节、元旦和春节**，村里会换上装饰，知更鸟会寄来一封信。打开「村庄日记」，可以找到星顶挂饰、晨光沙漏和如意灯笼。节日当天运行雪间就能收到，预览不发礼物。

**给雪人过生日**，从「四季 → 生日」选中一位堆好的雪人，设好月日。到了那天，记得读读它写给你的《多切一块蛋糕》。

<p>
<img src="docs/seasons-spring.png" width="270" alt="选择春樱，预览季节">
<img src="docs/seasons-lunar.png" width="270" alt="春节的村庄挂着红灯笼">
<img src="docs/seasons-letter.png" width="270" alt="栗子的生日来信">
</p>

[本版开发记录与 Windows 实测](docs/DEVELOPMENT.md) · [代码变更](https://github.com/conanxin/SnowPause/compare/v0.14.0...v0.15.0)

## v0.14.0 · 雪人记忆与村庄日记

**首页 → 日记** 就能翻开村里的故事。还没堆好两位雪人时，可以先点 **试读示例日记**。想留下第一篇自己的故事，点 **雪人生活 → 一起换礼物**，等两位雪人回到原位，再打开日记。

<p>
<img src="docs/journal-day.png" width="300" alt="村庄日记，栗子和松果交换礼物">
<img src="docs/journal-gifts.png" width="300" alt="礼物架上记录谁送给谁，点击可返回当天">
<img src="docs/journal-letter.png" width="300" alt="打开雪人写给桌前读者的一封信">
</p>

- **日记** 按天收录串门、换礼物、散步和两人一起完成的森林漫游，也能看到当天专注了几轮、几分钟。点日期两侧的箭头翻页，点日期回到今天。
- **礼物** 留下双方各自收到的纪念品，共有 8 种。点其中一件就能回到交换那天。
- **来信** 里有雪人写给你的信。打开信后，未读标记会消失。切换「全村的记忆」还能单独看一位雪人的经历、收到的礼物和寄出的信。

所有记录保存在本机。升级后保留原有友谊次数，从下一次完整相约开始写日记。改名后，旧日记仍然保留当时的名字。

## v0.13.0 · 雪人生活

从 **堆雪人 → 雪人生活** 进入，或右键托盘里的雪花。先试试 **换礼物**，一位雪人抛起礼盒，另一位用空着的手接住，再把自己的礼物抛回来。

<img src="docs/life-gift.png" width="720" alt="雪人交换礼物后各自捧着收到的礼盒">

- **还没堆好两位雪人**，可以直接预览三种相约。点空位就能回到工作台继续堆。
- **有两位以上雪人**，点头像编辑名字、性格与作息。选一位伙伴，去串门、换礼物，或一起在雪地散步。每次 12 秒，结束后两位都会回到原位。
- **按作息自动相约** 默认关闭。开启后，空闲和休息时，醒着的雪人会主动邀请朋友。专注时不会自动出门。
- **友谊按两人分别记录**，过去一起完成的森林漫游也算。相约 1 次成为熟人，2 次成为好友，5 次成为挚友。预览和中断不增加次数。

[实机画面与开发记录](docs/DEVELOPMENT.md) · [本版改动](https://github.com/conanxin/SnowPause/compare/v0.12.0...v0.13.0)

## v0.12.0 · 会成长的冬日村庄

点 **玩雪 → 村庄成长**，选 **知更鸟 → 桌面预览**。15 秒里，雪人出门寄信，天色转暗，知更鸟衔起信飞回钟楼。第一次打开就能看完整段预览。

<img src="docs/growth-village.png" width="720" alt="知更鸟从信箱飞回冬日村庄的钟楼">

| 累计正式专注 | 村庄里的变化 |
| --- | --- |
| 1 轮 | 小路边出现红信箱，雪人走去寄信 |
| 3 轮 | 屋顶之间挂起暖灯串 |
| 6 轮 | 村口多了两棵星光雪松 |
| 10 轮 | 钟楼邮局落成，黄昏时亮起钟面 |
| 16 轮 | 知更鸟在信箱和钟楼之间送信 |

选择左下角或右下角让村庄常驻，实际解锁的景物会保留。升级沿用原设置。进度取本机日历累计轮数与冬日收藏累计礼物数中较高的一项，拆礼物不会扣除进度。每天的小径冰灯仍按当天的专注轮数点亮。

[实机演示与测试记录](docs/DEVELOPMENT.md) · [本版改动](https://github.com/conanxin/SnowPause/compare/v0.11.0...v0.12.0)

## v0.11.0 · 一周灯火

在主面板点 **今日 → 一周灯火**，看这一周哪几天在专注。选一根柱子，可以看到当天的分钟与轮数。点 **保存周报**，会得到一张 1440 × 1080 的 PNG 图片。

<img src="docs/weekly-example.png" width="680" alt="示例周报，六天二十三轮共五百八十五分钟，周五点亮八盏冰灯">

- **回放当天**　月历和周报都可以选日期。空闲或休息时，雪间会在桌面底部用约 6 秒重新点亮那一天的冰灯。
- **回放一周**　从周一开始按顺序播放有记录的日期。图表会标出正在播放的那一天。四盏灯有流星，八盏灯有极光。
- **示例周**　还没有记录时也能看效果。示例单独标记，不会改变你的记录、收藏与村庄布置。

柱高表示专注分钟，金色标记专注轮数最多的一天。村庄按这一天的轮数亮灯，最多八盏，统计保留全部轮数。点击「停止回放」或退出日历，桌面会恢复原有布置。

[操作与测试记录](docs/DEVELOPMENT.md) · [本版改动](https://github.com/conanxin/SnowPause/compare/v0.10.0...v0.11.0)

## v0.10.0 · 休息快捷操作与村庄冰灯

收进托盘，完成一轮专注。提醒卡上能看见休息倒计时。点 **森林漫游** 和雪人一起出发，或点 **多休 2 分** 把两分钟加到剩余时间上。休息结束后可以直接 **开始下一轮**，也能 **再休 2 分**。

<p>
<img src="docs/break-actions.png" width="360" alt="专注完成，提醒卡显示休息倒计时、森林漫游和多休两分钟">
<img src="docs/next-actions.png" width="360" alt="休息结束，可以开始下一轮或再休两分钟">
</p>

容易错过第一声铃？在 **声音与提醒** 中把提醒卡设为「等我确认」，打开轻铃，再选「未确认时，30 秒后再响一次」。补响默认关闭，确认或操作后取消。

**玩雪 → 冬日村庄 → 试灯** 可以看 10 秒的村庄夜景，无需先完成专注。选好常驻位置，每完成一轮正式专注，小径上会亮起一盏冰灯。四盏时有流星，八盏时有极光。第二天重新点亮。

<img src="docs/lanterns.png" width="720" alt="渲染器展示同一座村庄在一轮、四轮和八轮后的灯光。三种时段仅为示意，实际光线沿用布置冬景的选择。">

[实机测试及补响说明](docs/DEVELOPMENT.md) · [查看本版改动](https://github.com/conanxin/SnowPause/compare/v0.9.0...v0.10.0)

## v0.9.0 · 到点提醒与冬日村庄

**先听一听。** 在主面板点 **声音与提醒 → 测试提醒**。专注结束响起三个上行音，休息结束时换成下行音。铃声与环境音分开调节。点「知道了」收起卡片，点「打开雪间」恢复主面板。

<p>
<img src="docs/reminder-settings.png" width="320" alt="声音与提醒，可测试到点效果、调整停留时间、铃声音量和三条环境音">
<img src="docs/focus-complete.png" width="335" alt="专注完成提醒，提醒卡上有打开雪间和知道了两个选项">
</p>

- **托盘提醒**　Windows 端独立计时，收起面板后仍能提醒。默认显示到确认，也可以改为 15 秒或关闭。全屏时先响铃，退出全屏后显示最新一条提醒。
- **冬日村庄**　进入 **玩雪 → 冬日村庄**，再为「常驻村庄」选一个角落。灯火随光线改变，白天雪人会走到村中，晨昏在门前散步，夜晚回家。专注和暂停期间村庄保持静止。
- **伙伴关系**　两位堆好的雪人一起走完一次森林漫游，结伴次数加一。村庄里最常同行的两位会在相遇时亮起爱心。记录仅保存在本机。

![冬日村庄的白天、晨昏与夜色，由桌面渲染器绘制](docs/village-day.png)

[开发记录及计时实测](docs/DEVELOPMENT.md) · [查看本版改动](https://github.com/conanxin/SnowPause/compare/v0.8.0...v0.9.0)

## v0.8.0 · 森林漫游

<img src="docs/winter-walk.gif" width="720" alt="Windows 实机录屏，两位雪人在森林里相遇、互扔雪球、捡柴和生火">

选 **玩雪 → 森林漫游 → 开始森林漫游**。你也可以右键一位雪人，或者从托盘出发。雪人会找同屏最近的伙伴。没有堆过雪人也能玩，临时伙伴会在结束后离开。

- **相遇和邀约**　两人从树林两侧走来。看到雪花气泡时，可以接受邀请，提前准备接第一球。
- **打雪仗**　每人投一球。雪球落地前按「接住雪球」，看看能不能两球都接到。
- **捡柴和围炉**　两人各搬一捆，你可以再帮忙捡三捆。每次添柴消耗一捆。试试等火势变小，再让火星飞起来。

整段约 33 秒。不点任何按钮，雪人也会自己完成。挥手时小鹿会点头，雪球落空时雪兔跳得更高，木柴落进火堆时松鼠会跟着火星跳起来。

漫游途中可以换景，进度会保留。雪松林和冰湖畔跟随「布置冬景」的光线设置，白天有浮云，晚上能看到星星。极光谷始终保留夜色。专注和暂停时，常驻森林保持静止。

「空闲时自动漫游」默认关闭。打开后，雪间在待机约 30 秒时出发，结束后间隔两分钟。「空闲」指番茄钟未在计时。想只在休息时玩，可以沿用「休息开始时自动玩一轮」。

[查看操作面板](docs/wander.png) · [查看实测记录](docs/DEVELOPMENT.md)

## v0.7.0 · 雪人乐园

![Windows 实机录屏，雪松林打雪仗、冰湖畔滚雪球、极光谷围炉](docs/play.gif)

在主面板点 **玩雪**，选一项活动就能开始。也可以右键一位堆好的雪人，直接选「打雪仗」「滚雪球」或「围炉取暖」。活动在桌面底边展开，鼠标能穿过场景，按键都在面板里。

| 活动 | 试试这样玩 |
| --- | --- |
| 打雪仗 | 两人交替投出六球。落地前按「接住雪球」，看接球的雪人跳起来，手边亮起金星。漏接会溅起雪粉。 |
| 滚雪球 | 两人来回接力，雪球越滚越大。点「加把劲」，雪球会加速一小段，再逐渐慢下来。 |
| 围炉取暖 | 两人捧着冒热气的杯子走近篝火。点「添一把柴」，火苗变高，火星沿着热气升起。 |

优先邀请同屏已经堆好的两位雪人。只有一位或者还没堆过时，会请临时伙伴来玩。切换雪松林、冰湖畔或极光谷可以保留进度。活动结束后雪人回到原位，完整玩完一轮可看成绩、再玩一轮。

想一直看森林，可以把「常驻森林」放在左下角或右下角。它暂时代替木屋，关闭后恢复木屋设置。「休息开始时自动玩一轮」会按顺序轮换三种活动。两项都默认关闭。

[查看面板截图](docs/park.png) · [查看实测和设计记录](docs/DEVELOPMENT.md)

## v0.6.0 · 雪人出门散步

<img src="docs/walk.gif" width="780" alt="Windows 录屏，雪人向木屋跳过去、抬手、再回到起点">

进入 **桌面雪景 → 布置冬景**，可以分别调整光线、飘雪屏幕和雪人动作。想看雪人出去走走，先堆好一位雪人，开启「空闲和休息时，雪人会散步」，在它旁边留一点空地。点「开始专注」时，雪人就回到原处。

<p>
<img src="docs/day.png" width="252" alt="白天，晴朗的雪山和林间木屋">
<img src="docs/settings.png" width="252" alt="桌面雪景设置">
<img src="docs/scene.png" width="252" alt="冬景设置中可以切换光线、屏幕和散步">
</p>

- **光线**　默认随电脑时间在白天、晨昏和雪夜间切换，也能固定一种。无需定位。光线影响计时面板、屋顶上方的天空和窗沿积雪的颜色。
- **多屏**　默认只在主屏飘雪。选「跟随面板」后把计时面板拖到另一屏，雪景一起移动。选「全部屏幕」时，各屏工作区分别绘制，木屋只在面板所在屏出现。雪人可以单独拖到另一块屏幕。
- **积雪**　拖窄窗口时，扫开的雪痕会随窗宽变化。陡坡比缓坡更快摊开，窗沿两端堆厚的雪会结团落下。
- **验证范围**　Windows 10 单屏实测，另有模拟双屏的 Win32 测试。实体双屏、混合缩放与 Windows 11 待实机验证。

[查看设计、测试数据和当前限制](docs/DEVELOPMENT.md)

## 一轮专注，一幅雪景

在「桌面雪景」里选「动态」，点「试玩 15 秒」。起初只有几片小雪，过半后风吹着雪花斜斜掠过，临近休息时逐渐平静。正式专注会按时长把这段天气铺开。原有细雪、粉雪、霰粒、风雪仍然可选。

<img src="docs/village.png" width="740" alt="在深蓝测试背景上，飘雪经过亮灯的木屋、圣诞树和两位雪人">

- **把木屋放在桌面。** 进入「桌面雪景 → 布置冬景」，选左下角或右下角。木屋会避开计时面板，鼠标可直接点到后面的窗口。提供三档大小，可关掉灯光与炊烟。完成一轮，屋前多一对脚印，最多八对，次日重新开始。
- **跟雪人打个招呼。** 鼠标靠近时，雪人会转头看过来。点一下堆好的雪人，附近的伙伴会接着挥手。可以在「布置冬景」关闭这些小动作。
- **留下今天的雪景。** 点主面板底部的「今日」或托盘里的「专注日历」，按月查看活跃天数、轮次和分钟。每天的山林和月色不同，轮次会增加星光，时长改变岸边雪量。有完整记录的日期可保存 1440 × 540 PNG。

<p>
<img src="docs/calendar.png" width="350" alt="独立测试数据完成一轮一分钟专注后，月历亮起当天的标记">
</p>

下面是测试版真实导出的每日雪景。升级只接续本机仍保存的有日期统计，旧邮票没有日期，无法据此重建早期日历。

<img src="docs/daily.png" width="740" alt="冬夜山湖与木屋，左侧标有日期和一轮一分钟的测试记录">

## 冬日收藏

每完成一轮正式专注，圣诞树下会多一份礼物。点「拆礼物」打开它，点亮树上的一盏彩灯，收下一枚邮票。六轮可以集齐雪夜木屋、林间初雪、暖冬雪人、驯鹿来信、极光山谷和北辰星光。之后每六轮再集一套，重复的邮票会记录数量。

<p>
<img src="docs/collection.png" width="325" alt="冬日收藏，雪夜圣诞树与待拆的礼物">
<img src="docs/postcard.png" width="425" alt="贴上雪夜木屋邮票，画出一枚六枝雪花">
</p>

在休息时或计时开始前，点一枚已收集的邮票，选「贴到贺卡」。用鼠标在雪地上写字、画画，生成 1440 × 1210 的 PNG。可以「继续写」，也可以在编辑页切换邮票。邮票可重复使用。

试玩结束后可以试拆一份礼物。试玩和提前结束都不计入专注轮数，也不会发放正式邮票。收藏从 v0.4.0 开始累计，保存在本机，跨天保留。圣诞树可以在面板或托盘的「冬日收藏」里找到。

## 在桌面上堆雪人

打开「堆雪人」，选两层或三层、挑一个造型，点「放下第一颗雪球」。从面板旁边的雪球开始，按住鼠标左右滚动，或直接点击加一层。堆好后，单击打招呼，拖动换位置，右键可以换装、缩放和推倒。位置、大小与装扮会自动保留。

<p>
<img src="docs/snowman.png" width="380" alt="雪人面板里的三套装扮、身形、缩放和穿透设置">
</p>

最多同时保留四位。点击上方空位继续堆。每位都能单独设置帽子、围巾、表情、大小和鼠标穿透。勾选「这位雪人穿透鼠标」后仍可从面板操作。推倒只移除选中的雪人。点击「全部收起」可以暂时隐藏整个小队，写贺卡和进入全屏时会自动让开。

<img src="docs/family.png" width="690" alt="四位雪人同时出现在桌面，身形、表情和配饰各不相同">

## 窗沿上的雪

- 风向和风力会变化。近处的细雪和粉雪有旋转的六枝结晶，远处的雪粒更小更淡。雪量由疏到密，鼠标会带动附近的粒子。
- 每个窗沿独立记录雪面起伏。慢慢移动窗口，雪跟着走。快速拖动，部分积雪会抖落。让两个窗口上下错开，下面露出的窗沿就能接住落下的雪块。风雪模式还会把松散的雪粒吹向下风侧。把鼠标沿着窗沿的雪快速划过，可以扫开一条缺口。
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
| 全屏飘雪 | 覆盖选定的屏幕工作区，可穿透鼠标点击、拖动和滚轮。 |
| 关闭雪景 | 继续计时和提醒，停止飘雪与积雪。常驻木屋和雪人单独开关。 |

当前台应用占满一块屏幕（如全屏放映）时，该屏上的雪层自动隐藏，其余屏幕仍可飘雪。最大化与全屏是两个不同状态。

## 日常使用

- 选择 25 或 50 分钟，也可以自定义专注、短休和每四轮的长休时长。
- 拖动顶部插画移动面板。减号收进托盘，左键恢复，右键开始、暂停、继续或隐藏雪景。再次运行程序可以唤回已有实例。
- 细雪、粉雪、霰粒、风雪各有不同速度和轨迹。落雪、壁炉、松林风声三条环境音可叠加。
- 空闲或休息时，打开「雪地写字」，画完后生成并保存 PNG。退出前请先保存笔迹。
- 无需账号。设置、专注日历、冬日收藏和雪人配置保存在本机目录 `%LOCALAPPDATA%\SnowPause`，默认不设置开机自启。

## 开发

[查看开发记录与实测](docs/DEVELOPMENT.md) · [v0.15.0 至 v0.16.0 代码差异](https://github.com/conanxin/SnowPause/compare/v0.15.0...v0.16.0)

[Win32 宿主](source/native/app.c) 负责透明窗口、托盘和会话事件。[渲染器](source/native/weather.h) 使用预乘 BGRA 像素。最大化时只绘制两条窄边和一条底边。计时、音频和手写界面由 [React](source/prototype/src) 与本地 WebView2 实现。

安装 Node.js 22.12+、Zig 0.14.1 后，从项目根目录构建。

```powershell
cd source
.\build.ps1
```

Linux 或 WSL 可运行 `bash source/build.sh`。输出目录为 `source/out`。更多测试命令见 [BUILD.md](source/BUILD.md)。

## English

SnowPause is a Windows x64 Pomodoro timer with click-through snowfall. Snow builds on window ledges as you focus and melts during breaks. Build up to four snowmen, sweep a window ledge, or shake snow onto the next window. Each completed focus session earns a gift with a collectible stamp for your handwritten postcards. Choose a dynamic snowstorm, place a lit cabin in a desktop corner and export your daily focus landscape from the calendar. Version 0.6 adds morning and evening light, independent display surfaces and opt-in walks for idle snowmen. Version 0.7 adds snowball fights, relay rolls and campfire breaks in a pine forest, beside a frozen lake or under an aurora. Choose 玩雪 on the main panel to try them. Version 0.8 adds a 33-second forest walk with a fawn, a squirrel and a rabbit. The snowmen invite each other to play, then collect wood for a fire. Version 0.16 gives the desktop village offline weather and a night sky: spring rain with umbrellas, summer storms that send the snowmen indoors, autumn fog, winter blizzards by the hearth, and a decorative moon phase. Weather never changes your timer, desktop snow or chimes. The default mode keeps the middle of a maximized document clear. The interface is in Simplified Chinese. Download the Windows ZIP from [Releases](https://github.com/conanxin/SnowPause/releases/latest), extract it and open `SnowPause.exe`. The app uses WebView2 and stores settings locally.

## 致谢

创意灵感来自 Esther 不二的 [Snow Focus](https://github.com/esthersjw/snow-focus)。雪间是独立实现的 Windows 项目。项目使用 [MIT 许可证](LICENSE)，第三方组件说明见 [licenses](licenses)。
