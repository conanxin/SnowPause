// All sections are projections of the same completed events. Replaying a log
// cannot award gifts, mint extra letters or change the focus calendar.
import { seasonOf } from './seasons.js'
import { validName } from './relationships.js'
import { dateSeed, shiftDate } from './history.js'
import { kinds as skies, periods, periodOf } from './climate.js'

export const keepsakes = [
  '松果风铃',
  '星光书签',
  '雪松香包',
  '蓝莓果酱',
  '枫木八音盒',
  '莓红暖杯',
  '琥珀小灯',
  '雪花胸针',
]
export const outings = ['', '串门', '换礼物', '散步', '森林漫游']
export const shortDate = (key) => {
  const [y, m, d] = key.split('-')
  return y + '年' + m + '月' + d + '日'
}
export const who = (p, generations) => p.id + '.' + (generations[p.id] || 0)
const validId = (s) => /^[0-3]\.\d{1,10}$/.test(s)
export function parseMemory(line) {
  const fields = line.split('|')
  // v2 (0.16) adds the village weather as a thirteenth field. Ids stay the same.
  const v2 = fields.length === 13 && fields[0] === 'v2' && /^[0-4]$/.test(fields[12])
  if (!v2 && (fields.length !== 12 || fields[0] !== 'v1')) return null
  const [, date, time, kind, auto, bond, a, nameA, natureA, b, nameB, natureB] = fields
  if (
    !/^\d{4}-\d{1,2}-\d{1,2}$/.test(date) ||
    shiftDate(date, 0) !== date ||
    !/^(?:[01]\d|2[0-3]):[0-5]\d:[0-5]\d$/.test(time) ||
    !/^[1-4]$/.test(kind) ||
    !/^[01]$/.test(auto) ||
    !/^[1-9]\d{0,6}$/.test(bond) ||
    !validId(a) ||
    !validId(b) ||
    a[0] === b[0] ||
    !validName(nameA) ||
    !validName(nameB) ||
    !/^[0-2]$/.test(natureA) ||
    !/^[0-2]$/.test(natureB)
  )
    return null
  const pair = [a, b].sort().join('/')
  const id = pair + '#' + bond
  const host = { id: a, name: nameA, nature: +natureA },
    guest = { id: b, name: nameB, nature: +natureB }
  const e = { id, pair, date, time, kind: +kind, automatic: auto === '1', bond: +bond, host, guest }
  if (v2) e.weather = +fields[12]
  return e
}
// Weather and time of day, only for records that saved them. Older ones stay as they were.
export function moment(e) {
  if (e.weather === undefined) return ''
  const period = periods[periodOf(Number(e.time.slice(0, 2)))]
  return period + ' · ' + (e.weather ? skies[e.weather] : '晴')
}

