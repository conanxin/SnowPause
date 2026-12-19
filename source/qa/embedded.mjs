import { JSDOM } from 'jsdom'
import { createCanvas, Image } from '@napi-rs/canvas'
import { readFileSync, writeFileSync } from 'node:fs'
import assert from 'node:assert/strict'
const app = readFileSync('SnowPause.html', 'utf8')
const dom = new JSDOM(app, {
  url: 'file:///C:/SnowPause/SnowPause.html',
  pretendToBeVisual: true,
  runScripts: 'outside-only',
})
// Keep the base fixture off holidays even on Christmas or Lunar New Year.
const CivilDate = dom.window.Date
let civil = [2026, 11, 19, 14, 30]
dom.window.Date = class extends CivilDate {
  constructor(...args) {
    super(...(args.length ? args : civil))
  }
}
const w = dom.window,
  d = w.document,
  pause = (n = 50) => new Promise((resolve) => setTimeout(resolve, n))
const msgs = [],
  events = new w.EventTarget(),
  surfaces = new WeakMap()
let time = 0
w.performance.now = () => time
// jsdom assigns an opaque origin to file URLs. Model this WebView profile in memory.
const profile = new Map()
Object.defineProperty(w, 'localStorage', {
  value: { getItem: (k) => profile.get(k) ?? null, setItem: (k, v) => profile.set(k, String(v)) },
})
w.matchMedia = () => ({ matches: false })
w.chrome = { webview: Object.assign(events, { postMessage: (m) => msgs.push(m) }) }
w.ResizeObserver = class {
  observe() {}
  disconnect() {}
}
const frames = new Map()
let index = 0
w.requestAnimationFrame = (fn) => {
  frames.set(++index, fn)
  return index
}
w.cancelAnimationFrame = (id) => frames.delete(id)

