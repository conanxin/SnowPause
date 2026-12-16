import { test } from 'node:test'
import assert from 'node:assert/strict'
import {
  defaults as p,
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
