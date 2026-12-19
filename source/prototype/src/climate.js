// Offline village weather. A local date, a season and one of four daily periods
// decide the result, so reopening the app within a period never rerolls it.
// It changes only the village. Focus lengths, desktop snow and chimes stay as chosen.
import { dateSeed, shiftDate } from './history.js'

export const CLEAR = 0,
  RAIN = 1,
  STORM = 2,
  FOG = 3,
  BLIZZARD = 4
export const kinds = ['晴', '细雨', '雷阵雨', '雾', '风雪']
export const periods = ['凌晨', '上午', '午后', '夜里']
// Preview choices: weather, season shown with it, and the label.
export const previews = [
  { kind: RAIN, season: 1, label: '春雨' },
  { kind: STORM, season: 2, label: '夏雷' },
  { kind: FOG, season: 3, label: '秋雾' },
  { kind: BLIZZARD, season: 0, label: '冬雪' },
  { kind: CLEAR, season: -1, label: '晴夜' },
]
// Per season (winter, spring, summer, autumn): weights for each kind, in percent.
// More than half of all periods stay clear.
const odds = [
  [58, 0, 0, 12, 30],
  [56, 30, 0, 14, 0],
  [60, 14, 26, 0, 0],
  [56, 14, 0, 30, 0],
]
export const periodOf = (hour) => Math.max(0, Math.min(3, Math.floor(hour / 6)))
const seasonOfKey = (key) => Math.floor((Number(key.split('-')[1]) % 12) / 3)
function pick(season, seed) {
  let roll = seed % 100
  const row = odds[season]
  for (let k = 0; k < row.length; k++) {
    if (roll < row[k]) return k
    roll -= row[k]
  }
  return CLEAR
}
function mix(n) {
  n = Math.imul(n ^ (n >>> 16), 0x7feb352d) >>> 0
  n = Math.imul(n ^ (n >>> 15), 0x846ca68b) >>> 0
  return (n ^ (n >>> 16)) >>> 0
}
// Weather keeps some memory of the previous period, including the previous evening.
export function weatherAt(date, hour) {
  const season = seasonOfKey(date),
    period = periodOf(hour)
  const fresh = (key, p) => pick(seasonOfKey(key), mix(dateSeed(key + '#' + p) ^ 0x5a17))
  const yesterday = shiftDate(date, -1)
  let kind = fresh(yesterday, 3)
  for (let p = 0; p <= period; p++) {
    const own = fresh(date, p),
      keep = mix(dateSeed(date + '@' + p)) % 100 < 38
    // A blizzard cannot linger into spring, so a carried kind must also fit this season.
    kind = keep && odds[season][kind] > 0 ? kind : own
  }
  return { kind, period, season }
}

// A reproducible approximation of the synodic month, for decoration only.
const SYNODIC = 29.530588853
const NEW_MOON = Date.UTC(2000, 0, 6, 18, 14) / 86400000
export function moonPhase(date) {
  const [y, m, d] = date.split('-').map(Number)
  const days = Date.UTC(y, m - 1, d, 12) / 86400000 - NEW_MOON
  const p = (days / SYNODIC) % 1
  return p < 0 ? p + 1 : p
}
export function moonName(p) {
  const i = Math.round(p * 8) % 8
  return ['新月', '蛾眉月', '上弦月', '盈凸月', '满月', '亏凸月', '下弦月', '残月'][i]
}

// cfg.weather: 0 automatic, 1 always clear.
export function villageWeather(cfg, date, hour) {
  const w = weatherAt(date, hour)
  return cfg.weather === 1 ? { ...w, kind: CLEAR } : w
}
const seasonWord = ['冬', '春', '夏', '秋']
const lightWord = ['', '日', '暮', '夜']
// Asleep, sheltering or out: worded from the same rules the native village follows.
export function residentsLine(kind, light) {
  if (light === 3) return '居民在屋内'
  if (kind === STORM) return '居民在屋檐下避雨'
  if (kind === BLIZZARD) return '居民结伴围炉'
  if (kind === RAIN) return '居民撑伞散步'
  if (kind === FOG) return '居民在家附近慢慢走'
  return '居民在外面走走'
}
export function statusLine(season, light, kind) {
  const sky = kind === CLEAR ? (light === 3 ? '晴夜' : '晴朗') : kinds[kind]
  return seasonWord[season] + lightWord[light] + ' · ' + sky + ' · ' + residentsLine(kind, light)
}
// The one-line message the native village understands.
export const climateMessage = (kind, moon, calm) =>
  'climate ' + kind + ' ' + Math.min(99, Math.floor(moon * 100)) + ' ' + Number(!!calm)