Object.defineProperties(w.HTMLCanvasElement.prototype, {
  clientWidth: {
    get() {
      return 62
    },
  },
  clientHeight: {
    get() {
      return 51
    },
  },
})
w.Image = Image
w.HTMLCanvasElement.prototype.getContext = function () {
  if (!surfaces.has(this)) surfaces.set(this, createCanvas(this.width, this.height))
  let ctx = surfaces.get(this).getContext('2d')
  if (!ctx.__wrapped) {
    const draw = ctx.drawImage.bind(ctx)
    ctx.drawImage = (img, ...params) => draw(surfaces.get(img) ?? img, ...params)
    ctx.__wrapped = true
  }
  return ctx
}
w.HTMLCanvasElement.prototype.toBlob = function (cb) {
  const b = surfaces.get(this).toBuffer('image/png')
  assert.equal(b.readUInt32BE(16), 1440)
  if (this.closest('.calendar')) {
    const weekly = !!this.closest('.weekly')
    assert.equal(b.readUInt32BE(20), weekly ? 1080 : 540)
    if (weekly)
      writeFileSync(
        this.getAttribute('aria-label').startsWith('示例周')
          ? 'qa/test-week-sample.png'
          : 'qa/test-week.png',
        b,
      )
    cb({ length: b.length })
    return
  }
  assert.equal(b.readUInt32BE(20), 1210)
  writeFileSync('qa/test-postcard.png', b)
  cb({ length: b.length })
}
w.HTMLCanvasElement.prototype.getBoundingClientRect = () => ({ width: 720, height: 350, left: 0, top: 0 })
w.HTMLCanvasElement.prototype.setPointerCapture = () => {}
w.URL.createObjectURL = (b) => 'blob:' + b.length
w.URL.revokeObjectURL = () => {}
const check = async (text) => {
  for (let i = 0; i < 150; i++) {
    if (d.body.querySelector('main')?.textContent.includes(text)) return
    await pause(40)
  }
  throw Error(text + ' ' + d.body.querySelector('main')?.textContent)
}
const click = async (text) => {
  const button = [...d.querySelectorAll('button')].find(
    (x) => x.textContent === text || x.getAttribute('aria-label') === text,
  )
  assert(button, text)
  button.click()
  await pause(55)
}
const emit = async (data) => {
  events.dispatchEvent(new w.MessageEvent('message', { data }))
  await pause()
}
w.eval(d.querySelector('script').textContent)
await check('开始专注')
await pause(120)
assert(msgs.includes('ready'))
assert(d.querySelector('main.native'))
assert(msgs.includes('alerts 1 1 70'))
const audio = [...d.querySelectorAll('.row')].find((x) => x.textContent.includes('声音与提醒'))
audio.click()
await check('测试提醒')
await click('未确认时，30 秒后再响一次')
assert.equal(msgs.at(-1), 'repeatBell 1')
await click('未确认时，30 秒后再响一次')
assert.equal(msgs.at(-1), 'repeatBell 0')
await click('测试提醒')
assert.equal(msgs.at(-1), 'tryAlert')
await click('到点轻铃')
assert.equal(msgs.at(-1), 'alerts 1 0 70')
assert(d.querySelector('input[aria-label="铃声音量"]').disabled)
await click('15 秒')
assert.equal(msgs.at(-1), 'alerts 2 0 70')
await click('关闭')
await check('提醒已全部关闭')
await click('等我确认')
await click('到点轻铃')
assert.equal(msgs.at(-1), 'alerts 1 1 70')
await click('完成')
await click('雪人乐园')
assert(d.querySelector('.playArt img').src.startsWith('data:image/webp'))
assert(msgs.includes('growth 0'))
const snapshot = () => ['sp-day', 'sp-winter', 'sp-dates', 'sp-cfg'].map((k) => profile.get(k))
const beforeGrowth = snapshot()
await click('村庄成长')
await check('再完成 1 轮解锁红信箱')
assert(d.querySelector('.growth img').src.startsWith('data:image/webp'))
const views = new Set([d.querySelector('.growth img').src])
for (const name of ['红信箱', '暖灯串', '星光雪松', '钟楼邮局', '知更鸟']) {
  await click(name)
  views.add(d.querySelector('.growth img').src)
}
assert.equal(views.size, 6)
await click('桌面预览 · 15 秒')
assert.equal(msgs.at(-1), 'tour 5')
await emit('tour 1')
await check('桌面预览中 · 白天')
await emit('tour 2')
await check('黄昏')
await emit('tour 3')
await check('夜晚')
await click('停止预览')
assert.equal(msgs.at(-1), 'tour stop')
await emit('tour -1')
await check('请退出全屏后重试')
await click('回到当前')
await click('桌面预览 · 15 秒')
assert.equal(msgs.at(-1), 'tour 0')
await emit('tour 1')
await click('返回')
assert.equal(msgs.at(-1), 'tour stop')
assert.deepEqual(snapshot(), beforeGrowth)
await click('冬日村庄')
assert.equal(msgs.at(-1), 'park 3 0 0')
await click('预览冰灯')
assert.equal(msgs.at(-1), 'lanterns')
await click('左下角')
await emit('friends 1 3 2')
await check('雪人 1 和 3 · 已结伴漫游 2 次')
await click('关闭')
await click('雪松林')
await click('森林漫游')
await click('空闲时自动漫游')
assert.equal(msgs.at(-1), 'wander 1')
assert.equal(JSON.parse(profile.get('sp-cfg')).autoWalk, true)
await click('空闲时自动漫游')
assert.equal(msgs.at(-1), 'wander 0')
await click('开始森林漫游')
assert.equal(msgs.at(-1), 'activity 5')
await emit('match 4 268 0 1 2 0 0 2 0 0 0')
assert.deepEqual(
  [...d.querySelectorAll('.walkProgress i')].map((el) => el.style.width),
  ['100%', '50%', '0%', '0%', '0%'],
)
assert(d.querySelector('.gameActions .blue').disabled)
await check('已接受')
for (const [i, action] of ['挥手打招呼', '接受邀请', '接住雪球', '帮忙捡柴', '添一把柴'].entries()) {
  await emit('match 4 100 0 0 2 0 0 ' + (i + 1) + ' 2 0 1')
  await click(action)
  assert.equal(msgs.at(-1), 'trail ' + (i + 1))
  assert(d.querySelector('.playArt img').src.startsWith('data:image/webp'))
  assert(d.querySelector('.playground small').textContent.length > 0)
}
await emit('match 4 3 2 0 2 1 0 5 1 3 2')
await check('回合结束')
assert(d.querySelector('.gameActions .blue').disabled)
await emit('match 4 22 2 0 2 1 0 5 0 4 2')
await check('柴火用完了')
assert(d.querySelector('.gameActions .blue').disabled)
await emit('match 0 0 2 0 2 0 4 0 0 4 2')
await check('漫游结束')
await click('再玩一轮')
assert.equal(msgs.at(-1), 'activity 5')
await click('打雪仗')
await click('开始打雪仗')
assert.equal(msgs.at(-1), 'activity 1')
await emit('match 1 140 0 0 0 0')
await click('接住雪球')
assert.equal(msgs.at(-1), 'activity 4')
await emit('match 1 135 0 1 0 0')
assert(d.querySelector('.gameActions .blue').disabled)
await click('滚雪球')
assert.equal(msgs.at(-1), 'activity 2')
await emit('match 2 112 0 0 1 0')
await click('加把劲')
assert.equal(msgs.at(-1), 'activity 4')
await click('冰湖畔')
assert.equal(msgs.at(-1), 'park 1 0 0')
await click('左下角')
await click('休息开始时自动玩一轮')
assert.equal(msgs.at(-1), 'park 1 1 1')
await emit('match 0 0 3 0 1 0 2')
await check('本轮结束 · 助推 3 次')
await click('再玩一轮')
assert.equal(msgs.at(-1), 'activity 2')
await emit('match 2 120 0 0 1 0')
await click('围炉取暖')
assert.equal(msgs.at(-1), 'activity 3')
await emit('match 3 179 0 0 2 0')
await click('添一把柴')
assert.equal(msgs.at(-1), 'activity 4')
await click('结束玩雪')
assert.equal(msgs.at(-1), 'activity 0')
await emit('match 0 0 0 0 0 0')
await click('关闭')
await click('休息开始时自动玩一轮')
await click('雪松林')
assert.equal(msgs.at(-1), 'park 0 0 0')
await click('返回')
d.querySelector('button.row').click()
await pause()
await click('醒目')
assert.equal(msgs.at(-1).split(' ')[6], '2')
await click('清晰')
assert.equal(msgs.at(-1).split(' ')[6], '1')
await click('动态')
assert(msgs.at(-1).startsWith('state 0 0 4 '))
const previews = d.querySelectorAll('.kinds canvas')
assert.equal(previews.length, 5)
for (const [id, fn] of [...frames]) {
  frames.delete(id)
  fn(6500)
}
for (const cv of previews)
  assert(
    surfaces
      .get(cv)
      .getContext('2d')
      .getImageData(0, 0, 62, 51)
      .data.some((x) => x > 0),
  )
