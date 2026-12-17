import React, { useEffect, useState } from 'react'
import {
  Snowflake,
  CircleDashed,
  Campfire,
  Play,
  Stop,
  HandPalm,
  Wind,
  Fire,
  PawPrint,
  HandWaving,
  Basket,
  Heart,
} from '@phosphor-icons/react'

// These images come from the native renderer. The live animation runs on the desktop.
const artwork = import.meta.glob('./park*.webp', { eager: true, import: 'default' })
const activities = ['', '打雪仗', '滚雪球', '围炉取暖', '森林漫游']
const controls = ['', '接住雪球', '加把劲', '添一把柴']
const icons = [null, Snowflake, CircleDashed, Campfire, PawPrint]
const helper = [
  '',
  '两位雪人轮流投球。球落下前，按「接住雪球」。',
  '雪人接力推球，越滚越大。按「加把劲」向前冲。',
  '靠近篝火喝杯热饮。按「添一把柴」让火旺起来。',
  '相遇、打雪仗、捡柴、围炉。全程约 33 秒。',
]
const places = ['雪松林', '冰湖畔', '极光谷', '冬日村庄']
const span = [0, 144, 120, 180, 328]
const start = (i) => 'activity ' + (i === 4 ? 5 : i)
const stages = ['', '相遇', '邀约', '打雪仗', '捡柴', '围炉']
const actions = ['', '挥手打招呼', '接受邀请', '接住雪球', '帮忙捡柴', '添一把柴']
const waiting = ['', '已挥手', '已接受 · 准备接球', '准备接球…', '柴火够啦', '柴火用完了']
const sceneOf = [4, 4, 4, 1, 5, 3]
// Ticks are tenths of a second remaining, as reported by the native clock.
const boundaries = [328, 288, 248, 200, 110, 0]
const tips = [
  '',
  '挥挥手，看看左边的小鹿如何回应。',
  '接受邀请可预备第一球，第二球要自己接。',
  '接球时留意雪兔。雪球落空时，它会跳得更高。',
  '雪人各捡一捆。你还可以帮忙捡三捆。',
  '添柴时，看看火星升起后松鼠的反应。',
]

export function Playground({ cfg, change, match, friends, rounds, send, blocked, canPlay, Toggle }) {
  const [mode, left, score, ready, guests, last, completed, step = 0, wood = 0, burned = 0, extra = 0] =
    match
  const [first, second, together] = friends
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
  const trail = mode === 4
  const label =
    last && (step === 3 || (step === 5 && wood))
      ? '回合结束'
      : ready || last
        ? waiting[step]
        : actions[step]
  const Hint = trail
    ? [Play, HandWaving, Heart, HandPalm, Basket, Fire][step]
    : mode
      ? [null, HandPalm, Wind, Fire, PawPrint, HandWaving, Basket, Heart][kind]
      : Play
  return (
    <div className={kind === 4 ? 'playground trail' : 'playground'}>
      <div className={'playArt area' + cfg.forest}>
        <img
          src={artwork['./park' + cfg.forest + (trail ? sceneOf[step] : kind) + '.webp']}
          alt={places[cfg.forest] + ' · ' + activities[kind] + '预览'}
        />
        <div className="gameTop">
          <span>
            {trail
              ? places[cfg.forest] + ' · ' + stages[step]
              : mode
                ? places[cfg.forest] + ' · 桌面进行中'
                : '场景预览'}
          </span>
          <span>
            {mode ? (
              (left / 10).toFixed(1) + ' 秒'
            ) : cfg.forest === 3 ? (
              <button
                className="festival"
                disabled={!canPlay || !cfg.lights}
                aria-label="预览冰灯"
                title="在桌面预览全部冰灯 10 秒，不改变专注记录"
                onClick={() => send('lanterns')}
              >
                <Fire size={13} weight="fill" /> {cfg.lights ? '今日 ' + rounds + '/8 · 试灯' : '冰灯已关'}
              </button>
            ) : (
              places[cfg.forest]
            )}
          </span>
        </div>
        {trail ? (
          <div className="walkProgress" aria-label={'漫游进度 · ' + stages[step]} role="img">
            {stages.slice(1).map((name, i) => {
              const duration = boundaries[i] - boundaries[i + 1]
              const amount = Math.min(1, Math.max(0, (boundaries[i] - left) / duration))
              return (
                <span key={name} style={{ flex: duration }}>
                  <i style={{ width: amount * 100 + '%' }} />
                </span>
              )
            })}
          </div>
        ) : (
          !!mode && <i style={{ width: (100 * left) / span[mode] + '%' }} />
        )}
      </div>
      <div className="gameModes">
        {[1, 2, 3, 4].map((i) => {
          const Icon = icons[i]
          return (
            <button
              key={i}
              aria-pressed={kind === i}
              onClick={() => {
                pick(i)
                if (mode && mode !== i) send(start(i))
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
        ) : trail ? (
          <>
            <b>
              {step} / 5　{stages[step]}
            </b>
            <span>
              {step === 1
                ? guests === 2
                  ? '两位桌面雪人'
                  : guests === 1
                    ? '邀请了一位伙伴'
                    : '两位临时伙伴'
                : step === 2
                  ? '接下邀请，自动准备第一球'
                  : step === 3
                    ? '接住 ' + score + ' / 2 球'
                    : step === 4
                      ? '柴火 ' + wood + ' 捆 · 帮忙 ' + extra + ' / 3 次'
                      : '余柴 ' + wood + ' 捆 · 添柴 ' + burned + ' 次'}
            </span>
          </>
        ) : replay && kind === 4 ? (
          <>
            <b>漫游结束</b>
            <span>
              接球 {score}/2 · 帮捡 {extra} 捆 · 添柴 {burned} 次
            </span>
          </>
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
          onClick={() => send(trail ? 'trail ' + step : mode ? 'activity 4' : start(kind))}
        >
          <Hint size={18} weight="fill" />
          {trail ? label : mode ? cue : replay ? '再玩一轮' : '开始' + activities[kind]}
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
        <b>{cfg.forest === 3 ? '常驻村庄' : '常驻森林'}</b>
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
      <Toggle checked={cfg.autoWalk} onChange={(autoWalk) => change({ autoWalk })}>
        空闲时自动漫游
      </Toggle>
      <small>
        {trail
          ? tips[step]
          : cfg.forest === 3 && !mode
            ? !cfg.lights
              ? '到「布置冬景」打开灯光与炊烟，就可以点亮冰灯。'
              : !cfg.groveSpot
                ? '每完成一轮点一盏冰灯。选下方位置让村庄常驻。'
                : together
                  ? '雪人 ' + first + ' 和 ' + second + ' · 已结伴漫游 ' + together + ' 次'
                  : '每轮点一盏灯，四盏有流星，八盏有极光。'
            : cfg.autoWalk
              ? '待机 30 秒后出发。结束后间隔 2 分钟再出发。'
              : cfg.groveSpot
                ? '森林暂时代替木屋。关闭后会恢复原来的布置。'
                : '优先选用堆好的雪人，人数不足时邀请临时伙伴。'}
      </small>
    </div>
  )
}
