import React, { useState, useEffect } from 'react'
import {
  Flower,
  Leaf,
  Sun,
  Snowflake,
  Gift,
  Play,
  Stop,
  Cake,
  ArrowRight,
  Check,
  CloudSun,
} from '@phosphor-icons/react'
import { seasonOf, nextDate, maxDay, scenes, specialGifts, stamp } from './seasons'
import { shortDate } from './diary'
import { Weather } from './Weather'
import './seasons.css'
const images = import.meta.glob('./season*.webp', { eager: true, import: 'default' })
export const scenePicture = (i) => images['./season' + i + '.webp']
const icons = [Snowflake, Flower, Sun, Leaf]
const story = [
  '松枝挂满了新雪，木屋里升起的第一缕炊烟飘过了树梢。',
  '山坡刚刚泛绿。风一吹，樱花瓣就落进雪人的围巾里。',
  '向日葵沿着栅栏开了一排。夜里，萤火虫在草丛间点灯。',
  '枫叶越过屋顶，落在通往邮局的小路上。',
  '松树上亮起星星，树下藏着几盒系好缎带的礼物。',
  '新年的钟声响起时，彩旗在风里舒展，烟花在山谷上空绽开。',
  '红灯笼从村口一直挂到钟楼。正月初一，村里一起迎新春。',
]
function BirthdayEditor({ people, birthdays, mark, today, build }) {
  const [id, select] = useState('')
  const person = people.find((p) => p.id === id) || people[0]
  if (!person)
    return (
      <div className="seasonEmpty">
        为堆好的雪人选择生日，当天会收到蛋糕和信。
        <button onClick={build}>
          去堆雪人 <ArrowRight />
        </button>
      </div>
    )
  return (
    <div className="birthEdit">
      <div>
        <select aria-label="雪人" value={person.id} onChange={(e) => select(e.target.value)}>
          {people.map((p) => (
            <option key={p.id} value={p.id}>
              {p.name}
            </option>
          ))}
        </select>
        <DateChooser
          key={person.id + today}
          saved={birthdays[person.id]}
          mark={(md) => mark(person.id, md)}
          today={today}
        />
      </div>
    </div>
  )
}
function DateChooser({ saved, mark, today }) {
  const [m, d] = (saved || today.split('-').slice(1).join('-')).split('-').map(Number)
  const [month, mon] = useState(m),
    [day, dayOf] = useState(d)
  const md = month + '-' + day,
    match = saved === md
  const next = nextDate(today, 4, md)
  return (
    <>
      <select
        aria-label="生日月份"
        value={month}
        onChange={(e) => {
          let n = +e.target.value
          mon(n)
          dayOf(Math.min(day, maxDay(n)))
        }}
      >
        {Array.from({ length: 12 }, (_, i) => (
          <option key={i} value={i + 1}>
            {i + 1}月
          </option>
        ))}
      </select>
      <select aria-label="生日日期" value={day} onChange={(e) => dayOf(+e.target.value)}>
        {Array.from({ length: maxDay(month) }, (_, i) => (
          <option key={i} value={i + 1}>
            {i + 1}日
          </option>
        ))}
      </select>
      <button onClick={() => mark(md)} disabled={match}>
        {match ? (
          <>
            <Check />
            已保存
          </>
        ) : (
          '设为生日'
        )}
      </button>
      <small>
        {match
          ? next === today
            ? '今天过生日，快去日记里读信吧！'
            : '下次庆生 · ' + shortDate(next)
          : md === '2-29'
            ? '平年在 2 月 28 日庆祝。'
            : '选好月日后保存，每年庆祝一次。'}
      </small>
    </>
  )
}
export function Seasons({
  date,
  season,
  holiday,
  people,
  birthdays,
  mark,
  go,
  send,
  available,
  cfg,
  change,
  weather,
  moon,
  light: daylight,
}) {
  const [view, setView] = useState(0)
  if (view === 1)
    return (
      <Weather
        {...{ weather, moon, season, cfg, change, send, available }}
        light={daylight}
        back={() => setView(0)}
      />
    )
  return <SeasonView {...{ date, season, holiday, people, birthdays, mark, go, send, available, cfg, change }} sky={() => setView(1)} />
}
function SeasonView({ date, season, holiday, people, birthdays, mark, go, send, available, cfg, change, sky }) {
  const live = holiday ? holiday + 3 : season
  const [picked, set] = useState(null),
    [phase, status] = useState(0)
  const choice = picked ?? live
  const playing = phase > 0,
    kind = choice < 4 ? 0 : choice - 3
  const close = () => {
    send('tour stop')
    status(0)
  }
  const choose = (i) => {
    if (playing) close()
    set(i)
    status(0)
  }
  const dates = [1, 2, 3]
    .map((k) => ({ k, date: nextDate(date, k) }))
    .filter((x) => x.date)
    .sort((a, b) => stamp(a.date) - stamp(b.date))
  const upcoming = kind && kind < 4 ? dates.find((x) => x.k === kind) : dates[0]
  const light = ['', '白天', '黄昏', '夜晚']
  const pinned = cfg.forest === 3 ? cfg.groveSpot : 0
  useEffect(() => {
    const host = window.chrome.webview
    function update({ data }) {
      if (typeof data === 'string' && /^tour (-1|[0-3])$/.test(data)) status(+data.slice(5))
    }
    host.addEventListener('message', update)
    return () => {
      host.removeEventListener('message', update)
      send('tour stop')
    }
  }, [send])
  return (
    <div className="almanac">
      <div className="seasonHead">
        <b>
          {shortDate(date)} · {scenes[live]}
        </b>
        {choice === live ? (
          <button className="skyLink" onClick={sky}>
            <CloudSun weight="duotone" />
            天气与昼夜
          </button>
        ) : (
          <button onClick={() => choose(null)}>回到今天</button>
        )}
      </div>
      <div className={'seasonArt a' + choice}>
        <img src={scenePicture(choice)} alt={scenes[choice] + '村庄'} />
        <span>
          {choice === live ? '今日' : '预览'} · {scenes[choice]}
        </span>
      </div>
      <div className="sceneChoices">
        {[1, 2, 3, 0].map((i) => {
          const Icon = icons[i]
          return (
            <button key={i} aria-pressed={choice === i} onClick={() => choose(i)}>
              <Icon weight="duotone" />
              {scenes[i]}
            </button>
          )
        })}
      </div>
      <div className="occasionChoices">
        {[4, 5, 6, 7].map((i) => (
          <button aria-pressed={choice === i} key={i} onClick={() => choose(i)}>
            {i === 7 && <Cake />}
            {i === 7 ? '生日' : scenes[i]}
          </button>
        ))}
      </div>
      <div className="seasonDetail">
        {choice === 7 ? (
          <BirthdayEditor {...{ people, birthdays, mark }} today={date} build={() => go('buddy')} />
        ) : (
          <>
            <p>{story[choice]}</p>
            {upcoming && (
              <button className="arrival" onClick={() => choose(upcoming.k + 3)}>
                <Gift weight="duotone" />
                {scenes[upcoming.k + 3]} · {shortDate(upcoming.date)}
                <b>{specialGifts[upcoming.k - 1]}</b>
                <ArrowRight />
              </button>
            )}
          </>
        )}
      </div>
      <div className="seasonPin">
        <span>常驻村庄</span>
        <div className="pills">
          {['关闭', '左下角', '右下角'].map((label, i) => (
            <button
              key={i}
              aria-pressed={pinned === i}
              onClick={() => {
                choose(null)
                if (i) change({ forest: 3, groveSpot: i })
                else if (pinned) change({ groveSpot: 0 })
              }}
            >
              {label}
            </button>
          ))}
        </div>
      </div>
      <small role="status">
        {phase < 0
          ? '暂时无法预览，请退出全屏后重试。'
          : playing
            ? '桌面预览 · ' + light[phase] + '，结束后恢复原有布置。'
            : !available
              ? '空闲或休息时可以预览，请先结束当前活动。'
              : kind
                ? '当天打开雪间会收到限定礼物和信，预览不领取。'
                : '常驻时随日期换季，预览不改变原有布置。'}
      </small>
      <button
        className="blue"
        disabled={!available && !playing}
        onClick={() =>
          playing ? close() : send('sight ' + (kind ? (kind === 4 ? season : 0) : choice) + ' ' + kind)
        }
      >
        {playing ? (
          <>
            <Stop weight="fill" />
            停止预览
          </>
        ) : (
          <>
            <Play weight="fill" />
            桌面预览 · 15 秒
          </>
        )}
      </button>
    </div>
  )
}
