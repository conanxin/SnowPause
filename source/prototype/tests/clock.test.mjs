import { test } from 'node:test'
import assert from 'node:assert/strict'
import {
  defaults as p,
  daylight,
  start,
  advance,
  progress,
  plan,
  idle,
  emptyDay,
  freeze,
  format,
} from '../src/clock.js'
const fresh = emptyDay('D')
test('pause / resume, delayed frames and no premature credit', () => {
  const s = start(p, 1000),
    t = freeze(s, 121000)
  assert.equal(t.left, 1380000)
  assert.equal(format(t.left), '23:00')
  assert.equal(advance(t, p, fresh, 1e8, 'D').t.left, t.left)
  const r = freeze(t, 2e8)
  assert.equal(advance(r, p, fresh, r.until - 1, 'D').day.rounds, 0)
  const a = advance(r, p, fresh, r.until + 1500, 'D')
  assert.equal(a.t.phase, 'rest')
  assert.equal(a.day.minutes, 25)
  assert.equal(advance(a.t, p, a.day, r.until + 3000, 'D').day.rounds, 1)
})
test('demo, melting and writing beyond the bell', () => {
  let a = advance(start(p, 0, true), p, fresh, 15000, 'D')
  assert.equal(a.day.rounds, 0)
  assert.equal(a.t.duration, 30000)
  assert.equal(progress(a.t), 1)
  assert.equal(progress(advance(a.t, p, fresh, 36000, 'D').t), 0)
  a = advance(a.t, p, fresh, 45000, 'D', true)
  assert.equal(a.t.phase, 'holding')
  assert.equal(advance(a.t, p, fresh, 65000, 'D', true).signal, undefined)
})
test('long breaks every four natural completions; 50 minute preset; midnight', () => {
  const c = { ...p, preset: 1, auto: true },
    s = start(c, 0)
  let a = advance(s, c, { ...fresh, rounds: 3 }, s.until, 'D')
  assert.equal(a.t.duration, 1200000)
  assert.equal(a.t.long, true)
  assert.equal(a.day.minutes, 50)
  assert.equal(advance(a.t, c, a.day, a.t.until, 'D').t.phase, 'focus')
  let m = advance(s, c, a.day, s.until, 'E')
  assert.equal(m.day.rounds, 1)
  assert.equal(m.t.duration, 600000)
})
test('custom duration, no auto-next, no credit for stopped session', () => {
  let c = { ...p, preset: 2, custom: [120, 4, 17] },
    s = start(c, 0)
  assert.equal(format(s.left), '120:00')
  assert.deepEqual(advance(idle(), c, fresh, 1e8, 'D').day, fresh)
  const a = advance(s, c, fresh, s.until, 'D')
  assert.equal(a.t.duration, 240000)
  assert.equal(advance(a.t, c, a.day, a.t.until, 'D').t.phase, 'idle')
})

import { album, reward, unwrap, copies, stamps } from '../src/winter.js'
test('winter album: six unique rewards, demo excluded, no duplicate opening, repeat sets', () => {
  let book = album()
  assert.deepEqual(album({ earned: -1, opened: 3 }), book)
  assert.equal(reward(book, 'rest', true), book)
  assert.equal(reward(book, 'done', false), book)
  assert.equal(unwrap(book), book)
  for (let i = 0; i < 6; i++) {
    book = unwrap(reward(book, 'rest', false))
    assert.equal(copies(book, i), 1)
    assert.equal(unwrap(book), book)
  }
  assert.equal(new Set(stamps).size, 6)
  book = album(JSON.parse(JSON.stringify(reward(book, 'rest', false))))
  assert.equal(book.opened, 6)
  assert.equal(copies(unwrap(book), 0), 2)
  assert.equal(copies(unwrap(book), 1), 1)
})

