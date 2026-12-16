import React, { useEffect, useRef } from 'react'
// The preview uses canvas. Windows draws its desktop layer through Win32.
export function Snow({
  type = 0,
  level = 0,
  phase = 'idle',
  zone = 0,
  small = false,
  contrast = 1,
  preview = false,
}) {
  const ref = useRef(),
    params = useRef()
  params.current = { type, level, phase, zone, contrast }
  useEffect(() => {
    const el = ref.current,
      ctx = el.getContext('2d')
    const rnd = Math.random,
      rand = () => ({ x: rnd(), y: rnd(), k: rnd(), a: rnd() * 7, spin: rnd() - 0.5 })
    const flakes = Array.from({ length: small ? 60 : 510 }, rand)
    let frame = 0,
      prev = 0,
      w = 0,
      h = 0,
      scale = 1
    function size() {
      w = el.clientWidth
      h = el.clientHeight
      scale = Math.min(devicePixelRatio || 1, 2)
      el.width = w * scale
      el.height = h * scale
      ctx.scale(scale, scale)
    }
    const ro = new ResizeObserver(size)
    ro.observe(el)
    size()
    function draw(now) {
      frame = requestAnimationFrame(draw)
      if (!w || !h || now - prev < 33) return
      const { type, level, phase, zone, contrast } = params.current
      const dt = Math.min(0.08, (now - prev) / 1000)
      prev = now
      ctx.clearRect(0, 0, w, h)
      if (zone === 3 || (!small && phase === 'idle')) return
      const dynamic = type === 4
      const f = preview && dynamic ? (now % 15000) / 15000 : level
      const storm = dynamic ? Math.max(0, Math.min(1, (f - 0.34) / 0.31, (0.96 - f) / 0.2)) : 0
      const strength = dynamic ? Math.max(0.17, Math.min(1, 0.17 + f * 1.27, 1 - (f - 0.79) * 3.4)) : 1
      const n = small
        ? [23, 37, 32, 54, Math.max(9, 56 * strength)][type]
        : Math.min(510, Math.ceil(((w * h) / 1000000) * [130, 244, 170, 327, 325 * strength][type]))
      const still = phase === 'pause' || matchMedia('(prefers-reduced-motion: reduce)').matches
      for (let i = 0; i < n; i++) {
        let p = flakes[i],
          r =
            (0.65 + p.k * (dynamic ? 1.65 + strength : type === 1 ? 2.3 : 1.6)) *
              (preview ? 0.88 : small ? 0.69 : 1) +
            0.16 * contrast
        if (!still) {
          p.a += dt * p.spin * 1.7
          p.y +=
            (dt *
              [31, 49, 159, 93, 39 + 15 * strength + 40 * storm][type] *
              (0.55 + p.k) *
              (small ? 0.62 : 1)) /
            h
          p.x +=
            (dt *
              ((type === 3 ? 89 : 5 + storm * 112) +
                Math.sin(now * 0.00057) * 10 +
                Math.sin(p.y * 9 + p.a + now * 0.00082) * 14)) /
            w
          if (p.y > 1.01) {
            Object.assign(p, rand())
            p.y = -0.01
          }
          if (p.x > 1.01) p.x = -0.01
          if (p.x < -0.01) p.x = 1.01
        }
        if (!small && (phase === 'rest' || phase === 'holding' || (zone === 1 && p.y * h < h - 82)))
          continue
        const edge = [0.8, 1.08, 1.45][contrast] * (small ? 0.87 : 1)
        const rimAlpha = [0.25, 0.55, 0.8][contrast] * (0.72 + 0.28 * p.k)
        if (p.k > 0.82 && (type < 2 || dynamic)) {
          const length = r * (small ? 1.95 : 2.3)
          ctx.save()
          ctx.translate(p.x * w, p.y * h)
          ctx.rotate(p.a)
          ctx.lineCap = 'round'
          ctx.beginPath()
          for (let j = 0; j < 6; j++) {
            ctx.moveTo(0, 0)
            ctx.lineTo(length, 0)
            for (const sign of [-1, 1]) {
              ctx.moveTo(0.48 * length, 0)
              ctx.lineTo(0.73 * length, 0.25 * length * sign)
            }
            ctx.rotate(Math.PI / 3)
          }
          ctx.strokeStyle = 'rgba(57,111,167,' + rimAlpha + ')'
          ctx.lineWidth = small ? 1.8 : 2.5
          ctx.stroke()
          ctx.strokeStyle = 'rgba(255,255,255,.98)'
          ctx.lineWidth = small ? 0.85 : 1.15
          ctx.stroke()
          ctx.restore()
          continue
        }
        ctx.beginPath()
        ctx.ellipse(p.x * w, p.y * h, r, r * (type === 3 ? 2 : 1), -0.67, 0, 2 * Math.PI)
        ctx.strokeStyle = 'rgba(57,111,167,' + rimAlpha + ')'
        ctx.lineWidth = 2 * edge
        ctx.stroke()
        ctx.fillStyle = 'rgba(242,250,255,' + (0.58 + 0.42 * p.k) + ')'
        ctx.fill()
      }
      if (small || !level) return
      function bank(x, y, b, depth) {
        ctx.beginPath()
        ctx.moveTo(x, y)
        for (let j = 0; j <= b; j += 2)
          ctx.lineTo(
            x + j,
            y -
              Math.min(1, j / 9, (b - j) / 9) *
                Math.pow(level, 0.78) *
                depth *
                (0.8 +
                  0.12 * Math.sin(0.039 * j) +
                  0.06 * Math.sin(0.082 * j) +
                  0.035 * Math.cos(0.47 * j)),
          )
        ctx.lineTo(x + b, y)
        ctx.closePath()
        ctx.strokeStyle = '#77a0c5'
        ctx.lineWidth = 1.8
        ctx.stroke()
        ctx.fillStyle = '#f3f9ff'
        ctx.fill()
      }
      bank(0, h, w, 20)
      if (zone !== 1) {
        const panel = document.querySelector('.sheet:not(.concealed)')
        if (panel) {
          const r = panel.getBoundingClientRect()
          bank(r.left + 9, r.top + 1, r.width - 18, 16)
        }
      }
    }
    frame = requestAnimationFrame(draw)
    return () => {
      cancelAnimationFrame(frame)
      ro.disconnect()
    }
  }, [small, preview])
  return <canvas className={small ? 'flakes mini' : 'flakes'} aria-hidden ref={ref} />
}