function souvenirs(e) {
  if (e.kind !== 2) return []
  const seed = dateSeed(e.id)
  const i = seed % keepsakes.length,
    j = (i + 1 + ((seed >>> 8) % (keepsakes.length - 1))) % keepsakes.length
  return [
    [e.host, e.guest, i],
    [e.guest, e.host, j],
  ].map(([from, to, item]) => ({
    from,
    to,
    item,
    date: e.date,
    time: e.time,
    id: e.id + '-' + to.id,
  }))
}
function makeLetter(e, last) {
  const { host, guest, kind, gifts } = e
  const subject = ['', '杯子里的月亮', '拆开那层纸以后', '并排的脚印', '林子里的小路'][kind]
  const body =
    kind === 2
      ? guest.name +
        '抛过来一份' +
        keepsakes[gifts[1].item] +
        '。我送出去的' +
        keepsakes[gifts[0].item] +
        '也被稳稳接住了。拆下的缎带，我想留着。'
      : kind === 1
        ? '我去' +
          guest.name +
          '家串门。两只杯子挨在一起，热气把窗户熏白了。走的时候，我在上面画了一扇小窗。'
        : kind === 3
          ? '和' +
            guest.name +
            [
              '散步回来，我回头看了看。两行脚印靠得那么近，像给雪地写了两行字。',
              '在樱花树下走了一会儿。回家才发现，围巾里藏着一片花瓣。',
              '在草坡上散步，一只萤火虫一直跟着我们，直到村口。',
              '一起踩过一地落叶。我们轮流猜，下一片叶子会落在谁的帽子上。',
            ][seasonOf(e.date)]
          : '今天和' +
            guest.name +
            '去了一趟森林。一路上我都在想，等雪把路盖上，我们还能凭那几棵树认出回家的方向吗？'
  const ending =
    e.bond === 5
      ? '算上今天，我们已经一起出门五次了。原来挚友是这样慢慢走出来的。'
      : last
        ? '还记得上回' +
          ['', '一起喝热饮', '交换礼物', '一起散步', '去森林'][last.kind] +
          '吗？那天的小事，我还记得。'
        : ['下次你路过，也来打声招呼吧。', '天冷了，你也别忘了给自己倒杯热水。', '不用赶路，慢慢走就好。'][
            host.nature
          ]
  return { id: e.id, from: host, date: e.date, time: e.time, subject, body, ending }
}
export function journalFrom(lines) {
  const events = [],
    letters = [],
    gifts = [],
    seen = new Set(),
    previous = new Map(),
    posted = new Set(),
    names = new Map()
  let skipped = 0
  for (const line of lines) {
    if (!line) continue
    const e = parseMemory(line)
    if (!e) {
      skipped++
      continue
    }
    if (seen.has(e.id)) continue
    seen.add(e.id)
    for (const p of [e.host, e.guest]) names.set(p.id, p.name)
    e.gifts = souvenirs(e)
    gifts.push(...e.gifts)
    const last = previous.get(e.pair),
      key = e.date + '@' + e.pair
    if ((!last || e.bond === 5 || e.bond % 7 === 0) && !posted.has(key)) {
      e.letter = makeLetter(e, last)
      letters.push(e.letter)
      posted.add(key)
    }
    previous.set(e.pair, e)
    events.push(e)
  }
  return { events: events.reverse(), letters: letters.reverse(), gifts: gifts.reverse(), names, skipped }
}
export function forResident(book, person) {
  if (!person) return book
  return {
    specials: (book.specials || []).filter((entry) => entry.person?.id === person),
    events: book.events.filter((e) => e.host.id === person || e.guest.id === person),
    gifts: book.gifts.filter((g) => g.to.id === person || (g.special && g.from.id === person)),
    letters: book.letters.filter((l) => l.from.id === person),
  }
}
export function daysInBook(events, days, today) {
  const dates = new Set([today])
  if (days)
    for (const [k, d] of Object.entries(days)) {
      if (/^\d{4}-\d{1,2}-\d{1,2}$/.test(k) && shiftDate(k, 0) === k && d?.rounds > 0 && d?.minutes > 0)
        dates.add(k)
    }
  for (const e of events) dates.add(e.date)
  const order = (d) => {
    const [y, m, n] = d.split('-').map(Number)
    return y * 10000 + m * 100 + n
  }
  return Array.from(dates)
    .filter((d) => order(d) <= order(today))
    .sort((a, b) => order(a) - order(b))
}
export function describe(e) {
  const a = e.host.name,
    b = e.guest.name
  if (e.kind === 2)
    return (
      a + '送给' + b + '一份' + keepsakes[e.gifts[0].item] + '，收到了' + keepsakes[e.gifts[1].item] + '。'
    )
  return [
    '',
    a + '去' + b + '家串门，一人捧了一杯热饮。',
    '',
    a +
      '和' +
      b +
      [
        '并肩走过雪地，留下两行脚印。',
        '并肩走在落樱铺满的小路上。',
        '在开满向日葵的山坡上散步。',
        '走过枫林，脚下落叶沙沙作响。',
      ][seasonOf(e.date)],
    a + '和' + b + '走完了森林小径，一起回到村庄。',
  ][e.kind]
}
export function exampleBook(today) {
  const yesterday = shiftDate(today, -1)
  return journalFrom([
    'v1|' + yesterday + '|16:40:00|1|0|1|0.0|栗子|1|1.0|松果|0',
    'v2|' + today + '|09:16:00|3|0|2|0.0|栗子|1|1.0|松果|0|1',
    'v1|' + today + '|17:32:00|2|1|1|1.0|松果|0|2.0|冬青|2',
  ])
}