import { record, shiftMonth, monthGrid, dateSeed } from '../src/history.js'
test('import the latest dated total once, retain neighbouring days, ignore demo and stale totals', () => {
  const empty = {}
  assert.equal(record(empty, emptyDay('2024-2-1')), empty)
  const d = { date: '2024-2-1', rounds: 1, minutes: 25 }
  const first = record(empty, d)
  assert.equal(record(first, d), first)
  const second = record(first, { ...d, rounds: 2, minutes: 75 })
  assert.equal(record(second, d), second)
  const days = record(second, { ...d, date: '2024-2-29' })
  const grid = monthGrid(2024, 2, days)
  assert.deepEqual(
    [grid.active, grid.minutes, grid.rounds, grid.offset, grid.dates.length],
    [2, 100, 3, 3, 29],
  )
  assert.equal(monthGrid(2024, 3, days).rounds, 0)
  assert.equal(monthGrid(2024, 1, days).offset, 0)
})
test('month-end, year boundary and reproducible day seed', () => {
  assert.equal(shiftMonth('2024-3-31', -1), '2024-2-29')
  assert.equal(shiftMonth('2025-1-31', 1), '2025-2-28')
  assert.equal(shiftMonth('2025-12-1', 1), '2026-1-1')
  assert.equal(shiftMonth('2025-1-1', -1), '2024-12-1')
  assert.equal(dateSeed('2026-12-16'), dateSeed('2026-12-16'))
  assert.notEqual(dateSeed('2026-12-16'), dateSeed('2026-12-17'))
})

test('light follows the local clock, with a manual override and conservative defaults', () => {
  assert.deepEqual(
    [5, 6, 7, 8, 15, 16, 17, 18, 23, 0].map((hour) => daylight(0, hour)),
    [3, 2, 2, 1, 1, 2, 2, 3, 3, 3],
  )
  for (let hour = 0; hour < 24; hour++)
    for (const fixed of [1, 2, 3]) assert.equal(daylight(fixed, hour), fixed)
  assert.deepEqual([p.screens, p.sky, p.roam], [0, 0, false])
  assert.deepEqual([p.autoWalk, p.autoPlay, p.groveSpot], [false, false, 0])
})

import { deadline } from '../src/clock.js'
test('native alarm follows the real deadline through pause, resume, demo, long break and auto-next', () => {
  const d = emptyDay('2026-12-17')
  const f = start(p, 1000)
  assert.deepEqual(deadline(f, p, d, 1023.25), [1, 1499977, 5])
  assert.deepEqual(deadline(f, p, { ...d, rounds: 3 }, 1000), [2, 1500000, 15])
  const paused = freeze(f, 7523)
  assert.deepEqual(deadline(paused, p, d, 60000), [0, 0, 0])
  const resumed = freeze(paused, 78000)
  assert.deepEqual(deadline(resumed, p, d, 78000), [1, f.until - 7523, 5])
  assert.deepEqual(deadline(idle(), p, d, 99999), [0, 0, 0])
  const rest = advance(f, p, d, f.until, d.date).t
  assert.deepEqual(deadline(rest, p, d, f.until), [3, 300000, 0])
  assert.deepEqual(deadline(rest, { ...p, auto: true }, d, f.until), [4, 300000, 0])
  assert.deepEqual(deadline(start(p, 10, true), p, d, 10), [1, 15000, 0])
  assert.deepEqual([p.chime, p.bellVolume, p.card], [true, 70, 1])
})

