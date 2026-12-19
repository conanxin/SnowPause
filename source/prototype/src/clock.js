// A deadline drives the timer. A missed display frame never extends a session.
export const presets = [
  [25, 5, 15],
  [50, 10, 20],
]
export const defaults = {
  preset: 0,
  custom: [35, 7, 20],
  style: 0,
  zone: 0,
  contrast: 1,
  melody: [0, 0, 0],
  cabin: 0,
  screens: 0,
  sky: 0,
  roam: false,
  forest: 0,
  groveSpot: 0,
  autoPlay: false,
  autoWalk: false,
  social: false,
  lights: true,
  weather: 0,
  calm: false,
  sceneSize: 100,
  lively: true,
  chime: true,
  bellVolume: 70,
  repeatBell: false,
  card: 1,
  auto: false,
}
export function today(d = new Date()) {
  return [d.getFullYear(), d.getMonth() + 1, d.getDate()].join('-')
}
export const emptyDay = (date = today()) => ({ date, rounds: 0, minutes: 0 })
export function load(key, def) {
  try {
    return { ...def, ...JSON.parse(localStorage.getItem(key)) }
  } catch {
    return { ...def }
  }
}
export function save(key, val) {
  try {
    localStorage.setItem(key, JSON.stringify(val))
  } catch {}
}
export function plan(p) {
  return presets[p.preset] || p.custom
}
export const idle = () => ({ phase: 'idle', duration: 0, left: 0, until: 0, demo: false, long: false })
function stage(phase, duration, now, demo, long = false) {
  return { phase, duration, until: now + duration, left: duration, demo, long }
}
export function start(p, now, demo = false) {
  return stage('focus', demo ? 15000 : plan(p)[0] * 60000, now, demo)
}
export function freeze(t, now) {
  if (t.phase === 'pause') return { ...t, phase: 'focus', until: now + t.left }
  if (t.phase !== 'focus' || now >= t.until) return t
  return { ...t, phase: 'pause', left: t.until - now }
}
export function advance(t, p, d, now, date = today(), writing = false) {
  let day = d.date === date ? d : emptyDay(date)
  if (t.phase === 'idle' || t.phase === 'pause' || t.phase === 'holding') return { t, day }
  const left = Math.max(0, Math.min(t.duration, t.until - now))
  if (left > 0) return { t: { ...t, left }, day }
  if (t.phase === 'focus') {
    if (!t.demo) day = { ...day, rounds: day.rounds + 1, minutes: day.minutes + t.duration / 60000 }
    const big = !t.demo && day.rounds % 4 === 0
    const duration = t.demo ? 30000 : plan(p)[big ? 2 : 1] * 60000
    return { t: stage('rest', duration, now, t.demo, big), day, signal: 'rest' }
  }
  if (writing) return { t: { ...t, left: 0, phase: 'holding' }, day, signal: 'done' }
  // Only a naturally finished break can be resumed from a reminder.
  const stopped = { ...idle(), completedBreak: { demo: t.demo, long: t.long } }
  return { t: !t.demo && p.auto && !t.snooze ? start(p, now) : stopped, day, signal: 'done' }
}
export function extraRest(t, now) {
  const add = 120000
  if (t.phase === 'idle' && t.completedBreak) {
    const { demo, long } = t.completedBreak
    return { ...stage('rest', add, now, demo, long), snooze: true, melt: 0 }
  }
  if (t.phase !== 'rest' || now >= t.until || t.duration + add > 7200000) return t
  return {
    ...t,
    duration: t.duration + add,
    until: t.until + add,
    left: t.until + add - now,
    melt: t.melt ?? t.duration,
  }
}
export function format(ms) {
  let total = Math.ceil(ms / 1000)
  return String(Math.floor(total / 60)).padStart(2, '0') + ':' + String(total % 60).padStart(2, '0')
}
export function progress(t) {
  if (!t.duration) return 0
  // Extending a break does not restore already melted snow.
  if (t.phase === 'rest') {
    const melt = t.melt ?? t.duration
    return melt ? Math.max(0, 1 - ((t.duration - t.left) / melt) * 1.5) : 0
  }
  return t.phase === 'holding' ? 0 : 1 - t.left / t.duration
}

// 0 follows local wall time. No geolocation or weather service is needed.
export function daylight(choice, hour = new Date().getHours()) {
  if ([1, 2, 3].includes(choice)) return choice
  if (hour >= 8 && hour < 16) return 1
  if (hour >= 6 && hour < 18) return 2
  return 3
}

// Match the host's native alert codes. A pause or a manual stop cancels the deadline.
export function deadline(t, cfg, day, now) {
  const ms = Math.max(0, Math.min(t.duration, Math.ceil(t.until - now)))
  if (t.phase === 'focus') {
    const long = !t.demo && (day.rounds + 1) % 4 === 0
    return [long ? 2 : 1, ms, t.demo ? 0 : plan(cfg)[long ? 2 : 1]]
  }
  if (t.phase === 'rest') return [!t.demo && !t.snooze && cfg.auto ? 4 : 3, ms, 0]
  return [0, 0, 0]
}
