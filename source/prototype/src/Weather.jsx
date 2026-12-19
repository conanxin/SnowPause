import React, { useState, useEffect } from 'react'
import { CloudRain, CloudLightning, CloudFog, CloudSnow, MoonStars, Play, Stop, CaretLeft } from '@phosphor-icons/react'
import { kinds, previews, moonName, statusLine, periods } from './climate'
const images = import.meta.glob('./sky*.webp', { eager: true, import: 'default' })
const picture = (kind) => images['./sky' + kind + '.webp']
const icons = [MoonStars, CloudRain, CloudLightning, CloudFog, CloudSnow]
const story = [
  '云散了。月亮照着屋顶，熟睡的居民留在屋里，夜猫子还守着炉火。天一亮，醒来的居民就出门走走。',
  '细雨斜斜地落下，地上溅起一圈圈涟漪。居民撑开伞继续散步，雨停了再把伞收起来。',
  '云层压低，雨越下越急。居民走到屋檐下，进门避雨，等雨势减弱再出门。远处的云偶尔慢慢亮起，没有雷声，也不闪屏。',
  '远处的山和树先淡下去，近处的屋子和灯还看得清。居民放慢脚步，只在自家门口附近走动。',
  '雪粒被风吹得斜斜的。居民结伴回屋，窗里映出围炉的身影。',
]
// Weather is a local simulation for the village only. Nothing here changes
// focus lengths, desktop snow, chimes, friendships, gifts or the calendar.
export function Weather({ weather, moon, light, season, cfg, change, send, available, back }) {
  const [picked, pick] = useState(null),
    [phase, status] = useState(0)
  const playing = phase > 0
  const live = weather.kind
  const choice = picked ?? previews.findIndex((p) => p.kind === live)
  const shown = previews[choice] || previews[4]
  useEffect(() => {
    const host = window.chrome.webview
    function update({ data }) {
      if (typeof data === 'string' && /^wxsight (-1|0|1)$/.test(data)) status(+data.slice(8))
    }
    host.addEventListener('message', update)
    return () => {
      host.removeEventListener('message', update)
      send('wxsight stop')
    }
  }, [send])
  const close = () => {
    send('wxsight stop')
    status(0)
  }
  // Picking the selected preview again returns to the current weather.
  const choose = (i) => {
    if (playing) close()
    pick(i === picked ? null : i)
  }
  return (
    <div className="almanac weatherPane">
      <div className="seasonHead">
        <b>{statusLine(season, light, live)}</b>
        <button className="skyLink" aria-label="返回四季" onClick={back}>
          <CaretLeft weight="bold" />
          四季
        </button>
      </div>
      <div className="seasonArt">
        <img src={picture(shown.kind)} alt={shown.label + '村庄'} />
        <span>
          {picked === null ? '现在 · ' + periods[weather.period] + kinds[live] : '预览 · ' + shown.label}
        </span>
      </div>
      <div className="sceneChoices skyChoices">
        {previews.map((p, i) => {
          const Icon = icons[p.kind]
          return (
            <button key={p.label} aria-pressed={choice === i && picked !== null} onClick={() => choose(i)}>
              <Icon weight="duotone" />
              {p.label}
            </button>
          )
        })}
      </div>
      <p className="skyStory">{story[shown.kind]}</p>
      {[
        ['村庄天气', 'weather', ['自动', '晴朗']],
        ['昼夜光线', 'sky', ['自动', '白天', '晨昏', '夜晚']],
        ['减少动态', 'calm', ['关闭', '开启']],
      ].map(([label, key, items]) => (
        <div key={key} className="seasonPin">
          <span>{label}</span>
          <div className="pills" role="group" aria-label={label}>
            {items.map((v, i) => (
              <button
                key={v}
                aria-pressed={key === 'calm' ? !!cfg.calm === !!i : cfg[key] === i}
                onClick={() => change({ [key]: key === 'calm' ? !!i : i })}
              >
                {v}
              </button>
            ))}
          </div>
        </div>
      ))}
      <small role="status">
        {phase < 0
          ? '暂时无法预览，请先结束当前活动或退出全屏。'
          : playing
            ? '桌面预览 · ' + shown.label + '，15 秒后恢复原有村庄。'
            : !available
              ? '空闲或休息时可以预览，请先结束当前活动。'
              : '月相 · ' + moonName(moon) + '（装饰性近似）。天气只在村庄里，不改变计时、落雪和铃声。'}
      </small>
      <button
        className="blue"
        disabled={!available && !playing}
        onClick={() => (playing ? close() : send('wxsight ' + shown.kind))}
      >
        {playing ? (
          <>
            <Stop weight="fill" />
            停止预览
          </>
        ) : (
          <>
            <Play weight="fill" />
            天气预览 · 15 秒
          </>
        )}
      </button>
    </div>
  )
}