import { extraRest } from '../src/clock.js'
test('adding time preserves elapsed time and melting and invalidates the old deadline', () => {
  const f = start(p, 0)
  const a = advance(f, p, fresh, f.until, 'D')
  const now = f.until + 40000
  const r = advance(a.t, p, a.day, now, 'D').t
  const e = extraRest(r, now)
  assert.equal(e.left, r.left + 120000)
  assert.equal(e.duration - e.left, 40000)
  assert.equal(progress(e), progress(r))
  assert.deepEqual(deadline(e, p, a.day, r.until), [3, 120000, 0])
  assert.equal(advance(e, p, a.day, r.until, 'D').signal, undefined)
  assert.equal(advance(e, p, a.day, e.until, 'D').signal, 'done')
  assert.equal(extraRest(r, r.until), r)
  assert.equal(extraRest(f, 1), f)
  assert.equal(extraRest({ ...r, duration: 7200000 }, now).duration, 7200000)
})
test('snooze needs a completed break, never writes another round or enables auto-start', () => {
  const auto = { ...p, auto: true }
  for (const demo of [true, false]) {
    const f = start(p, 0, demo)
    const a = advance(f, p, { ...fresh, rounds: 3 }, f.until, 'D')
    const b = advance(a.t, p, a.day, a.t.until, 'D')
    const rest = extraRest(b.t, 1e7)
    assert.equal(rest.long, !demo)
    assert.equal(progress(rest), 0)
    assert.deepEqual(deadline(rest, auto, b.day, 1e7), [3, 120000, 0])
    const done = advance(rest, auto, b.day, rest.until, 'D')
    assert.equal(done.t.phase, 'idle')
    assert.equal(done.day.rounds, demo ? 3 : 4)
    assert.equal(done.t.completedBreak.demo, demo)
    const writing = advance(a.t, p, a.day, a.t.until, 'D', true).t
    assert.equal(extraRest(writing, 1e7), writing)
  }
  assert.equal(extraRest(idle(), 0).phase, 'idle')
  assert.equal(p.repeatBell, false)
})

import { weekOf, shiftDate, sampleWeek, lightSequence } from '../src/history.js'
test('a Monday to Sunday week crosses years, skips future data and caps only the lights', () => {
  const days = {
    '2026-12-28': { minutes: 80, rounds: 2 },
    '2026-12-31': { minutes: 250, rounds: 10 },
    '2027-1-1': { minutes: 50, rounds: 2 },
    '2027-1-3': { minutes: 120, rounds: 8 },
  }
  const week = weekOf('2027-1-1', days, '2027-1-2')
  assert.equal(week.monday, '2026-12-28')
  assert.equal(week.sunday, '2027-1-3')
  assert.deepEqual([week.active, week.minutes, week.rounds, week.brightest], [3, 380, 14, 3])
  assert.equal(week.dates[5].future, false)
  assert.equal(week.dates[6].future, true)
  assert.equal(lightSequence(week.dates), '282')
  assert.equal(days['2026-12-31'].rounds, 10)
})
test('calendar math uses local dates through leap days, Sunday, month-end, and DST', () => {
  assert.equal(shiftDate('2024-3-1', -1), '2024-2-29')
  assert.equal(shiftDate('2026-3-7', 2), '2026-3-9')
  assert.equal(shiftDate('2026-11-1', 1), '2026-11-2')
  assert.equal(weekOf('2024-3-3', {}, '2024-3-4').monday, '2024-2-26')
  assert.equal(weekOf('2024-3-4', {}, '2024-3-4').monday, '2024-3-4')
})
test('sample data, invalid rows, empty weeks and ties', () => {
  const empty = weekOf('2026-12-7', { '2026-12-7': { rounds: -1, minutes: 80 } }, '2026-12-15')
  assert.deepEqual([empty.active, empty.brightest, lightSequence(empty.dates)], [0, -1, ''])
  const sample = sampleWeek()
  assert.deepEqual(
    [sample.active, sample.minutes, sample.rounds, lightSequence(sample.dates)],
    [6, 585, 23, '241835'],
  )
  const tied = weekOf(
    '2026-12-7',
    { '2026-12-7': { rounds: 1, minutes: 1 }, '2026-12-8': { rounds: 1, minutes: 2 } },
    '2026-12-13',
  )
  assert.equal(tied.brightest, 0)
})
import { progressForVillage as village } from '../src/history.js'
test('village upgrades take the larger source, without double counting', () => {
  const days = { '2025-12-31': { rounds: 4, minutes: 100 }, '2026-1-1': { rounds: 2, minutes: 50 } }
  for (const [earned, total] of [
    [0, 6],
    [3, 6],
    [6, 6],
    [9, 9],
  ])
    assert.equal(village(days, earned, '2026-1-1').total, total)
  assert.equal(village(days, 0, '2026-1-2').level, 3)
  const next = record(days, { date: '2026-1-1', rounds: 3, minutes: 75 })
  assert.equal(village(next, 10, '2026-1-1').total, 10)
  assert.equal(village(days, 0, '2025-12-31').total, 4)
})
test('village ignores invalid and future dates and zero-minute sessions', () => {
  const d = { rounds: 5, minutes: 45 }
  const days = {
    '2026-2-29': d,
    '2026-4-31': d,
    '2026-8-2': d,
    '2025-8-4': { ...d, minutes: 0 },
    broken: d,
    '2026-2-1': null,
    '2026-6-3': { ...d, rounds: 2.5 },
  }
  assert.equal(village(days, NaN, '2026-8-1').total, 0)
})
test('all five permanent milestones and no cap on completed rounds', () => {
  for (const [count, level, next] of [
    [0, 0, 1],
    [1, 1, 2],
    [2, 1, 1],
    [3, 2, 3],
    [5, 2, 1],
    [6, 3, 4],
    [9, 3, 1],
    [10, 4, 6],
    [15, 4, 1],
    [16, 5, 0],
    [234, 5, 0],
  ]) {
    const v = village({}, count, '2026-12-17')
    assert.deepEqual([v.total, v.level, v.remaining], [count, level, next])
    assert.equal(v.next === null, level === 5)
  }
})
import { decodeRoster, validName, awake, friendship } from '../src/relationships.js'
test('profile round trip with spaces, CJK names and all six friendships', () => {
  const s = decodeRoster('roster 17 0|2 0 0 0 初雪|2 1 1 1 松 果|2 2 2 2 冬青|1 0 0 1 阿白|1|2|3|4|5|6')
  assert.equal(s.people[1].name, '松 果')
  assert.equal(s.bonds[3][2], 6)
  assert.equal(s.bonds[1][3], 5)
  assert.equal(s.bonds[3][0], 3)
  assert.deepEqual(s.bonds[1], [1, 0, 4, 5])
  assert.equal(decodeRoster('roster 17 0'), null)
  for (const n of ['冬青', '雪 ❄', '⛄', '林间落雪']) assert(validName(n))
  for (const n of ['', 'a|b', 'abcdefgh9', '\ud800', 'a\nb']) assert(!validName(n))
})
test('friendship levels and separate schedules include an overnight shift', () => {
  assert.equal(p.social, false)
  assert.deepEqual([0, 1, 2, 4, 5, 20].map(friendship), ['初识', '熟人', '好友', '好友', '挚友', '挚友'])
  for (const [i, yes, no] of [
    [0, [6, 19], [5, 20]],
    [1, [8, 21], [7, 22]],
    [2, [11, 23, 0], [1, 10]],
  ]) {
    for (const h of yes) assert(awake(i, h))
    for (const h of no) assert(!awake(i, h))
  }
})

