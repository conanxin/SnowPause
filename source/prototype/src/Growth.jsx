import React, { useEffect, useState } from 'react'
import {
  EnvelopeSimple,
  Lightbulb,
  TreeEvergreen,
  BuildingOffice,
  Bird,
  Play,
  Stop,
  Check,
  CaretLeft,
} from '@phosphor-icons/react'
import { milestones } from './history'
const pictures = import.meta.glob('./grow*.webp', { eager: true, import: 'default' })
const icons = [EnvelopeSimple, Lightbulb, TreeEvergreen, BuildingOffice, Bird]
const lights = ['', '白天', '黄昏', '夜晚']
export function Growth({ progress, cfg, change, send, available }) {
  const { total, level, next, remaining } = progress
  const [seen, choose] = useState(level)
  const [phase, setPhase] = useState(0)
  const playing = phase > 0
  const selected = milestones[seen]
  const spot = cfg.forest === 3 ? cfg.groveSpot : 0
  useEffect(() => {
    const host = window.chrome.webview
    function update({ data }) {
      if (typeof data === 'string' && /^tour (-1|[0-3])$/.test(data)) setPhase(Number(data.slice(5)))
    }
    host.addEventListener('message', update)
    return () => {
      host.removeEventListener('message', update)
      send('tour stop')
    }
  }, [send])
  function stop() {
    if (playing) send('tour stop')
    setPhase(0)
  }
  function display(i) {
    stop()
    choose(i)
  }
  function pin(position) {
    stop()
    if (position) change({ forest: 3, groveSpot: position })
    else if (spot) change({ groveSpot: 0 })
    choose(level)
  }
  return (
    <div className="growth">
      <div className="villageView">
        <div>
          <b>{seen === level ? '我的村庄' : seen > level ? '未解锁 · 预览' : '往日村庄'}</b>
          {seen !== level ? (
            <button onClick={() => display(level)}>
              <CaretLeft size={12} />
              回到当前
            </button>
          ) : (
            <span>累计 {total} 轮</span>
          )}
        </div>
        <img src={pictures['./grow' + seen + '.webp']} alt={selected.name + '夜景'} />
      </div>
      <div className="growthCount">
        <b>已解锁 {level} / 5</b>
        <span>{next ? '再完成 ' + remaining + ' 轮解锁' + next.name : '村庄已全部建成'}</span>
      </div>
      <div className="milestones">
        {icons.map((Icon, index) => {
          const i = index + 1,
            item = milestones[i],
            unlocked = i <= level
          return (
            <button
              key={item.name}
              aria-label={item.name}
              title={item.name + ' · 累计 ' + item.rounds + ' 轮'}
              className={unlocked ? 'built' : ''}
              aria-pressed={seen === i}
              onClick={() => display(i)}
            >
              <Icon weight="duotone" size={23} />
              <b>{item.name}</b>
              <span>
                {unlocked && <Check size={12} weight="bold" />}
                {item.rounds} 轮
              </span>
            </button>
          )
        })}
      </div>
      <div className="delivery" role="status">
        {phase < 0
          ? '暂时无法预览，请退出全屏后重试。'
          : playing
            ? '桌面预览中 · ' + lights[phase] + '　结束后恢复原有布置。'
            : !available
              ? '空闲或休息时可在桌面预览，请先结束玩雪。'
              : !cfg.lights && (seen === 2 || seen === 3 || seen === 4)
                ? '在「布置冬景」打开灯光与炊烟，就能看到灯光。'
                : selected.story}
      </div>
      <div className="decorOptions">
        <b>常驻村庄</b>
        <div className="pills">
          {['关闭', '左下角', '右下角'].map((name, i) => (
            <button key={i} onClick={() => pin(i)} aria-pressed={spot === i}>
              {name}
            </button>
          ))}
        </div>
      </div>
      <div className="growthNote">
        {seen > level
          ? '预览不计入进度，常驻只显示已解锁的景物。'
          : cfg.forest !== 3 && cfg.groveSpot
            ? '选择位置会把当前常驻森林换成村庄。'
            : '按累计专注轮数成长，试玩不计入。'}
      </div>
      <button
        className="blue"
        disabled={!available && !playing}
        onClick={() => (playing ? stop() : send('tour ' + seen))}
      >
        {playing ? (
          <>
            <Stop weight="fill" size={16} />
            停止预览
          </>
        ) : (
          <>
            <Play weight="fill" size={16} />
            桌面预览 · 15 秒
          </>
        )}
      </button>
    </div>
  )
}
