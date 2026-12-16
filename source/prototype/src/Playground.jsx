import React, { useEffect, useState } from 'react'
import { Snowflake, CircleDashed, Campfire, Play, Stop, HandPalm, Wind, Fire } from '@phosphor-icons/react'

// These images come from the native renderer. The live animation runs on the desktop.
const artwork = import.meta.glob('./park*.webp', { eager: true, import: 'default' })
const activities = ['', '打雪仗', '滚雪球', '围炉取暖']
const controls = ['', '接住雪球', '加把劲', '添一把柴']
const icons = [null, Snowflake, CircleDashed, Campfire]
const helper = [
  '',
  '两位雪人轮流投球。球落下前，按「接住雪球」。',
  '雪人接力推球，越滚越大。按「加把劲」向前冲。',
  '靠近篝火喝杯热饮。按「添一把柴」让火旺起来。',
]
const places = ['雪松林', '冰湖畔', '极光谷']
const span = [0, 144, 120, 180]
export function Playground({ cfg, change, match, send, blocked, canPlay, Toggle }) {
  const [mode, left, score, ready, guests, last, completed] = match
  const [chosen, pick] = useState(mode || completed || 1)
  const kind = mode || chosen
  useEffect(() => {
    if (mode) pick(mode)
  }, [mode])
  const replay = !mode && completed === kind
  const status =
    kind === 1
      ? '接住 ' + score + ' / 6 球'
      : kind === 2
        ? '助推 ' + score + ' 次'
        : '添柴 ' + score + ' 次'
  const cue = mode === 1 && ready ? '准备接球…' : mode === 1 && last ? '回合结束' : controls[kind]
  const Hint = mode ? [null, HandPalm, Wind, Fire][kind] : Play
  return (
    <div className="playground">
      <div className={'playArt area' + cfg.forest}>
        <img
          src={artwork['./park' + cfg.forest + kind + '.webp']}
          alt={places[cfg.forest] + ' · ' + activities[kind] + '预览'}
        />
        <div className="gameTop">
          <span>{mode ? places[cfg.forest] + ' · 桌面进行中' : '场景预览'}</span>
          <span>{mode ? (left / 10).toFixed(1) + ' 秒' : places[cfg.forest]}</span>
        </div>
        {!!mode && <i style={{ width: (100 * left) / span[mode] + '%' }} />}
      </div>
      <div className="gameModes">
        {[1, 2, 3].map((i) => {
          const Icon = icons[i]
          return (
            <button
              key={i}
              aria-pressed={kind === i}
              onClick={() => {
                pick(i)
                if (mode && mode !== i) send('activity ' + i)
              }}
            >
              <Icon size={18} weight="duotone" />
              {activities[i]}
            </button>
          )
        })}
      </div>
      <div className="gameStatus" role="status">
        {blocked ? (
          '暂时无法开玩，请先退出全屏或松开雪人。'
        ) : !canPlay ? (
          '专注中，休息时就能开玩。'
        ) : mode ? (
          <>
            <b>{status}</b>
            <span>
              {guests === 2 ? '两位桌面雪人' : guests === 1 ? '桌面雪人和一位伙伴' : '两位临时伙伴'}
            </span>
          </>
        ) : replay ? (
          <>
            <b>本轮结束 · {status}</b>
            <span>可以换个场景再试</span>
          </>
        ) : (
          helper[kind]
        )}
      </div>
      <div className="gameActions">
        <button
          className="blue"
          disabled={!canPlay || !!(ready || last)}
          onClick={() => send('activity ' + (mode ? 4 : kind))}
        >
          <Hint size={18} weight="fill" />
          {mode ? cue : replay ? '再玩一轮' : '开始' + activities[kind]}
        </button>
        {!!mode && (
          <button aria-label="结束玩雪" onClick={() => send('activity 0')}>
            <Stop size={14} weight="fill" />
            结束
          </button>
        )}
      </div>
      <div className="decorOptions">
        <b>林间景色</b>
        <div className="pills">
          {places.map((name, i) => (
            <button key={i} aria-pressed={i === cfg.forest} onClick={() => change({ forest: i })}>
              {name}
            </button>
          ))}
        </div>
      </div>
      <div className="decorOptions">
        <b>常驻森林</b>
        <div className="pills">
          {['关闭', '左下角', '右下角'].map((name, i) => (
            <button key={i} aria-pressed={i === cfg.groveSpot} onClick={() => change({ groveSpot: i })}>
              {name}
            </button>
          ))}
        </div>
      </div>
      <Toggle checked={cfg.autoPlay} onChange={(autoPlay) => change({ autoPlay })}>
        休息开始时自动玩一轮
      </Toggle>
      <small>
        {cfg.groveSpot
          ? '森林暂时代替木屋。关闭后会恢复原来的布置。'
          : '优先选用堆好的雪人，人数不足时邀请临时伙伴。'}
      </small>
    </div>
  )
}
