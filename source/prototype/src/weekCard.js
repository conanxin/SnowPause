import atlas from './week-art.webp'
import { dateSeed } from './history'

export const weekdays = [...'一二三四五六日']
const pad = (n) => n.padStart(2, '0')
export const shortDate = (key) => key.split('-').slice(1).map(pad).join('.')
export function spanLabel(week) {
  const from = week.monday.slice(0, 4),
    to = week.sunday.slice(0, 4)
  return (
    from + '.' + shortDate(week.monday) + ' — ' + (to === from ? '' : to + '.') + shortDate(week.sunday)
  )
}
let ready
export function loadArt() {
  if (!ready)
    ready = new Promise((resolve, reject) => {
      const img = new Image()
      img.onload = () => resolve(img)
      img.onerror = () => {
        ready = null
        reject(new Error('无法载入村庄'))
      }
      img.src = atlas
    })
  return ready
}
// Draw in logical coordinates. Canvas and downloaded PNG use the same pixels.
export function paintWeek(canvas, week, demo, img) {
  const c = canvas.getContext('2d')
  c.setTransform(3, 0, 0, 3, 0, 0)
  const peak = week.dates[week.brightest],
    count = Math.min(8, peak?.rounds || 0)
  const txt = (label, x, y, size, color, weight = 500, align = 'left', width = 480) => {
    c.font = weight + ' ' + size + 'px "Segoe UI","Microsoft YaHei UI","Noto Sans CJK SC",sans-serif'
    c.fillStyle = color
    c.textAlign = align
    c.fillText(String(label), x, y, width)
  }
  const col = (x, y, w, h, r, color) => {
    c.fillStyle = color
    c.beginPath()
    c.roundRect(x, y, w, h, r)
    c.fill()
  }
  const sky = c.createLinearGradient(0, 0, 420, 200)
  sky.addColorStop(0, '#0b1b3c')
  sky.addColorStop(0.6, '#123565')
  sky.addColorStop(1, '#285583')
  c.fillStyle = sky
  c.fillRect(0, 0, 480, 184)
  let seed = dateSeed(week.monday)
  function rand() {
    seed = (Math.imul(seed, 1664525) + 1013904223) >>> 0
    return seed / 4294967296
  }
  for (let i = 0; i < 96; i++) {
    const x = rand() * 480,
      y = rand() * 175
    if (y < 43 || (x < 161 && y < 150)) continue
    c.beginPath()
    c.arc(x, y, rand() * 0.82 + 0.32, 0, Math.PI * 2)
    c.fillStyle = '#e8f8ff99'
    c.fill()
  }
  // Reuse only the portion of each art layer earned by the brightest day.
  const layer = (i, x = 0, y = 0, w = 720, h = 260) => {
    c.drawImage(
      img,
      x * 1.5,
      390 * i + y * 1.5,
      w * 1.5,
      h * 1.5,
      141 + x * 0.46,
      48 + y * 0.46,
      w * 0.46,
      h * 0.46,
    )
  }
  layer(0)
  if (count >= 8) layer(2)
  if (count >= 4) layer(1, 0, 0, 720, 118)
  for (let i = 0; i < count; i++) {
    const center = 360 + (i % 2 ? 1 : -1) * (155 - 39 * Math.floor(i / 2))
    layer(1, center - 19, 188, 38, 70)
  }
  // Snowflake mark, drawn locally so it is independent of emoji fonts.
  c.strokeStyle = '#b5ebff'
  c.lineWidth = 1.5
  c.lineCap = 'round'
  c.save()
  c.translate(34, 28)
  for (let i = 0; i < 6; i++) {
    c.rotate(Math.PI / 3)
    c.beginPath()
    c.moveTo(0, 0)
    c.lineTo(0, -10)
    c.moveTo(-3, -7)
    c.lineTo(0, -4)
    c.lineTo(3, -7)
    c.stroke()
  }
  c.restore()
  txt('一周灯火', 53, 35, 19, '#f4fbff', 700)
  if (demo) {
    col(140, 16, 48, 23, 8, '#ffe0a3')
    txt('示例', 164, 32, 13, '#684118', 700, 'center')
  }
  txt(spanLabel(week), 456, 33, 15, '#d9e9ff', 600, 'right', 256)
  const total = String(week.minutes),
    size = total.length > 4 ? 37 : total.length === 4 ? 45 : 54
  txt(total, 22, 104, size, '#ffffff', 700, 'left', 111)
  const dx = Math.min(111, c.measureText(total).width)
  txt('分钟', 28 + dx, 102, 15, '#bfdefe', 500)
  txt(week.active + ' 天   ·   ' + week.rounds + ' 轮', 25, 138, 16, '#bbedf4', 600)
  c.fillStyle = '#f2f7ff'
  c.fillRect(0, 180, 480, 180)
  txt('每日专注（分钟）', 25, 207, 15, '#283f66', 600)
  txt(
    peak ? '周' + weekdays[peak.index] + '亮灯 ' + count + ' 盏' : '尚未点亮冰灯',
    454,
    207,
    14,
    '#44628b',
    600,
    'right',
  )
  const maximum = Math.max(1, ...week.dates.map((d) => d.minutes))
  const gradient = c.createLinearGradient(0, 239, 0, 303)
  gradient.addColorStop(0, '#65b9ed')
  gradient.addColorStop(1, '#2862be')
  const warm = c.createLinearGradient(0, 239, 0, 303)
  warm.addColorStop(0, '#ffd778')
  warm.addColorStop(1, '#ed833d')
  for (const d of week.dates) {
    const x = 54 + d.index * 62,
      h = d.minutes ? Math.max(0.34, (d.minutes / maximum) * 59) : 3
    const muted = d.future ? '#95a6c1' : '#526886'
    const best = d === peak
    col(x - 13, 301 - h, 26, h, Math.min(6, h / 2), d.minutes ? (best ? warm : gradient) : '#ccdbeb')
    txt(
      d.future ? '—' : d.minutes,
      x,
      292 - h,
      15,
      best ? '#a24e20' : d.minutes ? '#1c3763' : muted,
      650,
      'center',
      54,
    )
    txt('周' + weekdays[d.index], x, 322, 14, muted, 600, 'center')
    txt(shortDate(d.key), x, 342, 13, muted, 500, 'center')
  }
}
