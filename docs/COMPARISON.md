# Snow Focus 与雪间的交互对照

本次以 [Snow Focus v0.7.1](https://github.com/esthersjw/snow-focus/tree/v0.7.1) 的公开源码、说明与发布记录为参照。雪间 v0.3.0 的结论来自 Windows 实机测试。未在 Mac 上并排测量两者的帧率或动画。

## 这一版改变了什么

| 体验 | 原版设计 | 雪间 v0.2.0 | 雪间 v0.3.0 |
| --- | --- | --- | --- |
| 空中的雪 | 四类雪、逐步增密、落点检测 | 带冰蓝边的圆点与斜粒 | 细雪和粉雪近景出现旋转六枝晶体。远处小而淡，近处大而快。风有阵性，光标移动能带动周围雪粒。 |
| 窗口积雪 | 按列记录厚度，考虑坡度、窗口和 Dock 的边缘 | 用统一进度缩放固定波形 | 每个窗沿有一组独立的高度采样。计时进度给出基础厚度，粒子落点增加局部雪量，高低差经相邻采样摊平。 |
| 鼠标扫雪 | 拨动、推起雪堆、扬起雪粒 | 无 | 快速掠过雪面会出现凹槽、前方小堆和飞散雪粉，无需按键。 |
| 移动窗口 | 根据加减速和方向滑移、震落、掉块 | 整片跟随 | 慢移时保留起伏，快速移动时按位移减去局部厚度，雪块从旧窗沿附近下落。尚未把掉落的团块重新沉积到下一扇窗。 |
| 堆雪人 | 可摆放多个雪人，拖放、装扮、缩放和推倒 | 无 | 一次一位。两层或三层，三套配色。拖动滚大、点按加层、打招呼、换装、缩放、推倒，保留位置和外观，可切换穿透。 |
| 显示规则 | 新版让雪花停留在工作窗口背后 | 智能避让与可选全屏覆盖 | 沿用 Windows 规则。最大化时保留窄边，真正全屏时隐藏。雪人是独立的前景窗口。 |

## 值得继续补的体验

1. **多位雪人和独立配件**。原版允许在不同位置留下多个雪人。雪间目前用一个对象，后续可让每次完成的专注对应一位小伙伴，同时加入批量收起，避免挡住桌面。
2. **更细的桌面几何与落雪反馈**。Windows 目前以主屏工作区边界代表任务栏，窗口边角用渐薄处理。原版还有 Dock 几何适配。下一步可测试多显示器、混合缩放和跨窗口二次落雪。
3. **跨轮次的收藏**。树下礼物、贴纸、邮票、冬日清单和圣诞树入口在雪间尚未实现。适合先做可关闭的本地收藏，再把奖励接到贺卡。
4. **休息与贺卡**。雪间可在独立面板写字和导出 PNG，尚缺原版的整屏雪地、更多排版、贴纸及系统分享。音频保留落雪、壁炉和风三轨，缺少原版的音乐轨。

## 参照资料

- [原版功能说明](https://github.com/esthersjw/snow-focus/blob/v0.7.1/README.md) 与 [版本记录](https://github.com/esthersjw/snow-focus/releases)
- [飘雪与落点](https://github.com/esthersjw/snow-focus/blob/v0.7.1/app/src/snow/flakes.ts)、[积雪表面](https://github.com/esthersjw/snow-focus/blob/v0.7.1/app/src/snow/surface.ts)、[鼠标和窗户动作](https://github.com/esthersjw/snow-focus/blob/v0.7.1/app/src/snow/mousePlay.ts)
- [雪人](https://github.com/esthersjw/snow-focus/blob/v0.7.1/app/src/snowman/snowman.ts) 与 [休息模式](https://github.com/esthersjw/snow-focus/blob/v0.7.1/app/src/rest/restModes.ts)
