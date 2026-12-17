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
  assert.deepEqual([p.chime,p.bellVolume,p.card],[true,70,1])
})
