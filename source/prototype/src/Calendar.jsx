import React, { useState, useEffect, useRef, useMemo } from 'react'
import { CaretLeft, CaretRight, DownloadSimple, Play, Stop } from '@phosphor-icons/react'
import { dateSeed, monthGrid, shiftMonth, sampleWeek, weekOf, shiftDate, lightSequence } from './history'
import { loadArt, paintWeek, weekdays, shortDate, spanLabel } from './weekCard'

// Re-create a scene from the date instead of storing an image for every day.
// A session adds a star and the accumulated minutes change the snowy shore.
function paint(canvas, key, { rounds, minutes }) {
  const ctx = canvas.getContext('2d')
  let seed = dateSeed(key)
  function rand() {
    seed = (Math.imul(seed, 1664525) + 1013904223) >>> 0
    return seed / 4294967296
  }
  const palette = [
    ['#091c4a', '#496dad', '#f6bdb1'],
    ['#19274b', '#43768a', '#f6cb92'],
    ['#201e4c', '#74659d', '#f7b39d'],
    ['#092c50', '#276d98', '#c1ebf4'],
  ][seed % 4]
  ctx.setTransform(3, 0, 0, 3, 0, 0)
  const gradient = (x, y, u, v, ...stops) => {
    let g = ctx.createLinearGradient(x, y, u, v)
    stops.forEach((col, i) => g.addColorStop(i / (stops.length - 1), col))
    return g
  }
  function circle(x, y, r, c) {
    ctx.fillStyle = c
    ctx.beginPath()
    ctx.arc(x, y, r, 0, Math.PI * 2)
    ctx.fill()
  }
  function shape(col, ...points) {
    ctx.fillStyle = col
    ctx.beginPath()
    for (let i = 0; i < points.length; i += 2) ctx.lineTo(points[i], points[i + 1])
    ctx.closePath()
    ctx.fill()
  }
  function light(x, y, r) {
    const g = ctx.createRadialGradient(x, y, 0, x, y, r)
    g.addColorStop(0, '#fff4b2c0')
    g.addColorStop(1, '#ffcb8200')
    circle(x, y, r, g)
  }
  function pine(x, y, h, dark) {
    for (let i = 3; i >= 0; i--) {
      const a = y - h + h * i * 0.18,
        b = a + h * 0.45,
        w = h * (0.104 + i * 0.038)
      shape(dark, x, a, x - w, b, x, b - 3, x + w, b)
      shape(
        '#cde8fa',
        x,
        a,
        x - 0.7 * w,
        b - h * 0.11,
        x - 0.24 * w,
        b - h * 0.175,
        x,
        b - h * 0.165,
        x + 0.32 * w,
        b - h * 0.12,
      )
    }
  }
  ctx.fillStyle = gradient(0, 0, 0, 126, ...palette)
  ctx.fillRect(0, 0, 480, 180)
  for (let i = 0; i < 97; i++) circle(rand() * 480, rand() * 92, 0.25 + rand() * 0.65, '#ffffffaa')
  const moonX = 264 + rand() * 130,
    moonY = 25 + rand() * 25
  light(moonX, moonY, 32)
  circle(moonX, moonY, 10.4, '#ffefc3')
  for (let i = 0; i < Math.min(rounds, 20); i++) {
    let x = 181 + rand() * 284,
      y = 12 + rand() * 46
    light(x, y, 8)
    shape(
      '#fff0ba',
      x,
      y - 5,
      x + 1,
      y - 1,
      x + 4,
      y,
      x + 1,
      y + 1,
      x,
      y + 5,
      x - 1,
      y + 1,
      x - 4,
      y,
      x - 1,
      y - 1,
    )
  }
  // Keep the mountain outlines stable after another round.
  seed = dateSeed(key) ^ 7371
  for (let i = 0; i < 2; i++) {
    for (let x = -80; x < 530; x += 45 + rand() * 39) {
      let peak = 60 + i * 20 + rand() * 38,
        w = 76 + rand() * 80
      shape(i ? '#375781' : '#6683ad', x - w, 149, x, peak, x + w, 149)
      shape(
        i ? '#8caccc' : '#ccd9ee',
        x - w * 0.5,
        (peak + 149) * 0.5,
        x,
        peak,
        x + w * 0.53,
        peak + (149 - peak) * 0.53,
        x + w * 0.22,
        peak + 14,
        x + w * 0.19,
        peak + 17,
        x + w * 0.09,
        peak + 9,
        x,
        peak + 5,
      )
    }
  }
  for (let x = -2; x < 491; x += 4 + rand() * 6) pine(x, 128 + 4 * rand(), 8 + rand() * 32, '#214469')
  ctx.fillStyle = gradient(0, 123, 0, 180, '#f3f7fc', '#84aacf')
  ctx.fillRect(0, 123, 480, 57)
  for (let i = 0; i < 62; i++) {
    ctx.fillStyle = '#ffffff56'
    ctx.fillRect(rand() * 480, 126 + rand() * 53, 4 + rand() * 25, 0.8)
  }
  let depth = Math.min(9, minutes / 12)
  ctx.fillStyle = '#dcecf9'
  ctx.beginPath()
  ctx.moveTo(0, 127 - depth)
  ctx.bezierCurveTo(195, 110, 275, 180 - depth, 480, 121 - depth)
  ctx.lineTo(480, 180)
  ctx.lineTo(0, 180)
  ctx.fill()
  const hut = 325 + rand() * 67
  ctx.fillStyle = '#813f32'
  ctx.fillRect(hut - 27, 108, 54, 28)
  shape('#683438', hut - 30, 110, hut - 8, 87, hut + 10, 110)
  shape('#415370', hut - 8, 87, hut + 14, 87, hut + 33, 110, hut + 11, 110)
  shape(
    '#f7fbff',
    hut - 35,
    107,
    hut - 9,
    83,
    hut + 16,
    83,
    hut + 35,
    106,
    hut + 9,
    106,
    hut - 9,
    91,
    hut - 29,
    110,
  )
  ctx.fillStyle = '#2f324c'
  ctx.fillRect(hut - 13, 115, 9, 21)
  for (const x of [-19, 4, 18]) {
    light(hut + x, 120, 12)
    ctx.fillStyle = '#ffdf79'
    ctx.fillRect(hut + x - 3, 116, 6, 8)
  }
  for (const x of [25, 65, 102, 141, 420, 450, 475]) pine(x, 150 + rand() * 29, 34 + rand() * 62, '#123553')
  ctx.fillStyle = gradient(0, 0, 204, 0, '#071d46bb', '#0f274e00')
  ctx.fillRect(0, 0, 210, 180)
  ctx.fillStyle = '#f6fbff'
  ctx.font = 'bold 15px "Segoe UI",sans-serif'
  ctx.fillText(
    key
      .split('-')
      .map((n) => n.padStart(2, '0'))
      .join('  /  '),
    20,
    30,
  )
  ctx.font = 'bold 34px "Segoe UI",sans-serif'
  ctx.fillText(String(minutes), 18, 72)
  ctx.font = '15px "Segoe UI",sans-serif'
  ctx.fillText('min   ·   ' + rounds + ' 轮', 25 + String(minutes).length * 19, 71)
}
export function Calendar({ days, today, weekly, send, available, lights }) {
  const [key, setKey] = useState(today)
  const [sample, setSample] = useState(false),
    [pickedSample, setPickedSample] = useState(4)
  const [download, setDownload] = useState(null),
    [error, setError] = useState('')
  const [playing, setPlaying] = useState(null),
    [blocked, setBlocked] = useState(false)
  const ref = useRef()
  const demo = sample && weekly
  const [year, month, date] = key.split('-').map(Number)
  const { dates, offset, active, minutes, rounds } = monthGrid(year, month, days)
  const present = today.split('-').slice(0, 2).join('-') === year + '-' + month
  const week = useMemo(() => (demo ? sampleWeek() : weekOf(key, days, today)), [demo, key, days, today])
  const chosen = demo ? week.dates[pickedSample] : dates[date - 1]
  const track = week.dates.filter((d) => d.rounds)
  const displayed = playing?.day || chosen
  const tag = weekly
    ? (demo ? 'sample' : week.monday) +
      '-' +
      week.dates.map((d) => (d.future ? 'f' : d.rounds + '_' + d.minutes)).join('-')
    : key + '_' + chosen.rounds + '_' + chosen.minutes
  const url = download?.tag === tag ? download.url : null
  const canReplay = !!send && lights && available
  const stop = () => {
    if (playing) send('recap stop')
    setPlaying(null)
    setBlocked(false)
  }
  function pick(k) {
    stop()
    if (demo) setPickedSample(week.dates.findIndex((d) => d.key === k))
    else setKey(k)
  }
  function startReplay(sequence) {
    if (!sequence.length || !canReplay) return
    setBlocked(false)
    setPlaying({ sequence, day: sequence[0] })
    send('recap ' + lightSequence(sequence))
  }
  useEffect(() => {
    if (!send) return
    const host = window.chrome.webview
    const onMessage = ({ data }) => {
      if (typeof data !== 'string' || !data.startsWith('recap ')) return
      const n = Number(data.slice(6))
      setBlocked(n < 0)
      setPlaying((p) => (p && n > 0 && n <= p.sequence.length ? { ...p, day: p.sequence[n - 1] } : null))
    }
    host.addEventListener('message', onMessage)
    return () => {
      host.removeEventListener('message', onMessage)
      send('recap stop')
    }
  }, [send])
  useEffect(() => {
    setSample(false)
    setPlaying(null)
    setBlocked(false)
    if (send) send('recap stop')
  }, [weekly, send])
  useEffect(() => {
    const cv = ref.current
    let canceled = false,
      created = ''
    setError('')
    setDownload(null)
    async function redraw() {
      if (weekly) {
        const img = await loadArt()
        if (canceled) return
        paintWeek(cv, week, demo, img)
      } else paint(cv, key, chosen)
      if (weekly ? !week.active : !chosen.rounds) return
      cv.toBlob((b) => {
        if (canceled) return
        if (!b) {
          setError('未能生成 PNG，请重新打开日历。')
          return
        }
        created = URL.createObjectURL(b)
        setDownload({ tag, url: created })
      }, 'image/png')
    }
    redraw().catch(() => {
      if (!canceled) setError('未能绘制雪景，请重新打开日历。')
    })
    return () => {
      canceled = true
      if (created) URL.revokeObjectURL(created)
    }
  }, [tag, weekly])
  if (weekly) {
    const selected = week.dates.find((d) => d.key === displayed.key)
    const peak = week.dates[week.brightest]
    function changeWeek(by) {
      stop()
      const next = shiftDate(key, 7 * by)
      setKey(weekOf(next, days, today).dates.find((d) => d.key === next).future ? today : next)
    }
    const hint =
      error ||
      (playing
        ? '桌面回放中 · ' +
          (playing.sequence.indexOf(playing.day) + 1) +
          ' / ' +
          playing.sequence.length +
          '　切换日期可停止'
        : blocked
          ? '暂时无法回放，请退出全屏或稍后再试。'
          : demo
            ? '这是示例数据，不会写入你的日历。'
            : !peak
              ? '这一周还没有完成记录。可以先看看示例周。'
              : !available && send
                ? '专注或玩雪结束后，就可以在桌面回放。'
                : !lights && send
                  ? '打开「布置冬景」里的灯光与炊烟后，可在桌面回放。'
                  : '点柱状图查看当天。村庄按这一周最多的单日轮数点灯。')
    return (
      <div className="calendar weekly">
        <div className="month weekRange">
          <button aria-label="上一周" disabled={demo} onClick={() => changeWeek(-1)}>
            <CaretLeft />
          </button>
          <strong>
            {demo
              ? '示例周'
              : week.current
                ? '本周'
                : shortDate(week.monday) + ' — ' + shortDate(week.sunday)}
          </strong>
          <button aria-label="下一周" disabled={demo || week.current} onClick={() => changeWeek(1)}>
            <CaretRight />
          </button>
          <span />
          {(!week.current || demo) && (
            <button
              className="homeDate"
              onClick={() => {
                stop()
                setSample(false)
                setKey(today)
              }}
            >
              回到本周
            </button>
          )}
        </div>
        <div className="weekFigure">
          <canvas
            ref={ref}
            width={1440}
            height={1080}
            aria-label={
              (demo ? '示例周 ' : '') +
              spanLabel(week) +
              '，专注 ' +
              week.minutes +
              ' 分钟，' +
              week.rounds +
              ' 轮，' +
              week.active +
              ' 天'
            }
          />
          <div className="weekDays">
            {week.dates.map((d) => (
              <button
                key={d.key}
                disabled={d.future}
                onClick={() => pick(d.key)}
                aria-pressed={d.key === displayed.key}
                aria-label={d.key + ' · ' + (d.future ? '未到' : d.minutes + ' 分钟，' + d.rounds + ' 轮')}
                title={d.future ? '未到' : d.minutes + ' 分钟 · ' + d.rounds + ' 轮'}
              />
            ))}
          </div>
        </div>
        <div className="weekInfo" aria-live="polite">
          <b>
            周{weekdays[selected?.index]}　{shortDate(displayed.key)}
          </b>
          {displayed.rounds
            ? ' · ' + displayed.rounds + ' 轮 · ' + displayed.minutes + ' 分钟'
            : '　暂无记录'}
          {send && !!displayed.rounds && !playing && (
            <button disabled={!canReplay} onClick={() => startReplay([chosen])}>
              <Play weight="fill" />
              回放当天
            </button>
          )}
        </div>
        <p className="weekTip">{hint}</p>
        <div className="weekActions">
          {send && (
            <button
              disabled={!playing && (!canReplay || !week.active)}
              onClick={() => (playing ? stop() : startReplay(track))}
            >
              {playing ? <Stop weight="fill" /> : <Play weight="fill" />}
              {playing ? '停止回放' : '回放一周'}
            </button>
          )}
          {url ? (
            <a href={url} download={'雪间-一周灯火-' + (demo ? '示例-' : '') + week.monday + '.png'}>
              <DownloadSimple />
              保存周报
            </a>
          ) : (
            <button disabled>
              <DownloadSimple />
              保存周报
            </button>
          )}
          <button
            className="demoOnly"
            onClick={() => {
              stop()
              setPickedSample(4)
              setSample(!demo)
            }}
          >
            {demo ? '退出示例' : '示例周'}
          </button>
        </div>
      </div>
    )
  }
  return (
    <div className="calendar">
      <canvas aria-label={key + ' 专注 ' + chosen.minutes + ' 分钟'} ref={ref} width={1440} height={540} />
      <div className="month">
        <button aria-label="上个月" onClick={() => pick(shiftMonth(key, -1))}>
          <CaretLeft />
        </button>
        <strong>
          {year} 年 {month} 月
        </strong>
        <button
          disabled={present}
          aria-label="下个月"
          onClick={() => {
            const next = shiftMonth(key, 1)
            pick(
              next.split('-').slice(0, 2).join('-') === today.split('-').slice(0, 2).join('-') &&
                +next.split('-')[2] > +today.split('-')[2]
                ? today
                : next,
            )
          }}
        >
          <CaretRight />
        </button>
        {key !== today && (
          <button className="homeDate" onClick={() => pick(today)}>
            今天
          </button>
        )}
        <span>
          {active} 天 · {rounds} 轮 · {minutes} 分钟
        </span>
      </div>
      <div className="dates">
        {[...'一二三四五六日'].map((x) => (
          <span key={x}>{x}</span>
        ))}
        {dates.map((d, i) => (
          <button
            key={d.key}
            style={!i ? { gridColumnStart: offset + 1 } : undefined}
            disabled={present && i + 1 > Number(today.split('-')[2])}
            aria-pressed={d.key === key}
            aria-label={d.key + ' · ' + d.minutes + ' 分钟'}
            className={(d.key === today ? 'now ' : '') + (d.rounds ? 'logged' : '')}
            onClick={() => pick(d.key)}
          >
            {i + 1}
            {d.rounds > 0 && <i style={{ width: Math.min(21, 4 + d.rounds * 3) }} />}
          </button>
        ))}
      </div>
      <div className="calendarBottom">
        <span>
          {error ||
            (blocked
              ? '请退出全屏后重试'
              : chosen.rounds
                ? month + ' 月 ' + date + ' 日 · ' + chosen.rounds + ' 轮 · ' + chosen.minutes + ' 分钟'
                : key === today
                  ? '完成一轮专注，留下今天的雪景'
                  : '这一天没有专注记录')}
        </span>
        {send && !!chosen.rounds && (
          <button
            title={canReplay ? '在桌面重现这一天的冰灯' : '请先结束专注或玩雪，并打开灯光'}
            disabled={!playing && !canReplay}
            onClick={() => (playing ? stop() : startReplay([chosen]))}
          >
            {playing ? '停止回放' : '回放当天'}
          </button>
        )}
        {chosen.rounds && url ? (
          <a href={url} download={'雪间-' + key + '.png'}>
            <DownloadSimple />
            保存雪景
          </a>
        ) : null}
      </div>
    </div>
  )
}
