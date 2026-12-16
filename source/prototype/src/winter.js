// Counts are cumulative. A completed round earns exactly one unopened parcel.
// Each series of six has the full set without repeats, even across midnight.
export const designs = ['雪夜木屋', '林间初雪', '暖冬雪人', '驯鹿来信', '极光山谷', '北辰星光']
export function album(raw = {}) {
  const count = (n) => (Number.isSafeInteger(n) && n > 0 ? n : 0)
  const earned = count(raw.earned)
  return { earned, opened: Math.min(count(raw.opened), earned) }
}
export function reward(book, signal, demo) {
  return signal === 'rest' && !demo ? { ...book, earned: book.earned + 1 } : book
}
export function unwrap(book) {
  return book.opened < book.earned ? { ...book, opened: book.opened + 1 } : book
}
export const copies = (book, i) => Math.max(0, Math.floor((book.opened + 5 - i) / 6))
const pine =
  '<path fill="#15566a" d="M0 -22L-12 -4H-7L-17 9H-10L-22 24H22L10 9H17L7 -4H12Z"/><path fill="#eefbff" d="M0 -22L-10 -7L0 -12L9 -7Z M-9 -1L-15 7L-4 3L3 6L13 5L7 -2L1 1Z"/>'
const motifs = [
  '<path d="M13 48L43 23L74 48V69H13Z" fill="#ae5140"/><path fill="#5f3340" d="M59 24H66V41H59ZM38 48H49V68H38Z"/><path d="M9 47L43 20L78 47" fill="none" stroke="#f3fcff" stroke-linecap="round" stroke-width="7"/><path d="M21 48H31V58H21ZM55 48H65V58H55Z" fill="#ffda74"/>',
  '<g transform="translate(27 48) scale(.88)">' +
    pine +
    '</g><g transform="translate(54 38) scale(1.36)">' +
    pine +
    '</g>',
  '<circle cx="42" cy="57" r="21" fill="#e1eff5"/><circle cx="42" cy="30" r="15" fill="white"/><path d="M28 40H56M50 42L57 54" fill="none" stroke="#c5393a" stroke-width="6" stroke-linecap="round"/><circle cx="37" cy="28" r="2"/><circle cx="47" cy="28" r="2"/><path d="M43 30L56 34L41 35" fill="#ff8d35"/><path d="M24 22H61M34 17H51" stroke="#182e62" stroke-width="6" stroke-linecap="round"/>',
  '<path d="M34 38L22 25L24 10M23 23L12 21L10 11M51 38L64 25L63 10M63 23L74 19L75 10" fill="none" stroke="#ffe4bc" stroke-width="4" stroke-linecap="round"/><path fill="#cf8756" d="M29 40Q7 40 10 31Q17 27 27 33Q43 23 57 33Q67 26 75 31Q76 40 56 40L55 59H29Z"/><ellipse cx="42" cy="57" rx="15" ry="10" fill="#ffe6c0"/><circle cx="42" cy="53" r="6" fill="#ea444c"/><circle cx="34" cy="42" r="2"/><circle cx="51" cy="42" r="2"/>',
  '<path d="M0 8Q30 58 84 6L84 27Q47 64 0 22Z" fill="#63d9c1"/><path d="M0 18Q35 51 84 18" fill="none" stroke="#c5ffe5" stroke-width="4"/><path fill="#274d7d" d="M0 58L22 32L43 58L60 37L84 56V73H0Z"/><path d="M10 46L22 32L34 47L20 41Z M51 48L60 37L71 47L60 44Z" fill="white"/>',
  '<path d="M42 6L47 29L67 18L55 37L80 41L55 45L68 65L47 53L42 76L37 53L17 65L29 45L5 41L29 37L17 18L37 29Z" fill="#ffda77"/><path d="M42 18L45 38L63 41L45 44L42 61L39 44L21 41L39 38Z" fill="#fff9df"/>',
]
export function stamp(i) {
  const sky = ['#1b437a', '#427787', '#4783b6', '#8e4651', '#233573', '#304376'][i]
  let holes = ''
  for (let x = 5; x < 100; x += 10)
    holes += '<circle cx="' + x + '" cy="0" r="2.4"/><circle cx="' + x + '" cy="110" r="2.4"/>'
  for (let y = 5; y < 110; y += 10)
    holes += '<circle cx="0" cy="' + y + '" r="2.4"/><circle cx="100" cy="' + y + '" r="2.4"/>'
  const svg =
    '<svg width="240" height="264" viewBox="0 0 100 110" xmlns="http://www.w3.org/2000/svg"><defs><mask id="cut"><rect width="100" height="110" fill="white"/><g fill="black">' +
    holes +
    '</g></mask></defs><g mask="url(#cut)"><path fill="#fff9e9" d="M0 0H100V110H0Z"/><g transform="translate(8 8)"><rect width="84" height="94" fill="' +
    sky +
    '"/><circle cx="67" cy="14" r="7" fill="#ffe6a0"/>' +
    Array.from(
      { length: 26 },
      (_, k) =>
        '<circle cx="' +
        (3 + ((k * k * 7 + k * 19) % 78)) +
        '" cy="' +
        (3 + ((k * 11) % 53)) +
        '" fill="white" opacity=".78" r="' +
        ((k % 2) + 0.85) +
        '"/>',
    ).join('') +
    motifs[i] +
    '<path d="M0 65Q18 60 42 66T84 61V75H0Z" fill="#edf9ff"/><path d="M6 84H17M11.5 78.5V89.5M8 80L15 88M8 88L15 80" stroke="#fff4da" stroke-width="1.5"/><path d="M23 84H48" stroke="#d9ebf4" stroke-width="1"/><text x="77" y="90" text-anchor="end" font-family="Georgia,serif" font-weight="bold" font-size="16" fill="white">0' +
    (i + 1) +
    '</text></g></g></svg>'
  return 'data:image/svg+xml;charset=utf-8,' + encodeURIComponent(svg)
}
export const stamps = designs.map((_, i) => stamp(i))
