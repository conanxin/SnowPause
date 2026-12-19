// Local civil dates use the same unpadded key as the focus calendar.
export const scenes = ['冬雪', '春樱', '夏萤', '秋枫', '圣诞节', '元旦', '春节', '雪人生日']
export const specialGifts = ['星顶挂饰', '晨光沙漏', '如意灯笼', '奶油蛋糕']
const notes = [
  [
    '树梢的那颗星',
    '我把树顶那颗星取了下来。雪地上的脚印全都亮了，原来每一片雪里还藏着一颗。',
    '送你一枚星顶挂饰。愿你今晚有一盏灯等着。',
  ],
  [
    '新年的第一粒沙',
    '整点的时候，钟楼响过了。大家在桥边看烟花，我翻过沙漏，等新年的第一粒沙落下。',
    '这只晨光沙漏送给你。新的一年，也请留一点时间给自己。',
  ],
  [
    '门前的第一盏灯',
    '我们各写了一个愿望，折起来藏进红灯笼里。风一吹，灯影就挨在一起，好像在悄悄商量。',
    '这盏如意灯笼留给你。新春好，愿你常常和喜欢的人围坐一桌。',
  ],
  [
    '多切一块蛋糕',
    '今天是我的生日。吹蜡烛的时候忘了闭眼，看见大家都在笑。于是我又许了一个愿。',
    '奶油蛋糕给你留了一块。谢谢你把我堆起来，让我认识了这座村庄。',
  ],
]
const lunarCache = new Map()
// Local noon keeps the selected civil day stable across DST transitions.
// HKO civil calendar (2025–2040), by month and day. ICU disagrees in 2027 and 2030.
// https://www.hko.gov.hk/en/gts/time/conversion.htm
const firstDays = [
  '1-29',
  '2-17',
  '2-6',
  '1-26',
  '2-13',
  '2-3',
  '1-23',
  '2-11',
  '1-31',
  '2-19',
  '2-8',
  '1-28',
  '2-15',
  '2-4',
  '1-24',
  '2-12',
]
export function springFestival(y) {
  if (lunarCache.has(y)) return lunarCache.get(y)
  if (firstDays[y - 2025]) return firstDays[y - 2025]
  let doy
  try {
    const fmt = new Intl.DateTimeFormat('en-US-u-ca-chinese', { month: 'numeric', day: 'numeric' })
    if (fmt.resolvedOptions().calendar === 'chinese')
      for (let i = 21; i <= 52; i++) {
        const parts = Object.fromEntries(
          fmt.formatToParts(new Date(y, 0, i, 12)).map(({ type, value }) => [type, value]),
        )
        if (+parts.month === 1 && +parts.day === 1) {
          doy = i
          break
        }
      }
  } catch {}
  const md = doy ? (doy <= 31 ? '1-' + doy : '2-' + (doy - 31)) : null
  lunarCache.set(y, md)
  return md
}
export const maxDay = (m, y = 2000) => new Date(y, m, 0).getDate()
export function seasonOf(date) {
  const m = Number(date.split('-')[1])
  return Math.floor((m % 12) / 3)
}
export const stamp = (date) => {
  const [y, m, d] = date.split('-').map(Number)
  return y * 10000 + m * 100 + d
}
export function festivalDate(kind, y) {
  return [null, '12-25', '1-1', springFestival(y)][kind]
}
export function occasion(date) {
  const y = Number(date.split('-')[0])
  return [1, 2, 3].find((k) => date === y + '-' + festivalDate(k, y)) || 0
}
export function birthdayDate(md, y) {
  if (!/^\d{1,2}-\d{1,2}$/.test(md)) return null
  const [m, d] = md.split('-').map(Number)
  if (m < 1 || m > 12 || d < 1 || d > maxDay(m)) return null
  return m + '-' + Math.min(d, maxDay(m, y))
}
export function nextDate(date, kind, md) {
  const y = Number(date.split('-')[0])
  for (const year of [y, y + 1]) {
    const day = kind === 4 ? birthdayDate(md, year) : festivalDate(kind, year)
    if (day && stamp(year + '-' + day) >= stamp(date)) return year + '-' + day
  }
  return null
}
export function residentsAt(roster, editions) {
  return (roster?.people || [])
    .filter((p) => p.state === 2)
    .map((p) => ({ name: p.name, id: p.id + '.' + (editions[p.id] || 0) }))
}
// A birthday follows a resident across a rename. A rebuilt resident gets a new
// identity. A date correction cannot mint a second present in the same year.
export function celebrate(previous, date, people, birthdays) {
  const year = Number(date.split('-')[0]),
    holiday = occasion(date)
  let result = previous
  function add(kind, person) {
    const id = 'special/' + year + '/' + kind + '/' + (person?.id || 'village')
    if (previous[id]) return
    if (result === previous) result = { ...previous }
    result[id] = { id, kind, date, person }
  }
  if (holiday) add(holiday, null)
  for (const p of people) if (date === year + '-' + birthdayDate(birthdays[p.id], year)) add(4, p)
  return result
}
export function specialLetter(day) {
  const { kind, id, date, person } = day
  const [subject, body, ending] = notes[kind - 1]
  const from = person || { id: 'bird', name: '知更鸟' }
  return { id, subject, body, ending, from, date, time: '', special: true }
}
export function mergeCelebrations(book, records) {
  const specials = Object.values(records).filter(
    (d) => d && notes[d.kind - 1] && d.id && typeof d.date === 'string' && (d.kind !== 4 || d.person?.id),
  )
  const names = new Map(book.names),
    gifts = [...book.gifts],
    letters = [...book.letters]
  for (const entry of specials) {
    const { id, kind, date, person } = entry
    if (person && !names.has(person.id)) names.set(person.id, person.name)
    const letter = specialLetter(entry)
    letters.push(letter)
    gifts.push({
      id,
      date,
      special: true,
      item: kind - 1,
      from: letter.from,
      to: { id: 'reader', name: '你' },
    })
  }
  const latest = (a, b) => stamp(b.date) - stamp(a.date)
  return {
    ...book,
    names,
    gifts: gifts.sort(latest),
    letters: letters.sort(latest),
    specials: specials.sort(latest),
  }
}