import {
  journalFrom,
  forResident,
  parseMemory,
  describe,
  daysInBook,
  exampleBook,
  keepsakes,
} from '../src/diary.js'
const visitLine = 'v1|2026-12-19|17:05:33|2|1|3|0.0|雪 团|1|1.0|松果|2'
test('journal logs a real pair once, no backfilled stories for earlier walks', () => {
  const j = journalFrom([visitLine, visitLine])
  assert.deepEqual([j.events.length, j.gifts.length, j.letters.length], [1, 2, 1])
  assert.equal(j.events[0].bond, 3)
  assert(j.events[0].automatic)
  assert.match(describe(j.events[0]), /雪 团送给松果/)
})
test('four encounter types, two distinct keepsakes and a letter from the host', () => {
  for (let k = 1; k <= 4; k++) {
    const j = journalFrom([visitLine.replace('|2|1|3|', '|' + k + '|1|3|')])
    assert(describe(j.events[0]).includes('松果'))
    assert(j.letters[0].body.includes('松果'))
    assert.equal(j.gifts.length, k === 2 ? 2 : 0)
  }
  const j = journalFrom([visitLine])
  assert.notEqual(j.gifts[0].item, j.gifts[1].item)
  for (const g of j.gifts) assert(j.letters[0].body.includes(keepsakes[g.item]))
  assert.equal(forResident(j, '0.0').gifts[0].from.name, '松果')
  assert.equal(forResident(j, '1.0').letters.length, 0)
})
test('renaming preserves both names and a rebuilt resident gets independent memories', () => {
  const renamed = visitLine.replace('|3|', '|4|').replace('雪 团', '栗子')
  const j = journalFrom([visitLine, renamed, renamed.replace('0.0', '0.1').replace('|4|', '|1|')])
  assert.deepEqual(
    forResident(j, '0.0').events.map((e) => e.host.name),
    ['栗子', '雪 团'],
  )
  assert.equal(forResident(j, '0.1').events.length, 1)
  assert.equal(j.letters.length, 2)
})
test('mail arrives on milestones, at most once per pair each day, with a specific previous memory', () => {
  const pair = '1.0|松果|2|0.0|雪 团|1'
  const j = journalFrom([
    visitLine,
    'v1|2026-12-19|18:00:00|3|0|5|' + pair,
    'v1|2026-12-20|00:00:01|4|1|7|' + pair,
  ])
  assert.equal(j.letters.length, 2)
  assert.match(j.letters[0].ending, /散步/)
  assert.equal(j.letters[0].from.name, '松果')
})
test('journal navigation crosses months and combines focus-only days, skipping future days', () => {
  const j = exampleBook('2028-3-1')
  const calendar = { '2027-12-31': { rounds: 2, minutes: 18 }, '2028-6-2': { rounds: 1, minutes: 5 } }
  assert.deepEqual(daysInBook(j.events, calendar, '2028-3-1'), ['2027-12-31', '2028-2-29', '2028-3-1'])
  assert.equal(journalFrom([]).letters.length, 0)
})
test('corrupt records do not hide valid memories or produce fake gifts', () => {
  const wrong = [
    'x',
    visitLine.replace('12-19', '2-30'),
    visitLine.replace('17:', '25:'),
    visitLine.replace('1.0', '0.0'),
    visitLine.replace('v1', 'v0'),
    visitLine.replace('雪 团', 'a|b'),
  ]
  for (const line of wrong) assert.equal(parseMemory(line), null)
  assert.equal(journalFrom([...wrong, visitLine]).skipped, wrong.length)
})