await click('布置冬景')
assert(msgs.includes('monitors 0'))
await click('白天')
assert(d.querySelector('header svg.valley'))
assert(msgs.includes('ambient 1 0'))
await click('晨昏')
assert.equal(msgs.at(-1), 'ambient 2 0')
await click('夜晚')
assert(!d.querySelector('header svg.valley'))
await click('空闲和休息时，雪人会散步')
assert.equal(msgs.at(-1), 'ambient 3 1')
await click('全部屏幕')
assert.equal(msgs.at(-1), 'monitors 2')
await click('跟随面板')
assert.equal(msgs.at(-1), 'monitors 1')
await click('主屏')
assert.equal(msgs.at(-1), 'monitors 0')
const saved = JSON.parse(w.localStorage.getItem('sp-cfg'))
assert(saved.roam && saved.sky === 3 && saved.screens === 0)
await click('左下角')
assert.equal(msgs.at(-1), 'scene 1 1 0 100 1')
await click('关闭')
await click('完成')
await click('堆雪人')
await click('雪人生活')
assert.equal(msgs.at(-1), 'roster')
await emit('roster 18 0|0 0 0 1 小雪|0 1 1 2 松果|0 2 2 0 蓝莓|0 0 0 1 冬青|0|0|0|0|0|0')
await check('示例雪人')
assert(d.querySelector('.peopleScene img').src.startsWith('data:image/webp'))
await click('预览换礼物 · 12 秒')
assert.equal(msgs.at(-1), 'meet 2 0 3 1')
await emit('meeting 2 0 3 1 0 11')
await check('示例 · 换礼物')
await click('结束相约')
assert.equal(msgs.at(-1), 'meet stop')
await emit('meeting stopped')
await emit('roster 18 0|2 0 0 1 小雪|2 1 1 2 松果|0 2 2 0 蓝莓|0 0 0 1 冬青|1|0|0|0|0|0')
await check('熟人 · 1 次')
await click('编辑档案')
await click('悠闲')
await click('早起')
await click('保存档案')
assert.equal(msgs.at(-1), 'profile 0 2 0 小雪')
await emit('roster 18 0|2 0 2 0 小雪|2 1 1 2 松果|0 2 2 0 蓝莓|0 0 0 1 冬青|1|0|0|0|0|0')
await emit('profile saved')
await check('悠闲 · 早起')
await click('散步')
await click('一起散步 · 12 秒')
assert.equal(msgs.at(-1), 'meet 3 0 1 0')
await emit('meeting 3 0 1 0 0 6')
await check('小雪 邀请 松果')
await emit('roster 18 0|2 0 2 0 小雪|2 1 1 2 松果|0 2 2 0 蓝莓|0 0 0 1 冬青|2|0|0|0|0|0')
await emit('meeting done')
await check('好友 · 2 次')
await click('按作息自动相约')
assert.equal(msgs.at(-1), 'social 1')
await click('按作息自动相约')
assert.equal(msgs.at(-1), 'social 0')
await click('返回')
await emit('people')
await check('好友 · 2 次')
await click('村庄日记')
await check('试读示例日记')
await click('试读示例日记')
await check('示例 · 返回我的日记')
await click('上一篇')
await check('热饮')
await click('示例 · 返回我的日记')
await check('0 次同行')
assert(!profile.get('sp-opened-letters'))
const today14 = new w.Date()
const date14 = [today14.getFullYear(), today14.getMonth() + 1, today14.getDate()].join('-')
const entry14 = 'v1|' + date14 + '|17:05:33|2|1|3|0.0|雪 团|1|1.0|松果|2'
await emit('diary begin')
await emit('residents 0 0 0 0')
await emit('pages ' + entry14 + '\n')
await emit('diary end')
await emit('memory ' + entry14)
await check('1 次同行')
await check('2 份礼物')
await click('礼物')
assert.equal(d.querySelectorAll('.giftShelf button').length, 2)
d.querySelector('.giftShelf button').click()
await check('两份冬日礼物')
await click('读新信')
await check('拆开那层纸以后')
assert(Object.keys(JSON.parse(profile.get('sp-opened-letters'))).length === 1)
await click('回到信箱')
await check('0 封未读')
await click('返回')
await check('好友 · 2 次')
await click('返回')
await click('放下第一颗雪球')
assert(msgs.at(-1) === 'sculpt 1 3')
await emit('buddy 3 1 0 100 0')
await click('再堆一层')
assert(msgs.at(-1) === 'sculpt 2 0')
await emit('buddy 3 3 1 100 0')
await click('雪人 2')
assert.equal(msgs.at(-1), 'sculpt 9 1')
await emit('buddy 3 3 1 100 0 1 3 0 0 0')
await click('围巾靛蓝')
assert.equal(msgs.at(-1), 'sculpt 11 3')
await click('全部收起')
assert.equal(msgs.at(-1), 'sculpt 10 0')
await emit('buddy 3 3 1 100 0 1 3 1 3 0')
await click('全部显示')
await emit('buddy 3 3 1 100 0 1 3 0 3 0')
await click('推倒')
assert(msgs.at(-1) === 'sculpt 5 0')
await emit('buddy 3 0 0 100 0')
await click('返回')
await click('试玩 15 秒')
assert(msgs.includes('deadline 1 15000 0'))
time = 3500
await emit('pulse')
await check('00:12')
await emit('suspend')
await check('已暂停')
assert.equal(msgs.filter((x) => x.startsWith('deadline ')).at(-1), 'deadline 0 0 0')
time = 54500
await emit('toggle')
time += 11600
await emit('pulse')
await check('休息中')
assert(msgs.includes('deadline 3 30000 0'))
await emit('pulse')
assert.equal(msgs.filter((x) => x === 'rest').length, 1)
await click('试玩礼物')
await click('试拆')
await check('试玩邮票不存入收藏')
assert.equal(d.querySelector('.albumFoot button').disabled, true)
await click('返回')
await click('雪地写字')
assert(msgs.includes('wide'))
const cv = d.querySelector('.paper canvas')
for (const [i, x, y] of [
  [0, 230, 115],
  [1, 364, 243],
  [1, 490, 112],
]) {
  let e = new w.MouseEvent(i ? 'pointermove' : 'pointerdown', {
    button: 0,
    clientX: x,
    clientY: y,
    bubbles: true,
  })
  Object.defineProperty(e, 'pointerId', { value: 1 })
  cv.dispatchEvent(e)
}
await pause()
await click('生成贺卡')
await check('下载贺卡')
assert(d.querySelector('a[download]').href.startsWith('blob:'))
await click('继续写')
const replayed = d.querySelector('.paper canvas')
assert.notEqual(cv, replayed)
assert(surfaces.get(replayed))
assert.deepEqual(surfaces.get(replayed).toBuffer('image/png'), surfaces.get(cv).toBuffer('image/png'))
time += 31000
await emit('pulse')
await check('时间到，写完再走')
await click('返回')
await check('开始专注')
await click('专注日历')
assert(!d.querySelector('.calendar a'))
const original = [profile.get('sp-dates'), profile.get('sp-day'), profile.get('sp-winter')]
await click('一周灯火')
await check('这一周还没有完成记录')
assert(!d.querySelector('.weekly a'))
await click('示例周')
await check('这是示例数据')
for (let i = 0; i < 150 && !d.querySelector('.weekly a'); i++) await pause(60)
assert(d.querySelector('.weekly a')?.download.includes('示例'), d.querySelector('.weekly').textContent)
await click('回放一周')
assert.equal(msgs.at(-1), 'recap 241835')
await emit('recap 4')
await check('4 / 6')
assert.equal(
  d.querySelector('.weekDays [aria-pressed="true"]').getAttribute('aria-label'),
  '2026-12-11 · 200 分钟，8 轮',
)
await click('停止回放')
assert.equal(msgs.at(-1), 'recap stop')
await click('2026-12-10 · 0 分钟，0 轮')
await check('暂无记录')
await click('2026-12-8 · 100 分钟，4 轮')
await click('回放当天')
assert.equal(msgs.at(-1), 'recap 4')
await emit('recap 0')
await click('退出示例')
assert(!d.querySelector('.weekly a'))
await click('上一周')
await click('回到本周')
await click('返回月历')
assert.deepEqual([profile.get('sp-dates'), profile.get('sp-day'), profile.get('sp-winter')], original)
await click('上个月')
await click('下个月')
await click('返回')
await click('50 分钟')
await emit('toggle')
time += 3000001
await emit('pulse')
await check('今日 1 轮 · 50 分钟')
await check('已解锁 · 红信箱')
assert.equal(msgs.filter((m) => m === 'growth 1').length, 1)
await click('已解锁 · 红信箱')
await check('再完成 2 轮解锁暖灯串')
await click('知更鸟')
await click('右下角')
assert.equal(msgs.at(-1), 'park 3 2 0')
assert.equal(
  d.querySelector('.growth .milestones [aria-pressed=true]').getAttribute('aria-label'),
  '红信箱',
)
assert(!msgs.includes('growth 5'))
await click('关闭')
await click('返回')
await click('返回')
await emit('pulse')
await click('专注日历')
await check('保存雪景')
assert(d.querySelector('.calendar a[download]').href.startsWith('blob:'))
await click('回放当天')
assert.equal(msgs.at(-1), 'recap 1')
await emit('recap -1')
await check('请退出全屏后重试')
await click('一周灯火')
for (let i = 0; i < 40 && !d.querySelector('.weekly a'); i++) await pause(40)
assert(d.querySelector('.weekly a[download]').href.startsWith('blob:'))
assert(!d.querySelector('.weekly a').download.includes('示例'))
assert(d.querySelector('.weekly canvas').getAttribute('aria-label').includes('专注 50 分钟，1 轮，1 天'))
await click('回放一周')
assert.equal(msgs.at(-1), 'recap 1')
await click('返回月历')
assert.equal(msgs.at(-1), 'recap stop')
await click('返回')
await click('冬日收藏')
await check('树下有 1 份礼物')
await click('拆礼物')
await check('收到「雪夜木屋」')
assert.equal(d.querySelectorAll('.stamps img').length, 1)
await click('贴到贺卡')
assert(d.querySelector('.paper .imprint'))
await click('生成贺卡')
await check('下载贺卡')
await click('完成')
await emit('stop')
assert(msgs.includes('normal'))
assert.equal(msgs.filter((m) => m === 'done').length, 1)
await emit('cardSnooze')
await check('开始专注')
await emit('demo')
time += 15000
await emit('pulse')
await emit('cardAdd')
await check('02:30')
await click('2 分钟')
await check('04:30')
time += 270000
await emit('pulse')
await check('开始专注')
await emit('cardSnooze')
await check('02:00')
time += 120000
await emit('pulse')
await emit('cardStart')
await check('试玩 · 专注中')
assert.equal(JSON.parse(profile.get('sp-day')).rounds, 1)
await emit('stop')
await emit('toggle')
time += 3000000
await emit('pulse')
time += 600000
await emit('pulse')
await emit('cardStart')
await check('专注中')
assert.equal(JSON.parse(profile.get('sp-day')).rounds, 2)
assert.equal(msgs.filter((m) => m === 'startedFromCard').length, 2)
await emit('stop')
await emit('seasons')
await check('村庄四季与节日')
await click('春节')
await check('2027年2月6日')
await click('桌面预览 · 15 秒')
assert(msgs.includes('sight 0 3'))
await emit('tour 1')
await click('停止预览')
await emit('tour 0')
assert.deepEqual(JSON.parse(profile.get('sp-celebrations')), {})
await click('生日')
await click('设为生日')
await check('今天过生日')
assert.equal(Object.keys(JSON.parse(profile.get('sp-celebrations'))).length, 1)
await emit('journal')
await check('奶油蛋糕')
await click('读新信')
await check('多切一块蛋糕')
await click('礼物')
await check('限定 · 奶油蛋糕')
for (const [date, code, gift] of [
  [[2026, 11, 25], 1, '星顶挂饰'],
  [[2027, 0, 1], 2, '晨光沙漏'],
  [[2027, 1, 6], 3, '如意灯笼'],
]) {
  civil = date
  await emit('pulse')
  await check(gift)
  assert(msgs.includes('season 0 ' + code))
}
assert.equal(Object.keys(JSON.parse(profile.get('sp-celebrations'))).length, 4)
d.querySelector('.bookTabs button').click()
await check('春节')
await click('上一篇')
await check('晨光沙漏')
await click('上一篇')
await check('星顶挂饰')
civil = [2027, 2, 1]
await emit('pulse')
assert(msgs.includes('season 1 0'))
// v0.16 weather and night: one entry inside the seasons page, nothing on the home page.
civil = [2027, 2, 1, 14, 5] // A foggy spring afternoon in the offline simulation.
await emit('pulse')
assert(/^climate 3 \d{1,2} 0$/.test(msgs.filter((m) => m.startsWith('climate ')).at(-1)))
assert(msgs.some((m) => /^climate [0-4] \d{1,2} 0$/.test(m)))
await emit('seasons')
await click('天气与昼夜')
await check('天气预览 · 15 秒')
assert(!msgs.includes('wxsight 3'))
await click('秋雾')
await check('远处的山和树先淡下去')
await click('天气预览 · 15 秒')
assert.equal(msgs.at(-1), 'wxsight 3')
await emit('wxsight 1')
await check('桌面预览 · 秋雾')
await click('停止预览')
assert.equal(msgs.at(-1), 'wxsight stop')
await emit('wxsight 0')
await check('天气预览 · 15 秒')
await click('冬雪')
await click('天气预览 · 15 秒')
assert.equal(msgs.at(-1), 'wxsight 4')
await emit('wxsight -1')
await check('暂时无法预览')
const before = msgs.length
await click('晴朗')
assert(msgs.slice(before).some((m) => /^climate 0 \d{1,2} 0$/.test(m)))
await click('开启')
assert(/^climate 0 \d{1,2} 1$/.test(msgs.filter((m) => m.startsWith('climate ')).at(-1)))
let skyCfg = JSON.parse(profile.get('sp-cfg'))
assert.equal(skyCfg.weather, 1)
assert.equal(skyCfg.calm, true)
await click('自动')
await click('关闭')
skyCfg = JSON.parse(profile.get('sp-cfg'))
assert.equal(skyCfg.weather, 0)
assert.equal(skyCfg.calm, false)
const sentBefore = msgs.length
await click('返回四季')
assert(msgs.slice(sentBefore).includes('wxsight stop'))
await check('桌面预览 · 15 秒')
assert(!msgs.slice(sentBefore).some((m) => m.startsWith('memory') || m === 'done'))
console.log('WebView bridge simulation OK', msgs)
dom.window.close()
