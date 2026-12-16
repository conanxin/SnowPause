import React, { useLayoutEffect, useRef, useState, useEffect } from 'react'
import { ArrowLeft, ArrowCounterClockwise, Broom, DownloadSimple, PenNib } from '@phosphor-icons/react'
import { stamps, designs, copies } from './winter'
import winter from './winter.jpg'

// A local height field unites overlapping grooves. Only the brush neighbourhood is shaded.
const W = 1440,
  H = 700
function surface(cv) {
  const ctx = cv.getContext('2d', { alpha: false }),
    z = new Float32Array(W * H),
    light = ctx.createImageData(W, H)
  let seed = 739
  const rand = () => {
    seed = (seed * 16807) % 2147483647
    return seed / 2147483647
  }
  const noise = Float32Array.from(z, () => rand() - 0.5)
  const grain = Float32Array.from(
    z,
    (_, i) =>
      noise[i] * 10 + (noise[i + W] || 0) * 4 + Math.sin((i % W) * 0.018 + Math.sin((i / W) * 0.052)) * 1.6,
  )
  function shade(x0 = 0, y0 = 0, x1 = W, y1 = H) {
    x0 = Math.max(0, Math.floor(x0))
    x1 = Math.min(W, Math.ceil(x1))
    y0 = Math.max(0, Math.floor(y0))
    y1 = Math.min(H, Math.ceil(y1))
    for (let y = y0; y < y1; y++)
      for (let x = x0; x < x1; x++) {
        const j = y * W + x,
          k = j * 4
        const sx = (z[j + 1] || 0) - (z[j - 1] || 0),
          sy = (z[j + W] || 0) - (z[j - W] || 0)
        const m = grain[j] + (sx + sy) * 24 + z[j] * 5 + 4 * (x / W - y / H)
        light.data[k] = 226 + m * 1.15
        light.data[k + 1] = 238 + m
        light.data[k + 2] = 249 + m * 0.67
        light.data[k + 3] = 255
      }
    ctx.putImageData(light, 0, 0, x0, y0, x1 - x0, y1 - y0)
  }
  function indent(cx, cy, r) {
    const reach = r * 1.58
    for (let y = Math.max(1, Math.floor(cy - reach)); y < Math.min(H - 1, cy + reach); y++)
      for (let x = Math.max(1, Math.floor(cx - reach)); x < Math.min(W - 1, cx + reach); x++) {
        const j = y * W + x,
          d = Math.sqrt((cx - x) ** 2 + (cy - y) ** 2) / r + noise[j] * 0.05
        if (d < 1) z[j] = Math.min(z[j], -9 * Math.pow(1 - d * d, 0.74))
        else if (d < 1.52 && z[j] >= 0)
          z[j] = Math.max(z[j], 2.15 * (1 - Math.min(1, Math.abs(d - 1.19) * 3.6)) * (1 + noise[j] * 0.28))
      }
  }
  function line(a, b, r, refresh = true) {
    const dx = b[0] - a[0],
      dy = b[1] - a[1],
      n = Math.max(1, Math.ceil(Math.hypot(dx, dy) / (r * 0.16)))
    for (let i = 0; i <= n; i++) indent(a[0] + (dx * i) / n, a[1] + (dy * i) / n, r)
    if (refresh)
      shade(
        Math.min(a[0], b[0]) - 2 * r,
        Math.min(a[1], b[1]) - 2 * r,
        Math.max(a[0], b[0]) + 2 * r,
        Math.max(a[1], b[1]) + 2 * r,
      )
  }
  function replay(strokes) {
    z.fill(0)
    for (const { points, r } of strokes) points.forEach((q, i) => line(points[i - 1] || q, q, r, false))
    shade()
  }
  return { line, replay }
}
export function Write({ strokes, back, clock, stamp, setStamp, book }) {
  const cv = useRef(),
    engine = useRef(),
    active = useRef(null),
    [count, setCount] = useState(strokes.length),
    [thick, setThick] = useState(false)
  const [card, setCard] = useState(''),
    [busy, setBusy] = useState(false),
    [failure, setFailure] = useState(false)
  useEffect(
    () => () => {
      if (card) URL.revokeObjectURL(card)
    },
    [card],
  )
  useLayoutEffect(() => {
    // Preview replaces the canvas. Bind a fresh height field on every return.
    if (card) return
    active.current = null
    engine.current = surface(cv.current)
    engine.current.replay(strokes)
  }, [card, strokes])
  function point(e) {
    const box = cv.current.getBoundingClientRect()
    return [((e.clientX - box.left) * W) / box.width, ((e.clientY - box.top) * H) / box.height]
  }
  function down(e) {
    if (e.button !== 0 || active.current !== null) return
    cv.current.setPointerCapture(e.pointerId)
    active.current = e.pointerId
    const q = point(e),
      r = thick ? 30 : 16
    strokes.push({ points: [q], r })
    engine.current.line(q, q, r)
    setCount(strokes.length)
  }
  function move(e) {
    if (e.pointerId !== active.current) return
    const s = strokes.at(-1),
      q = point(e)
    engine.current.line(s.points.at(-1), q, s.r)
    s.points.push(q)
  }
  function undo(all) {
    if (active.current !== null) return
    strokes.splice(all ? 0 : -1)
    engine.current.replay(strokes)
    setCount(strokes.length)
  }
  async function postcard() {
    setBusy(true)
    setFailure(false)
    try {
      const out = document.createElement('canvas')
      out.width = W
      out.height = 1210
      const ink = out.getContext('2d')
      const pic = new Image()
      pic.src = winter
      await pic.decode()
      ink.drawImage(pic, 0, -138, W, 720)
      ink.fillStyle = '#e2eef9'
      ink.beginPath()
      ink.moveTo(0, 494)
      ink.bezierCurveTo(550, 458, 1170, 568, 1440, 483)
      ink.lineTo(W, 610)
      ink.lineTo(0, 610)
      ink.fill()
      ink.drawImage(cv.current, 0, 510)
      if (stamp >= 0 && copies(book, stamp)) {
        const printed = new Image()
        printed.src = stamps[stamp]
        await printed.decode()
        ink.save()
        ink.translate(126, 134)
        ink.rotate(-0.105)
        ink.shadowBlur = 12
        ink.shadowOffsetY = 4
        ink.shadowColor = '#00122d66'
        ink.drawImage(printed, -84, -92, 168, 184)
        ink.restore()
      }
      const blob = await new Promise((resolve) => out.toBlob(resolve, 'image/png'))
      if (!blob) throw Error('Unable to encode')
      setCard(URL.createObjectURL(blob))
    } catch {
      setFailure(true)
    } finally {
      setBusy(false)
    }
  }
  if (card)
    return (
      <div className="writeview">
        <div className="write-top">
          <button className="back" onClick={() => setCard('')}>
            <ArrowLeft />
            继续写
          </button>
          <strong>雪地贺卡</strong>
          <button onClick={back}>完成</button>
        </div>
        <div className="paper result">
          <img src={card} alt="已生成的雪地贺卡，可右键另存" />
        </div>
        <div className="tools">
          <span>1440 × 1210　·　PNG</span>
          <a
            className="blue"
            href={card}
            download={'雪间-' + new Date().toLocaleDateString('sv-SE') + '.png'}
          >
            <DownloadSimple />
            下载贺卡
          </a>
        </div>
      </div>
    )
  return (
    <div className="writeview">
      <div className={'write-top' + (book.opened ? ' hasStamps' : '')}>
        <button className="back" onClick={back}>
          <ArrowLeft />
          返回
        </button>
        <strong>雪地写字</strong>
        {book.opened > 0 && (
          <select aria-label="贺卡邮票" value={stamp} onChange={(e) => setStamp(Number(e.target.value))}>
            <option value={-1}>不贴邮票</option>
            {designs.map(
              (label, i) =>
                copies(book, i) > 0 && (
                  <option key={i} value={i}>
                    {label}
                  </option>
                ),
            )}
          </select>
        )}
        <span>{clock || '自由书写'}</span>
      </div>
      <div className="paper">
        <img src={winter} draggable="false" alt="雪夜木屋" />
        {stamp >= 0 && copies(book, stamp) > 0 && (
          <img className="imprint" alt={designs[stamp]} src={stamps[stamp]} />
        )}
        <canvas
          ref={cv}
          width={W}
          height={H}
          aria-label="按住鼠标或手写笔划过雪地"
          onPointerDown={down}
          onPointerMove={move}
          onLostPointerCapture={() => (active.current = null)}
        />
        {!count && <p>按住鼠标，写在雪地上</p>}
      </div>
      <div className="tools">
        <button onClick={() => setThick(!thick)}>
          <PenNib />
          {thick ? '粗笔' : '细笔'}
        </button>
        <button disabled={!count} onClick={() => undo(false)}>
          <ArrowCounterClockwise />
          撤销
        </button>
        <button disabled={!count} onClick={() => undo(true)}>
          <Broom />
          清空
        </button>
        <button className="blue" disabled={busy} onClick={postcard}>
          <DownloadSimple />
          {busy ? '生成中' : failure ? '重新生成' : '生成贺卡'}
        </button>
      </div>
    </div>
  )
}
