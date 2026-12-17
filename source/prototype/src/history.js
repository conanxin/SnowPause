// Keys use local civil dates, just like sp-day. An entry is the whole day's
// cumulative result, not a delta. Replaying a notification cannot count twice.
export function record(days, entry) {
  if (
    !entry ||
    !Number.isSafeInteger(entry.rounds) ||
    entry.rounds < 1 ||
    !Number.isSafeInteger(entry.minutes) ||
    entry.minutes < 1 ||
    !/^\d{4}-\d{1,2}-\d{1,2}$/.test(entry.date)
  )
    return days
  const prior = days[entry.date]
  if (prior && prior.rounds >= entry.rounds) return days
  return { ...days, [entry.date]: { rounds: entry.rounds, minutes: entry.minutes } }
}
export function monthGrid(year, month, days) {
  const first = new Date(year, month - 1, 1, 12)
  const offset = (first.getDay() + 6) % 7
  const length = new Date(year, month, 0, 12).getDate()
  let rounds = 0,
    minutes = 0,
    active = 0
  const dates = Array.from({ length }, (_, i) => {
    const key = [year, month, i + 1].join('-')
    const day = days[key] || { rounds: 0, minutes: 0 }
    if (day.rounds) {
      rounds += day.rounds
      minutes += day.minutes
      active++
    }
    return { key, ...day }
  })
  return { dates, offset, active, rounds, minutes }
}
export function shiftMonth(key, step) {
  const [y, m, d] = key.split('-').map(Number)
  const target = new Date(y, m - 1 + step, 1, 12)
  const last = new Date(y, m + step, 0, 12).getDate()
  return [target.getFullYear(), target.getMonth() + 1, Math.min(last, d)].join('-')
}
export function dateSeed(key) {
  let n = 173
  for (const c of key) n = (Math.imul(n, 31) + c.charCodeAt(0)) >>> 0
  return n
}

// Walk local calendar dates at noon. A civil day need not be 24 hours long.
const asDate = (key) => {
  const [year, month, date] = key.split('-').map(Number)
  return new Date(year, month - 1, date, 12)
}
export function shiftDate(key, amount) {
  const d = asDate(key)
  d.setDate(d.getDate() + amount)
  return [d.getFullYear(), d.getMonth() + 1, d.getDate()].join('-')
}
export function weekOf(key, days, today) {
  const monday = shiftDate(key, -((asDate(key).getDay() + 6) % 7))
  let minutes = 0,
    rounds = 0,
    active = 0,
    brightest = -1,
    peak = 0
  const limit = asDate(today)
  const dates = Array.from({ length: 7 }, (_, index) => {
    const date = shiftDate(monday, index)
    const future = asDate(date) > limit
    const d = !future && days[date]
    const valid =
      d &&
      Number.isSafeInteger(d.rounds) &&
      Number.isSafeInteger(d.minutes) &&
      d.rounds > 0 &&
      d.minutes > 0
    if (valid) {
      minutes += d.minutes
      rounds += d.rounds
      active++
      if (d.rounds > peak) {
        peak = d.rounds
        brightest = index
      }
    }
    return { key: date, index, future, rounds: valid ? d.rounds : 0, minutes: valid ? d.minutes : 0 }
  })
  return {
    dates,
    monday,
    sunday: dates[6].key,
    active,
    rounds,
    minutes,
    brightest,
    current: dates.some((d) => d.key === today),
  }
}
// Demo data is passed to the view only. It never enters sp-day or sp-dates.
export function sampleWeek() {
  const days = {}
  const key = '2026-12-7'
  ;[2, 4, 1, 0, 8, 3, 5].forEach((rounds, i) => {
    if (rounds) days[shiftDate(key, i)] = { rounds, minutes: [50, 100, 35, 0, 200, 75, 125][i] }
  })
  return weekOf(key, days, '2026-12-13')
}
export function lightSequence(dates) {
  return dates
    .filter((d) => !d.future && d.rounds > 0)
    .map((d) => Math.min(8, d.rounds))
    .join('')
}

// The album predates the calendar. A single completion can appear in both.
export const milestones = [
  { rounds: 0, name: '冬日村庄', story: '点下方的景物，看看村庄会怎样长大。' },
  { rounds: 1, name: '红信箱', story: '雪人沿着小径去寄信，在雪地里留下一串脚印。' },
  { rounds: 3, name: '暖灯串', story: '一盏盏暖灯从树梢垂下，照亮回家的路。' },
  { rounds: 6, name: '星光雪松', story: '村口多了两棵雪松，树梢上各有一颗星。' },
  { rounds: 10, name: '钟楼邮局', story: '小邮局在屋顶间升起。黄昏时，钟面亮起暖光。' },
  { rounds: 16, name: '知更鸟', story: '知更鸟飞到红信箱前，衔着信回到钟楼。' },
]
export function progressForVillage(days, earned, today) {
  let count = 0
  const limit = asDate(today)
  for (const [key, d] of Object.entries(days)) {
    if (
      !/^\d{4}-\d{1,2}-\d{1,2}$/.test(key) ||
      !d ||
      !Number.isSafeInteger(d.rounds) ||
      d.rounds <= 0 ||
      !Number.isSafeInteger(d.minutes) ||
      d.minutes <= 0
    )
      continue
    const date = asDate(key)
    if (date > limit || [date.getFullYear(), date.getMonth() + 1, date.getDate()].join('-') !== key)
      continue
    count += d.rounds
  }
  const total = Math.max(Number.isSafeInteger(earned) ? earned : 0, count)
  const level = milestones.filter((m) => total >= m.rounds).length - 1
  const next = milestones[level + 1] || null
  return { total, level, next, remaining: next ? next.rounds - total : 0 }
}
