// All ambient tracks are synthesized locally. No microphone or media permissions.
let ctx,
  tracks = []
export function ready() {
  if (!window.AudioContext) return
  if (!ctx) {
    try { ctx = new AudioContext() } catch { return }
  }
  if (ctx.state === 'suspended') ctx.resume().catch(() => {})
}
function makeTrack(i) {
  const gain = ctx.createGain(),
    filter = ctx.createBiquadFilter()
  gain.gain.value = 0
  gain.connect(ctx.destination)
  const rate = ctx.sampleRate,
    b = ctx.createBuffer(1, rate * 8, rate),
    data = b.getChannelData(0)
  let wash = 0,
    spark = 0
  for (let j = 0; j < data.length; j++) {
    const z = Math.random() * 2 - 1
    wash = 0.989 * wash + 0.011 * z
    spark = Math.random() < 0.00036 ? Math.random() : spark * 0.968
    data[j] = i === 0 ? z * 0.28 : i === 1 ? wash * 1.5 + spark * z * 0.82 : wash * 2.3
  }
  const src = ctx.createBufferSource()
  src.buffer = b
  src.loop = true
  filter.type = i === 2 ? 'bandpass' : 'lowpass'
  filter.frequency.value = [1500, 2600, 360][i]
  filter.Q.value = 0.5
  src.connect(filter)
  filter.connect(gain)
  src.start()
  if (i === 2) {
    const lfo = ctx.createOscillator(),
      amp = ctx.createGain()
    lfo.frequency.value = 0.097
    amp.gain.value = 155
    lfo.connect(amp).connect(filter.frequency)
    lfo.start()
  }
  return { src, gain }
}
export function mix(levels, on) {
  if (!ctx) return
  levels.forEach((l, i) => {
    if (!tracks[i] && on && l) tracks[i] = makeTrack(i)
    if (tracks[i]) tracks[i].gain.gain.setTargetAtTime(on ? l * 0.0045 : 0, ctx.currentTime, 0.26)
  })
}
export function ring() {
  if (!ctx) return
  ;[659.25, 987.77].forEach((hz, i) => {
    const a = ctx.createOscillator(),
      g = ctx.createGain(),
      s = ctx.currentTime + i * 0.2
    a.frequency.value = hz
    g.gain.setValueAtTime(0, s)
    g.gain.linearRampToValueAtTime(0.08, s + 0.025)
    g.gain.exponentialRampToValueAtTime(0.0001, s + 1.7)
    a.connect(g).connect(ctx.destination)
    a.start(s)
    a.stop(s + 1.8)
  })
}