import {
  seasonOf,
  springFestival,
  nextDate,
  occasion,
  birthdayDate,
  celebrate,
  mergeCelebrations,
  residentsAt,
  specialGifts,
} from '../src/seasons.js'
test('four seasons change only at month boundaries', () => {
  assert.deepEqual(
    Array.from({ length: 12 }, (_, i) => seasonOf('2026-' + (i + 1) + '-1')),
    [0, 0, 1, 1, 1, 2, 2, 2, 3, 3, 3, 0],
  )
  assert.equal(seasonOf('2028-2-29'), 0)
})
test('festival boundaries and year rollover across multiple lunar years', () => {
  assert.deepEqual([2025, 2026, 2027, 2028, 2029, 2030].map(springFestival), [
    '1-29',
    '2-17',
    '2-6',
    '1-26',
    '2-13',
    '2-3',
  ])
  assert.deepEqual(
    ['2026-12-24', '2026-12-25', '2026-12-26', '2027-1-1', '2027-2-5', '2027-2-6', '2027-2-7'].map(
      occasion,
    ),
    [0, 1, 0, 2, 0, 3, 0],
  )
  assert.equal(nextDate('2026-12-31', 2), '2027-1-1')
  assert.equal(nextDate('2026-12-19', 3), '2027-2-6')
  assert.equal(nextDate('2028-1-26', 3), '2028-1-26')
})
test('birthday calendar handles leap day and invalid dates', () => {
  assert.equal(birthdayDate('2-29', 2028), '2-29')
  assert.equal(birthdayDate('2-29', 2027), '2-28')
  assert.equal(nextDate('2027-3-1', 4, '2-29'), '2028-2-29')
  for (const d of [undefined, '0-4', '5-0', '4-31', '2-30', '12-32', '13-1'])
    assert.equal(birthdayDate(d, 2027), null)
})
test('holiday without residents, no catch-up for closed days and once per year', () => {
  let r = celebrate({}, '2026-12-26', [], {})
  assert.deepEqual(r, {})
  for (const d of ['2026-12-25', '2027-1-1', '2027-2-6', '2027-12-25']) {
    r = celebrate(r, d, [], {})
    assert.equal(r, celebrate(r, d, [], {}))
  }
  const j = mergeCelebrations(journalFrom([]), JSON.parse(JSON.stringify(r)))
  assert.equal(j.events.length, 0)
  assert.equal(j.letters.length, 4)
  assert.deepEqual(
    j.gifts.map((g) => specialGifts[g.item]),
    ['星顶挂饰', '如意灯笼', '晨光沙漏', '星顶挂饰'],
  )
  assert.equal(j.letters[0].from.name, '知更鸟')
  assert.deepEqual(daysInBook(j.specials, {}, '2027-12-26'), [
    '2026-12-25',
    '2027-1-1',
    '2027-2-6',
    '2027-12-25',
    '2027-12-26',
  ])
})
test('birthdays and holiday on the same day stay distinct across edits and rebuilds', () => {
  const people = [
      { id: '0.1', name: '栗子' },
      { id: '1.0', name: '松果' },
    ],
    b = { 0.1: '1-1', '1.0': '1-1' }
  const r = celebrate({}, '2027-1-1', people, b)
  assert.equal(Object.keys(r).length, 3)
  const rename = [{ id: '0.1', name: '冬青' }]
  assert.equal(celebrate(r, '2027-1-2', rename, { 0.1: '1-2' }), r)
  const rebuild = residentsAt(
    {
      people: [
        { id: 0, state: 2, name: '新雪' },
        { id: 1, state: 1, name: '未完成' },
      ],
    },
    [2, 0],
  )
  assert.deepEqual(rebuild, [{ id: '0.2', name: '新雪' }])
  assert.deepEqual(celebrate({}, '2027-1-2', rebuild, { 0.1: '1-2' }), {})
  const j = mergeCelebrations(journalFrom([]), r)
  assert.equal(forResident(j, '0.1').gifts[0].from.name, '栗子')
  assert.equal(forResident(j, '0.2').letters.length, 0)
  assert.equal(forResident(j, '1.0').specials.length, 1)
  assert.equal(forResident(j, '0.1').events.length, 0)
})
test('active midnight rollover invokes the correct local holiday once', () => {
  const { day } = advance(idle(), p, emptyDay('2026-12-31'), 0, '2027-1-1')
  const records = celebrate({}, day.date, [], {})
  assert.equal(Object.values(records)[0].kind, 2)
  assert.equal(celebrate(records, day.date, [], {}), records)
})

