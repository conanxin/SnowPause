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
