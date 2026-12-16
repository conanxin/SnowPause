import { readFileSync as read, writeFileSync as write, readdirSync } from 'node:fs'
const d = 'prototype/dist/client/assets/',
  names = readdirSync(d),
  one = (ext) => read(d + names.find((p) => p.endsWith(ext)), 'utf8')
let css = one('.css'),
  js = one('.js')
if (/<\/script/i.test(js)) js = js.replace(/<\/script/gi, '<\\/script')
const body =
  '<!doctype html><html lang="zh-CN"><head><meta charset="UTF-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>雪间 · SnowPause</title><style>' +
  css +
  '</style></head><body><div id="root"></div><script type="module">' +
  js +
  '</script></body></html>'
write('SnowPause.html', body)