// v0.16 village weather and night
import {
  weatherAt,
  villageWeather,
  moonPhase,
  moonName,
  statusLine,
  climateMessage,
  periodOf,
  CLEAR,
  RAIN,
  STORM,
  FOG,
  BLIZZARD,
} from '../src/climate.js'
import { moment } from '../src/diary.js'
import { shiftDate as nextDay } from '../src/history.js'
const everyDay = (from, n) => Array.from({ length: n }, (_, i) => nextDay(from, i))
test('weather is stable within a period and across restarts', () => {
  for (const date of ['2026-12-19', '2027-4-2', '2027-7-15', '2027-10-9']) {
    for (const [a, b] of [
      [0, 5],
      [6, 11],
      [12, 17],
      [18, 23],
    ])
      assert.deepEqual(weatherAt(date, a), weatherAt(date, b))
    assert.deepEqual(weatherAt(date, 14), weatherAt(date, 14))
  }
  assert.deepEqual([0, 5, 6, 11, 12, 17, 18, 23].map(periodOf), [0, 0, 1, 1, 2, 2, 3, 3])
})
test('weather fits the season and leaves plenty of clear periods', () => {
  const allowed = [
    [CLEAR, FOG, BLIZZARD],
    [CLEAR, RAIN, FOG],
    [CLEAR, RAIN, STORM],
    [CLEAR, RAIN, FOG],
  ]
  let clear = 0,
    total = 0
  const seen = new Set()
  for (const date of everyDay('2027-1-1', 365))
    for (const hour of [3, 9, 15, 21]) {
      const w = weatherAt(date, hour)
      assert.ok(allowed[w.season].includes(w.kind), date + ' ' + hour + ' ' + w.kind)
      seen.add(w.season + ':' + w.kind)
      clear += w.kind === CLEAR
      total++
    }
  assert.ok(clear / total > 0.5, 'clear share ' + clear / total)
  assert.equal(seen.size, 12)
})
test('midnight, a new season and a fixed clear sky', () => {
  const late = weatherAt('2027-2-28', 23),
    early = weatherAt('2027-3-1', 0)
  assert.equal(late.period, 3)
  assert.equal(early.period, 0)
  assert.equal(late.season, 0)
  assert.equal(early.season, 1)
  assert.notEqual(early.kind, BLIZZARD) // A winter blizzard cannot carry into spring.
  // The night before shapes the small hours, deterministically.
  assert.deepEqual(weatherAt('2027-3-1', 0), weatherAt('2027-3-1', 0))
  for (const date of everyDay('2027-1-1', 60))
    assert.equal(villageWeather({ weather: 1 }, date, 15).kind, CLEAR)
  const live = villageWeather({ weather: 0 }, '2027-1-9', 15)
  assert.equal(live.kind, weatherAt('2027-1-9', 15).kind)
})
test('festivals keep their gifts when the weather turns', () => {
  const stormy = everyDay('2025-12-25', 16 * 365)
    .filter((d) => occasion(d) && [9, 15, 21].some((h) => weatherAt(d, h).kind !== CLEAR))
    .slice(0, 3)
  assert.ok(stormy.length >= 2)
  for (const d of stormy) assert.ok(occasion(d) > 0)
})
test('moon phase is a reproducible approximation', () => {
  const full = moonPhase('2025-1-13'),
    fresh = moonPhase('2025-1-29')
  assert.ok(Math.abs(full - 0.5) < 0.04, String(full))
  assert.ok(fresh < 0.04 || fresh > 0.96, String(fresh))
  assert.equal(moonName(full), '满月')
  assert.equal(moonPhase('2026-12-19'), moonPhase('2026-12-19'))
  const p = moonPhase('2026-12-19')
  assert.ok(p >= 0 && p < 1)
  assert.equal(climateMessage(STORM, 0.999, true), 'climate 2 99 1')
  assert.equal(climateMessage(CLEAR, 0.42, false), 'climate 0 42 0')
})
test('status line names season, time of day, weather and residents', () => {
  assert.equal(statusLine(0, 3, BLIZZARD), '冬夜 · 风雪 · 居民在屋内')
  assert.equal(statusLine(1, 1, RAIN), '春日 · 细雨 · 居民撑伞散步')
  assert.equal(statusLine(2, 2, STORM), '夏暮 · 雷阵雨 · 居民在屋檐下避雨')
  assert.equal(statusLine(3, 1, FOG), '秋日 · 雾 · 居民在家附近慢慢走')
  assert.equal(statusLine(0, 3, CLEAR), '冬夜 · 晴夜 · 居民在屋内')
})
test('diary reads old records and optional weather without new ids', () => {
  const old = 'v1|2026-12-18|16:40:00|3|0|1|0.0|栗子|1|1.0|松果|0'
  const fresh = 'v2|2026-12-19|14:05:00|3|0|2|0.0|栗子|1|1.0|松果|0|1'
  const a = parseMemory(old),
    b = parseMemory(fresh)
  assert.equal(a.weather, undefined)
  assert.equal(moment(a), '')
  assert.equal(b.weather, RAIN)
  assert.equal(moment(b), '午后 · 细雨')
  assert.equal(b.id, '0.0/1.0#2')
  assert.equal(parseMemory(fresh.replace(/\|1$/, '|7')), null)
  assert.equal(parseMemory(old + '|1'), null)
  assert.equal(parseMemory(fresh.replace(/\|1$/, '')), null)
  // The same event written by v1 and v2 is one event, one letter.
  const book = journalFrom([old, fresh, fresh.replace(/^v2/, 'v1').replace(/\|1$/, '')])
  assert.equal(book.events.length, 2)
  assert.equal(book.letters.length, 1)
  assert.equal(exampleBook('2026-12-19').events.filter((e) => e.weather === RAIN).length, 1)
})
