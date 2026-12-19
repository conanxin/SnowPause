export const natures = ['热情', '贴心', '悠闲']
export const plans = ['串门', '换礼物', '散步']
export const shifts = ['早起', '日常', '晚睡']
export const hours = ['06:00–20:00', '08:00–22:00', '11:00–次日 01:00']
export const awake = (shift, h) =>
  shift === 0 ? h >= 6 && h < 20 : shift === 2 ? h >= 11 || h < 1 : h >= 8 && h < 22
export const friendship = (n) => (n >= 5 ? '挚友' : n >= 2 ? '好友' : n === 1 ? '熟人' : '初识')
export const validName = (s) =>
  s.length > 0 &&
  s.length <= 8 &&
  !/[|\u0000-\u001f\u007f]/.test(s) &&
  Array.from(s).every((c) => c.length === 2 || !/[\ud800-\udfff]/.test(c))
export function decodeRoster(msg) {
  const [header, ...rows] = msg.split('|')
  if (rows.length !== 10) return null
  const [, hour, hidden] = header.split(' ').map(Number)
  const people = rows.slice(0, 4).map((row, id) => {
    const [state, look, nature, shift, ...words] = row.split(' ')
    return { id, state: +state, look: +look, nature: +nature, shift: +shift, name: words.join(' ') }
  })
  const bonds = Array.from({ length: 4 }, () => Array(4).fill(0))
  let k = 4
  for (let a = 0; a < 4; a++)
    for (let b = a + 1; b < 4; b++) {
      bonds[a][b] = bonds[b][a] = Number(rows[k++]) || 0
    }
  return { people, bonds, hour, hidden: !!hidden }
}
