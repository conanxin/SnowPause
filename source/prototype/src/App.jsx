import React, { useEffect, useState, useRef, useMemo } from 'react'
import {
  BookOpenText,
  Snowflake,
  TreeEvergreen,
  Play,
  Pause,
  Stop,
  Minus,
  Plus,
  X,
  GearSix,
  CaretRight,
  CalendarBlank,
  ArrowLeft,
  Check,
  Wind,
  CloudSnow,
  Waveform,
  Fire,
  NotePencil,
  FastForward,
  Coffee,
  Campfire,
} from '@phosphor-icons/react'
import {
  defaults,
  daylight,
  deadline,
  extraRest,
  advance,
  emptyDay,
  load,
  save,
  start,
  freeze,
  plan,
  idle,
  format,
  progress,
  today,
} from './clock'
import { ready, mix, ring } from './audio'
import { Snow } from './snow'
import { Write } from './Write'
import { album, reward } from './winter'
import { Collection } from './Collection'
import { record, progressForVillage } from './history'
import { Seasons } from './Seasons'
import { celebrate, mergeCelebrations, occasion, residentsAt, seasonOf } from './seasons'
import { villageWeather, moonPhase, climateMessage } from './climate'
import { Diary } from './Diary'
import { journalFrom } from './diary'
import { People } from './People'
import { decodeRoster } from './relationships'
import { Growth } from './Growth'
import { Calendar } from './Calendar'
import { Playground } from './Playground'
import { Valley } from './Valley'
import cap from './buddy0.png'
import pine from './buddy1.png'
import dusk from './buddy2.png'
const outfits = [cap, pine, dusk]
const styles = ['莓果红帽', '松绿耳罩', '蓝莓礼帽']
const host = window.chrome?.webview,
  native = !!host && location.protocol === 'file:'
const send = (msg) => {
  if (native) host.postMessage(msg)
}
const types = ['细雪', '粉雪', '霰粒', '风雪', '动态'],
  zones = [native ? '智能避让' : '桌面留白', '仅底边', '全屏飘雪', '关闭雪景']
const contrasts = ['轻柔', '清晰', '醒目']
const titles = {
  park: '雪人乐园',
  growth: '村庄成长',
  seasons: '村庄四季与节日',
  people: '雪人生活',
  journal: '村庄日记',
  calendar: '专注日历',
  scene: '布置冬景',
  winter: '冬日收藏',
  buddy: '堆雪人',
  snow: '桌面雪景',
  sound: '声音与提醒',
  time: '计时设置',
  info: '关于雪间',
}
const tunes = ['落雪', '壁炉', '松林风声']
const now = () => performance.now()
function readDay() {
  const d = load('sp-day', emptyDay())
  return d.date === today() ? d : emptyDay()
}
function Toggle({ checked, onChange, children }) {
  return (
    <button role="switch" className="toggle" aria-checked={checked} onClick={() => onChange(!checked)}>
      <span>{children}</span>
      <i />
    </button>
  )
}
function Next({ icon: Icon, title, value, go, disabled }) {
  return (
    <button className="row" disabled={disabled} onClick={go}>
      <Icon size={21} />
      <b>{title}</b>
      <span>{value}</span>
      <CaretRight size={15} weight="bold" />
    </button>
  )
}
export function App() {
  const [cfg, setCfg] = useState(() => load('sp-cfg', defaults)),
    [day, setDay] = useState(readDay),
    [t, setT] = useState(idle),
    [panel, setPanel] = useState(''),
    [weekly, setWeekly] = useState(false),
    [hidden, setHidden] = useState(false),
    [draft, setDraft] = useState([35, 7, 20]),
    [silent, setSilent] = useState(false)
  const [match, setMatch] = useState([0, 0, 0, 0, 0, 0])
  const replay = useRef([])
  const [rows, setRows] = useState([])
  const [editions, setEditions] = useState([0, 0, 0, 0])
  const [journalError, setJournalError] = useState(false)
  const [opened, setOpened] = useState(() => load('sp-opened-letters', {}))
  const [roster, setRoster] = useState(null)
  const [birthdays, setBirthdays] = useState(() => load('sp-birthdays', {}))
  const [celebrations, setCelebrations] = useState(() => load('sp-celebrations', {}))
  const locals = useMemo(() => residentsAt(roster, editions), [roster, editions])
  const diary = useMemo(() => mergeCelebrations(journalFrom(rows), celebrations), [rows, celebrations])
  const season = seasonOf(day.date)
  const holiday =
    occasion(day.date) || (diary.specials.some((d) => d.date === day.date && d.kind === 4) ? 4 : 0)
  useEffect(() => {
    if (native) setCelebrations((old) => celebrate(old, day.date, locals, birthdays))
  }, [day.date, locals, birthdays])
  useEffect(() => {
    if (native) save('sp-celebrations', celebrations)
  }, [celebrations])
  useEffect(() => send('season ' + season + ' ' + holiday), [season, holiday])
  function mark(id, md) {
    const next = { ...birthdays, [id]: md }
    setBirthdays(next)
    save('sp-birthdays', next)
  }
  const mail = diary.letters.some((l) => !opened[l.id])
  const [returnTo, setReturnTo] = useState('')
  function readLetter(id) {
    const next = { ...opened, [id]: true }
    setOpened(next)
    save('sp-opened-letters', next)
  }
  const [meeting, setMeeting] = useState(null)
  useEffect(() => send('social ' + Number(!!cfg.social)), [cfg.social])
  const [friends, setFriends] = useState([0, 0, 0])
  const [blocked, setBlocked] = useState(false)
  const [hour, setHour] = useState(() => new Date().getHours())
  const light = daylight(cfg.sky, hour)
  useEffect(
    () => send(['park', cfg.forest, cfg.groveSpot, Number(cfg.autoPlay)].join(' ')),
    [cfg.forest, cfg.groveSpot, cfg.autoPlay],
  )
  useEffect(() => send('wander ' + Number(cfg.autoWalk)), [cfg.autoWalk])
  useEffect(() => send('monitors ' + cfg.screens), [cfg.screens])
  useEffect(() => send('ambient ' + light + ' ' + Number(cfg.roam)), [light, cfg.roam])
  // Village weather follows the local date and the period of the day. The native
  // village hears about it only when the weather, the moon or reduced motion changes.
  const sky = villageWeather(cfg, day.date, hour)
  const moon = moonPhase(day.date)
  const climate = climateMessage(sky.kind, moon, cfg.calm)
  useEffect(() => send(climate), [climate])
  const [[parts, stage, look, zoom, pass, slot = 0, used = 0, tucked = 0, scarf = 0, face = 0], setBuddy] =
    useState([3, 0, 0, 100, 0])
  // Import the last dated 0.4 entry before the first midnight reset.
  const [days, setDays] = useState(() => record(load('sp-dates', {}), load('sp-day', emptyDay())))
  useEffect(() => save('sp-dates', days), [days])
  const [book, setBook] = useState(() => album(load('sp-winter', {})))
  const village = useMemo(
    () => progressForVillage(days, book.earned, day.date),
    [days, book.earned, day.date],
  )
  useEffect(() => send('growth ' + village.level), [village.level])
  const [newPlace, setNewPlace] = useState('')
  const [stamp, setStamp] = useState(-1)
  const pending = book.earned - book.opened
  useEffect(() => save('sp-winter', book), [book])
  const sculpt = (action, value = 0) => send(['sculpt', action, value].join(' '))
  const live = useRef(),
    notified = useRef(null),
    strokes = useRef([]),
    rest = ['rest', 'holding'].includes(t.phase),
    focus = t.phase === 'focus',
    paused = t.phase === 'pause',
    free = t.phase === 'idle',
    writing = panel === 'write'
  const [mins, short, big] = plan(cfg),
    clock = format(free ? mins * 60000 : t.left),
    snowLevel = progress(t)
  useEffect(() => {
    send(['alerts', cfg.card, Number(cfg.chime), cfg.bellVolume].join(' '))
  }, [cfg.card, cfg.chime, cfg.bellVolume])
  useEffect(() => {
    send(['deadline', ...deadline(t, { ...cfg, auto: cfg.auto && !writing }, day, now())].join(' '))
  }, [t.phase, t.until, day.date, writing && t.phase === 'rest'])
  useEffect(() => send('repeatBell ' + Number(cfg.repeatBell)), [cfg.repeatBell])
  const change = (patch) => setCfg((old) => ({ ...old, ...patch }))
  const nav = (name) => {
    if (name === 'journal') setReturnTo(panel === 'people' ? 'people' : '')
    if (name === 'growth') setNewPlace('')
    if (name === 'time') setDraft([...cfg.custom])
    if (name === 'calendar') setWeekly(false)
    setPanel(name)
  }
  const open = () => {
    setHidden(false)
    send('show')
  }
  const hide = () => (native ? send('hide') : setHidden(true))
  const prime = () => {
    // Unavailable ambient audio must never block a timer or a native alert.
    if (!native || cfg.melody.some(Boolean)) ready()
  }
  function begin(demo = false) {
    send('clearAlert')
    prime()
    nav('')
    setT(start(cfg, now(), demo))
  }
  function extend(fromEnd = false) {
    if (writing || (fromEnd ? !free : t.phase !== 'rest')) return
    const extended = extraRest(t, now())
    if (extended !== t) {
      setT(extended)
      if (fromEnd) nav('')
    }
  }
  function finish() {
    send('clearAlert')
    nav('')
    setT(idle())
  }
  function toggle() {
    if (free) begin()
    else if (rest) finish()
    else {
      prime()
      setT(freeze(t, now()))
    }
  }
  function pulse() {
    if (new Date().getHours() !== hour) setHour(new Date().getHours())
    const { t: next, day: d, signal } = advance(t, cfg, day, now(), today(), writing)
    if (d !== day) setDay(d)
    if (next !== t) setT(next)
    if (signal && notified.current !== t.until) {
      notified.current = t.until
      if (signal === 'rest' && !t.demo) {
        setNewPlace(village.remaining === 1 ? village.next.name : '')
        setBook((old) => reward(old, signal, t.demo))
        setDays((old) => record(old, d))
      }
      if (!native && cfg.chime) ring()
      if (signal === 'rest') send(next.long ? 'long' : 'rest')
      else send('done')
      if (!writing) nav('')
    }
  }
  function key(k) {
    if (k === 'diary begin') {
      replay.current = []
      setJournalError(false)
      return
    }
    if (k === 'diary error') {
      setJournalError(true)
      return
    }
    if (k === 'diary end') {
      setRows(replay.current)
      replay.current = []
      return
    }
    if (typeof k === 'string' && k.startsWith('pages ')) {
      replay.current.push(...k.slice(6).split(/\r?\n/).filter(Boolean))
      return
    }
    if (typeof k === 'string' && k.startsWith('memory ')) {
      setRows((old) => [...old, k.slice(7)])
      return
    }
    if (typeof k === 'string' && k.startsWith('residents ')) {
      setEditions(k.slice(10).split(' ').map(Number))
      return
    }
    if (k === 'seasons') {
      if (!writing) nav('seasons')
      return
    }
    if (k === 'journal') {
      if (!writing) nav('journal')
      return
    }
    if (typeof k === 'string' && k.startsWith('roster ')) {
      setRoster(decodeRoster(k))
      return
    }
    if (typeof k === 'string' && k.startsWith('meeting ')) {
      const [kind, a, b, demo, auto, left] = k.slice(8).split(' ').map(Number)
      if (kind > 0) setMeeting({ kind, a, b, demo, auto, left })
      else if (k !== 'meeting blocked') setMeeting(null)
      return
    }
    if (typeof k === 'string' && k.startsWith('friends ')) {
      setFriends(k.slice(8).split(' ').map(Number))
      return
    }
    if (typeof k === 'string' && k.startsWith('match ')) {
      setBlocked(false)
      setMatch(k.slice(6).split(' ').map(Number))
      return
    }
    if (k === 'parkBlocked') {
      setBlocked(true)
      return
    }
    if (k === 'park' && !writing) {
      nav('park')
      return
    }
    if (k === 'escape' && match[0]) {
      send('activity 0')
      return
    }
    if (typeof k === 'string' && k.startsWith('buddy ')) {
      setBuddy(k.split(' ').slice(1).map(Number))
      return
    }
    if (k === 'winter' || k === 'scene' || k === 'calendar' || k === 'people') {
      if (!writing) nav(k)
      return
    }
    if (k === 'sculpt') {
      if (!writing) nav('buddy')
      return
    }
    if (k === 'escape') {
      if (writing) closeWriting()
      else if (panel) nav('')
      else hide()
    }
    if (k === 'cardAdd' || k === 'cardSnooze') {
      extend(k === 'cardSnooze')
      return
    }
    if (k === 'cardStart') {
      if (!writing && free && t.completedBreak) {
        begin(t.completedBreak.demo)
        send('startedFromCard')
      }
      return
    }
    if (k === 'toggle' && writing) {
      open()
      return
    }
    if (k === 'toggle') toggle()
    if (k === 'stop') finish()
    if (k === 'demo' && free) {
      if (writing) open()
      else begin(true)
    }
    if (k === 'hideSnow') {
      if (cfg.zone === 3) {
        change({ zone: 0 })
        setSilent(false)
      } else setSilent((v) => !v)
    }
    if (k === 'suspend' && focus) setT(freeze(t, now()))
    if (k === 'pulse') pulse()
  }
  live.current = { key, pulse }
  useEffect(() => {
    const id = setInterval(() => live.current.pulse(), 350)
    const cb = (e) => live.current.key(e.data)
    const keys = (e) => {
      if (e.key === 'Escape') live.current.key('escape')
    }
    window.addEventListener('keydown', keys)
    if (native) {
      host.addEventListener('message', cb)
      send('ready')
    }
    return () => {
      clearInterval(id)
      window.removeEventListener('keydown', keys)
      if (native) host.removeEventListener('message', cb)
    }
  }, [])
  useEffect(() => {
    save('sp-cfg', cfg)
  }, [cfg])
  useEffect(() => {
    save('sp-day', day)
  }, [day])
  useEffect(() => {
    mix(cfg.melody, focus || panel === 'sound')
  }, [cfg.melody, focus, panel])
  useEffect(() => {
    if (native) send(writing ? 'wide' : 'normal')
  }, [writing])
  useEffect(() => {
    send(
      [
        'scene',
        cfg.cabin,
        Number(cfg.lights),
        Math.min(8, day.rounds),
        cfg.sceneSize,
        Number(cfg.lively),
      ].join(' '),
    )
  }, [cfg.cabin, cfg.lights, day.rounds, cfg.sceneSize, cfg.lively])
  useEffect(() => {
    const phase = { idle: 0, focus: 1, pause: 2, rest: 3, holding: 4 }[t.phase]
    send(
      [
        'state',
        phase,
        Math.round(snowLevel * 10000),
        cfg.style,
        silent ? 3 : cfg.zone,
        Math.ceil(t.left / 1000),
        cfg.contrast,
        Number(t.demo || !!t.completedBreak?.demo),
        Number(!!t.snooze),
        Number(t.phase === 'rest' && t.duration <= 7080000),
      ].join(' '),
    )
    document.title = free
      ? '雪间 · SnowPause'
      : clock + ' · ' + (rest ? '休息' : paused ? '已暂停' : '专注') + ' · 雪间'
  }, [t.phase, clock, cfg.style, cfg.zone, cfg.contrast, silent])
  const aud = cfg.melody
    .map((x, i) => (x ? tunes[i] : ''))
    .filter(Boolean)
    .join(' · ')
  const current = free
    ? '准备专注'
    : focus
      ? '专注中'
      : paused
        ? '已暂停'
        : t.phase === 'holding'
          ? '休息结束'
          : t.long
            ? '长休息'
            : '休息中'
  const action = free ? '开始专注' : focus ? '暂停专注' : paused ? '继续专注' : '结束休息'
  const setDuration = (i, n) => {
    let tmp = [...draft]
    tmp[i] = Math.min(i === 0 ? 120 : 60, Math.max(1, n))
    setDraft(tmp)
  }
  const closeWriting = () => {
    nav('')
    if (t.phase === 'holding') finish()
  }
  return (
    <main
      className={
        (native ? 'native' : 'preview') +
        (writing ? ' writing' : '') +
        (cfg.zone === 2 && !writing ? ' over' : '')
      }
    >
      {!native && (
        <Snow
          type={cfg.style}
          contrast={cfg.contrast}
          phase={t.phase}
          level={snowLevel}
          zone={silent ? 3 : cfg.zone}
        />
      )}
      <section className={'sheet' + (hidden ? ' concealed' : '')} aria-label="雪间计时器">
        {writing ? (
          <Write
            strokes={strokes.current}
            stamp={stamp}
            setStamp={setStamp}
            book={book}
            back={closeWriting}
            clock={rest ? (t.phase === 'holding' ? '时间到，写完再走' : clock) : ''}
          />
        ) : (
          <>
            <header
              inert={!!panel}
              className={'hero' + (clock.length > 5 ? ' longclock' : '')}
              onMouseDown={(e) => {
                if (e.button === 0 && !e.target.closest('button')) send('drag')
              }}
            >
              {light !== 3 && <Valley light={light} lights={cfg.lights} />}
              <Snow
                type={cfg.style}
                level={snowLevel}
                contrast={cfg.contrast}
                phase={t.phase}
                small
                zone={cfg.zone === 3 || silent ? 3 : 0}
              />
              <div className="head">
                <button className="brand" onClick={() => nav('info')} title="关于雪间">
                  <Snowflake weight="bold" size={21} /> 雪间 <span>SnowPause</span>
                </button>
                <nav>
                  {!native && (
                    <button
                      className="collectIcon"
                      aria-label="冬日收藏"
                      title="冬日收藏"
                      onClick={() => nav('winter')}
                    >
                      <TreeEvergreen weight="fill" />
                      {!!pending && <i />}
                    </button>
                  )}
                  <button
                    title="计时设置"
                    disabled={!free}
                    aria-label="计时设置"
                    onClick={() => {
                      setDraft([...plan(cfg)])
                      setPanel('time')
                    }}
                  >
                    <GearSix />
                  </button>
                  <button title={native ? '收起到托盘' : '收起面板'} aria-label="收起面板" onClick={hide}>
                    <Minus weight="bold" />
                  </button>
                  {native && (
                    <button title="退出雪间" aria-label="退出" onClick={() => send('exit')}>
                      <X />
                    </button>
                  )}
                </nav>
              </div>
              <div className="time">{clock}</div>
              <div className="state">
                {t.demo ? '试玩 · ' : ''}
                {current}
                <span />
                {rest ? '起身喝口水' : free ? '休息 ' + short + ' 分钟' : '第 ' + (day.rounds + 1) + ' 轮'}
              </div>
              {native && rest && !t.demo && newPlace && (
                <button className="newPlace" onClick={() => nav('growth')}>
                  已解锁 · {newPlace}
                  <CaretRight size={13} />
                </button>
              )}
            </header>
            <div className="body" inert={!!panel}>
              {free ? (
                <div className="pills">
                  {['25 分钟', '50 分钟', '自定义'].map((label, i) => (
                    <button
                      key={i}
                      aria-pressed={i === cfg.preset}
                      onClick={() => (i === 2 ? nav('time') : change({ preset: i }))}
                    >
                      {label}
                    </button>
                  ))}
                </div>
              ) : (
                <div className="run">
                  <div>
                    <span>{rest ? '休息进度' : '本轮进度'}</span>
                    <span>{Math.floor(100 * (1 - t.left / t.duration))}%</span>
                  </div>
                  <progress max={t.duration} value={t.duration - t.left} />
                </div>
              )}
              <div className="primary">
                {rest ? (
                  <button className="blue" onClick={() => nav('write')}>
                    <NotePencil size={20} />
                    雪地写字
                  </button>
                ) : (
                  <button className="blue" onClick={() => toggle()}>
                    {focus ? <Pause weight="fill" /> : <Play weight="fill" />}
                    {action}
                  </button>
                )}
                {t.phase === 'rest' && (
                  <button
                    className="end addRest"
                    onClick={() => extend()}
                    disabled={t.duration > 7080000}
                    title={t.duration > 7080000 ? '本次休息已达上限' : '把这一段休息延长两分钟'}
                  >
                    <Plus weight="bold" />2 分钟
                  </button>
                )}
                {!free && (
                  <button className="end" onClick={finish}>
                    {rest ? <Check /> : <Stop weight="fill" />}
                    {rest ? '结束休息' : '结束'}
                  </button>
                )}
              </div>
              <div className="rows">
                <Next
                  icon={CloudSnow}
                  title="桌面雪景"
                  value={
                    silent
                      ? '暂时隐藏'
                      : cfg.zone === 3
                        ? '已关闭'
                        : types[cfg.style] + ' · ' + contrasts[cfg.contrast] + ' · ' + zones[cfg.zone]
                  }
                  go={() => nav('snow')}
                />
                <Next
                  icon={Waveform}
                  title="声音与提醒"
                  value={
                    native
                      ? [aud, cfg.chime ? '轻铃' : '', cfg.card ? '提醒卡' : '']
                          .filter(Boolean)
                          .join(' · ') || '全部关闭'
                      : aud || '静音'
                  }
                  go={() => {
                    if (!native || cfg.melody.some(Boolean)) ready()
                    nav('sound')
                  }}
                />
                {native ? (
                  <div className="playRow">
                    <button onClick={() => nav(meeting ? 'people' : 'buddy')}>
                      <img src={outfits[look]} alt="" />
                      {meeting ? '相约中' : '堆雪人'}
                    </button>
                    <button className="parkLink" aria-label="雪人乐园" onClick={() => nav('park')}>
                      <Campfire size={17} weight="fill" />
                      {match[0] === 4 ? '漫游中' : match[0] ? '玩雪中' : '玩雪'}
                    </button>
                    <button aria-label="冬日收藏" className="winterLink" onClick={() => nav('winter')}>
                      <TreeEvergreen weight="fill" size={19} />
                      {pending ? '拆礼物 · ' + pending : rest && t.demo ? '试玩礼物' : '冬日收藏'}
                    </button>
                    {!rest && (
                      <button onClick={() => nav('write')} disabled={focus || paused}>
                        <NotePencil size={18} />
                        雪地写字
                      </button>
                    )}
                  </div>
                ) : rest ? (
                  <div className="resttip">
                    <Coffee size={21} />
                    让眼睛歇一会儿，看看远处。
                  </div>
                ) : (
                  <Next
                    icon={NotePencil}
                    title="雪地写字"
                    value={free ? '制作贺卡' : '休息时开放'}
                    go={() => nav('write')}
                    disabled={focus || paused}
                  />
                )}
              </div>
              <div className="foot">
                <button
                  className="openCal"
                  aria-label="专注日历"
                  title="打开专注日历"
                  onClick={() => nav('calendar')}
                >
                  <CalendarBlank size={16} />
                  今日 {day.rounds} 轮 · {day.minutes} 分钟 <CaretRight size={12} />
                </button>
                {native && (
                  <button className="journalEntry" aria-label="村庄日记" onClick={() => nav('journal')}>
                    <BookOpenText weight="duotone" size={16} />
                    日记{mail && <i className="mailDot" title="有新信" />}
                  </button>
                )}
                {native && (
                  <button className="seasonLink" aria-label="村庄四季与节日" onClick={() => nav('seasons')}>
                    <TreeEvergreen weight="duotone" />
                    四季
                  </button>
                )}
                {free ? (
                  <button onClick={() => begin(true)}>
                    <FastForward weight="fill" />
                    试玩 15 秒
                  </button>
                ) : (
                  <button onClick={() => key('hideSnow')}>
                    {silent || cfg.zone === 3 ? '显示雪景' : '暂时隐藏雪景'}
                  </button>
                )}
              </div>
            </div>
            {panel && (
              <section className="drawer" aria-label={titles[panel]}>
                <div className="drawerHead">
                  <button
                    onClick={() =>
                      nav(
                        panel === 'journal'
                          ? returnTo
                          : panel === 'growth'
                            ? 'park'
                            : panel === 'people'
                              ? 'buddy'
                              : '',
                      )
                    }
                    aria-label="返回"
                  >
                    <ArrowLeft />
                  </button>
                  <h2>{panel === 'calendar' && weekly ? '一周灯火' : titles[panel]}</h2>
                  {panel === 'seasons' && (
                    <button className="drawMore" onClick={() => nav('journal')}>
                      <BookOpenText size={16} />
                      村庄日记{mail && <i className="mailDot" />}
                    </button>
                  )}
                  {panel === 'journal' && (
                    <button className="drawMore" onClick={() => nav('seasons')}>
                      四季
                    </button>
                  )}
                  {panel === 'people' && native && (
                    <button className="drawMore" onClick={() => nav('journal')}>
                      <BookOpenText size={16} />
                      村庄日记{mail && <i className="mailDot" />}
                    </button>
                  )}
                  {panel === 'journal' && (
                    <button className="drawMore" onClick={() => nav('people')}>
                      雪人生活
                    </button>
                  )}
                  {panel === 'buddy' && native && (
                    <button className="drawMore" onClick={() => nav('people')}>
                      雪人生活
                    </button>
                  )}
                  {panel === 'buddy' && native && (
                    <button className="drawMore" onClick={() => nav('park')}>
                      <Campfire size={16} />
                      雪人乐园
                    </button>
                  )}
                  {panel === 'park' && native && (
                    <button className="drawMore" onClick={() => nav('growth')}>
                      <TreeEvergreen size={16} />
                      村庄成长
                    </button>
                  )}
                  {panel === 'park' && native && (
                    <button
                      className="drawMore"
                      onClick={() => {
                        if (match[0]) send('activity 0')
                        nav('buddy')
                      }}
                    >
                      堆雪人
                    </button>
                  )}
                  {panel === 'snow' && native && (
                    <button className="drawMore" onClick={() => nav('scene')}>
                      <TreeEvergreen size={17} />
                      布置冬景
                    </button>
                  )}
                  {panel === 'calendar' && (
                    <button className="drawMore" onClick={() => setWeekly(!weekly)}>
                      <CalendarBlank size={16} />
                      {weekly ? '返回月历' : '一周灯火'}
                    </button>
                  )}
                </div>
                {panel === 'park' && native && (
                  <Playground
                    cfg={cfg}
                    change={change}
                    match={match}
                    friends={friends}
                    rounds={Math.min(8, day.rounds)}
                    blocked={blocked}
                    send={send}
                    canPlay={free || t.phase === 'rest'}
                    Toggle={Toggle}
                  />
                )}
                {panel === 'seasons' && native && (
                  <Seasons
                    date={day.date}
                    season={season}
                    holiday={holiday}
                    people={locals}
                    birthdays={birthdays}
                    mark={mark}
                    send={send}
                    go={nav}
                    cfg={cfg}
                    change={change}
                    available={(free || t.phase === 'rest') && !match[0] && !meeting}
                    weather={sky}
                    moon={moon}
                    light={light}
                  />
                )}
                {panel === 'growth' && native && (
                  <Growth
                    progress={village}
                    cfg={cfg}
                    send={send}
                    change={change}
                    available={(free || t.phase === 'rest') && !match[0]}
                  />
                )}
                {panel === 'calendar' && (
                  <Calendar
                    days={days}
                    today={day.date}
                    weekly={weekly}
                    send={native ? send : null}
                    available={(free || t.phase === 'rest') && !match[0]}
                    lights={cfg.lights}
                  />
                )}
                {panel === 'scene' && native && (
                  <div className="decor">
                    <div className="decorPreview">
                      <Valley light={light} preview lights={cfg.lights} />
                      <span>
                        {['', '晴昼', '晨昏', '雪夜'][light]}
                        {cfg.sky === 0 ? ' · 自动' : ''}
                      </span>
                    </div>
                    {[
                      ['昼夜光线', 'sky', ['自动', '白天', '晨昏', '夜晚']],
                      ['飘雪屏幕', 'screens', ['主屏', '跟随面板', '全部屏幕']],
                      ['桌面木屋', 'cabin', ['关闭', '左下角', '右下角']],
                      ['景物大小', 'sceneSize', [75, 100, 125]],
                    ].map(([label, key, items]) => (
                      <div key={key} className="decorOptions">
                        <b>{label}</b>
                        <div className="pills" role="group" aria-label={label}>
                          {items.map((v, i) => {
                            const set = key === 'sceneSize' ? v : i
                            return (
                              <button
                                key={v}
                                aria-pressed={cfg[key] === set}
                                onClick={() =>
                                  change(
                                    key === 'cabin' && set ? { cabin: set, groveSpot: 0 } : { [key]: set },
                                  )
                                }
                              >
                                {key === 'sceneSize' ? v + '%' : v}
                              </button>
                            )
                          })}
                        </div>
                      </div>
                    ))}
                    <Toggle checked={cfg.lights} onChange={(lights) => change({ lights })}>
                      木屋灯光与炊烟
                    </Toggle>
                    <Toggle checked={cfg.lively} onChange={(lively) => change({ lively })}>
                      雪人眨眼、看向鼠标和回应伙伴
                    </Toggle>
                    <Toggle checked={cfg.roam} onChange={(roam) => change({ roam })}>
                      空闲和休息时，雪人会散步
                    </Toggle>
                    <p>
                      {cfg.groveSpot
                        ? '当前显示常驻森林。选择木屋位置可切回木屋。'
                        : cfg.roam
                          ? '堆好的雪人会在附近走走，再回到原位。'
                          : cfg.screens === 2
                            ? '各屏幕独立飘雪，木屋跟随计时面板。'
                            : cfg.screens === 1
                              ? '把计时面板拖到另一块屏幕，飘雪和木屋跟着走。'
                              : '自动光线随本机时间变化，木屋可穿透鼠标。'}
                    </p>
                    <button className="blue apply" onClick={() => nav('')}>
                      完成
                    </button>
                  </div>
                )}
                {panel === 'winter' && (
                  <Collection
                    book={book}
                    setBook={setBook}
                    demo={t.demo && rest}
                    canWrite={free || rest}
                    write={(i) => {
                      setStamp(i)
                      nav('write')
                    }}
                  />
                )}
                {panel === 'journal' && native && (
                  <Diary
                    book={diary}
                    roster={roster}
                    editions={editions}
                    days={days}
                    today={day.date}
                    opened={opened}
                    readLetter={readLetter}
                    error={journalError}
                    visit={() => nav('people')}
                  />
                )}
                {panel === 'people' && native && (
                  <People
                    roster={roster}
                    meeting={meeting}
                    slot={slot}
                    cfg={cfg}
                    change={change}
                    send={send}
                    portraits={outfits}
                    Toggle={Toggle}
                    available={(free || t.phase === 'rest') && !match[0]}
                    build={(i) => {
                      sculpt(9, i)
                      nav('buddy')
                    }}
                  />
                )}
                {panel === 'buddy' && native && (
                  <div className="workshop">
                    <div className="family">
                      {[0, 1, 2, 3].map((i) => (
                        <button
                          key={i}
                          className="slot"
                          aria-label={'雪人 ' + (i + 1)}
                          aria-pressed={slot === i}
                          title={used & (1 << i) ? '选中雪人' : '在这里堆新雪人'}
                          onClick={() => sculpt(9, i)}
                        >
                          {used & (1 << i) ? '雪人' : '＋'}
                          {i + 1}
                        </button>
                      ))}
                      <button className="tuck" onClick={() => sculpt(10)}>
                        {tucked ? '全部显示' : '全部收起'}
                      </button>
                    </div>
                    <div className="costumes">
                      {styles.map((label, i) => (
                        <button key={label} aria-pressed={look === i} onClick={() => sculpt(3, i)}>
                          <img src={outfits[i]} alt="" />
                          {label}
                        </button>
                      ))}
                    </div>
                    <div className="trim">
                      <b>围巾</b>
                      {['随装扮', '莓红', '松绿', '靛蓝'].map((item, i) => (
                        <button
                          key={i}
                          title={item}
                          aria-label={'围巾' + item}
                          aria-pressed={scarf === i}
                          onClick={() => sculpt(11, i)}
                        >
                          <i />
                        </button>
                      ))}
                      <b>表情</b>
                      <button
                        className="expression"
                        title="切换表情"
                        onClick={() => sculpt(12, (face + 1) % 3)}
                      >
                        {['微笑', '眯眼', '惊喜'][face]} ↻
                      </button>
                    </div>
                    <div className="parts">
                      <b>身形</b>
                      <div className="pills">
                        {[2, 3].map((n) => (
                          <button
                            key={n}
                            aria-pressed={parts === n}
                            disabled={!!stage}
                            onClick={() => sculpt(8, n)}
                          >
                            {n === 2 ? '两层 · 圆滚滚' : '三层 · 高个子'}
                          </button>
                        ))}
                      </div>
                    </div>
                    <div className="step sizeStep">
                      <b>大小</b>
                      <button aria-label="缩小雪人" disabled={zoom <= 60} onClick={() => sculpt(4, -10)}>
                        <Minus />
                      </button>
                      <span>{zoom}%</span>
                      <button aria-label="放大雪人" disabled={zoom >= 170} onClick={() => sculpt(4, 10)}>
                        <Plus />
                      </button>
                    </div>
                    <Toggle checked={!!pass} onChange={() => sculpt(6)}>
                      这位雪人穿透鼠标
                    </Toggle>
                    <div className="sculptNote">
                      {tucked
                        ? '雪人已收起。点「全部显示」恢复到桌面。'
                        : !stage
                          ? '选择空位，放下雪球后拖动滚大或点按加层。'
                          : pass
                            ? '鼠标穿透中，可在这里继续堆或推倒。'
                            : stage < parts
                              ? '已堆 ' + stage + ' / ' + parts + ' 层 · 雪球在计时面板旁'
                              : '可拖动或右键换装，选上方空位再堆一位。'}
                    </div>
                    <div className="buddyActions">
                      {stage > 0 && (
                        <button
                          className="knock"
                          title="推倒会清除这位雪人的名字和友谊"
                          onClick={() => sculpt(5)}
                        >
                          推倒
                        </button>
                      )}
                      <button
                        className="blue"
                        onClick={() =>
                          tucked && stage ? sculpt(10) : stage ? sculpt(2) : sculpt(1, parts)
                        }
                      >
                        {tucked && stage
                          ? '显示全部雪人'
                          : !stage
                            ? '放下第一颗雪球'
                            : stage < parts
                              ? '再堆一层'
                              : '打个招呼'}
                      </button>
                    </div>
                  </div>
                )}
                {panel === 'time' && (
                  <>
                    <p>每完成 4 轮专注，安排一次长休息。</p>
                    {['专注', '短休息', '长休息'].map((l, i) => (
                      <div className="step" key={l}>
                        <b>{l}</b>
                        <button
                          aria-label={'减少' + l}
                          onClick={() => setDuration(i, Number(draft[i]) - 1)}
                        >
                          <Minus />
                        </button>
                        <input
                          type="number"
                          aria-label={l + '分钟'}
                          min="1"
                          max={i === 0 ? 120 : 60}
                          value={draft[i]}
                          onChange={(e) => {
                            let q = [...draft]
                            q[i] = e.target.value
                            setDraft(q)
                          }}
                          onBlur={(e) => setDuration(i, Math.round(+e.target.value) || 1)}
                        />
                        <span>分</span>
                        <button aria-label={'增加' + l} onClick={() => setDuration(i, +draft[i] + 1)}>
                          <Plus />
                        </button>
                      </div>
                    ))}
                    <Toggle checked={cfg.auto} onChange={(auto) => change({ auto })}>
                      休息后自动开始下一轮
                    </Toggle>
                    <button
                      className="blue apply"
                      onClick={() => {
                        change({
                          preset: 2,
                          custom: draft.map((n, i) =>
                            Math.max(1, Math.min(i ? 60 : 120, Math.round(+n) || 1)),
                          ),
                        })
                        nav('')
                      }}
                    >
                      应用时长
                    </button>
                  </>
                )}
                {panel === 'snow' && (
                  <>
                    <p className="snow-tip">
                      {cfg.style === 4
                        ? '动态 · 初雪渐密，中后段起风，休息前转小。'
                        : '预览浅色与深色背景。白底阅读可选「醒目」。'}
                    </p>
                    <div className="kinds">
                      {types.map((l, i) => (
                        <button
                          key={i}
                          aria-pressed={i === cfg.style}
                          onClick={() => {
                            setSilent(false)
                            change({ style: i, zone: cfg.zone === 3 ? 0 : cfg.zone })
                          }}
                        >
                          <div>
                            <Snow type={i} contrast={cfg.contrast} small preview phase="focus" />
                          </div>
                          {l}
                        </button>
                      ))}
                    </div>
                    <div className="clarity">
                      <b>雪花对比度</b>
                      <div className="pills" role="group" aria-label="雪花对比度">
                        {contrasts.map((label, i) => (
                          <button
                            key={i}
                            aria-pressed={cfg.contrast === i}
                            onClick={() => change({ contrast: i })}
                          >
                            {label}
                          </button>
                        ))}
                      </div>
                    </div>
                    {zones.map((z, i) => (
                      <button
                        key={i}
                        className="zone"
                        onClick={() => {
                          change({ zone: i })
                          setSilent(false)
                        }}
                        aria-pressed={cfg.zone === i}
                      >
                        <span>
                          <b>{z}</b>
                          <small>
                            {
                              [
                                native
                                  ? '窗沿积雪，最大化时只在两侧和底边下雪'
                                  : '避开工作窗口，雪落在窗口上沿',
                                '仅在任务栏上方下雪，适合看图和阅读',
                                '雪花掠过正文，鼠标可穿透点击',
                                '只保留计时和提醒',
                              ][i]
                            }
                          </small>
                        </span>
                        {cfg.zone === i && <Check weight="bold" />}
                      </button>
                    ))}
                    <button className="blue apply" onClick={() => nav('')}>
                      完成
                    </button>
                  </>
                )}
                {panel === 'sound' && (
                  <>
                    <div className="audioOptions">
                      {native && (
                        <>
                          <div className="alarmHeading">
                            <b>到点提醒</b>
                            <button
                              className="drawMore"
                              aria-label="测试提醒"
                              onClick={() => send('tryAlert')}
                            >
                              <Play weight="fill" size={13} />
                              测试提醒
                            </button>
                          </div>
                          <div className="decorOptions">
                            <b>提醒卡</b>
                            <div role="group" aria-label="提醒卡停留时间" className="pills">
                              {['关闭', '等我确认', '15 秒'].map((label, i) => (
                                <button
                                  key={i}
                                  aria-pressed={cfg.card === i}
                                  onClick={() => change({ card: i })}
                                >
                                  {label}
                                </button>
                              ))}
                            </div>
                          </div>
                        </>
                      )}
                      <Toggle
                        checked={cfg.chime}
                        onChange={(chime) => {
                          change({ chime })
                          if (!native && chime) {
                            ready()
                            ring()
                          }
                        }}
                      >
                        到点轻铃
                      </Toggle>
                      {native && (
                        <>
                          <label className="slider">
                            <Waveform size={18} />
                            <b>铃声音量</b>
                            <input
                              aria-label="铃声音量"
                              type="range"
                              min="1"
                              max="100"
                              value={cfg.bellVolume}
                              disabled={!cfg.chime}
                              onChange={(e) => change({ bellVolume: +e.target.value })}
                            />
                            <span>{cfg.bellVolume}%</span>
                          </label>
                          {cfg.card === 1 && cfg.chime && (
                            <Toggle
                              checked={cfg.repeatBell}
                              onChange={(repeatBell) => change({ repeatBell })}
                            >
                              未确认时，30 秒后再响一次
                            </Toggle>
                          )}
                          <p className={cfg.chime || cfg.card ? '' : 'alarmWarning'}>
                            {!cfg.chime && !cfg.card
                              ? '提醒已全部关闭。测试时仍会展示一张示例卡。'
                              : cfg.card
                                ? '收进托盘也会提醒。卡片上可延长休息或开始下一轮。'
                                : '只播放轻铃。测试时会额外展示一张示例卡。'}
                          </p>
                        </>
                      )}
                      <div className="alarmHeading ambientHead">
                        <b>环境音</b>
                        <span>专注时播放，可叠加</span>
                      </div>
                      {tunes.map((l, i) => {
                        const Icon = [CloudSnow, Fire, Wind][i]
                        return (
                          <label className="slider" key={i}>
                            <Icon size={18} />
                            <b>{l}</b>
                            <input
                              type="range"
                              aria-label={l}
                              value={cfg.melody[i]}
                              onChange={(e) => {
                                ready()
                                let m = [...cfg.melody]
                                m[i] = +e.target.value
                                change({ melody: m })
                              }}
                            />
                            <span>{cfg.melody[i]}%</span>
                          </label>
                        )
                      })}
                    </div>
                    <button className="blue apply" onClick={() => nav('')}>
                      完成
                    </button>
                  </>
                )}
                {panel === 'info' && (
                  <div className="intro">
                    <h3>雪间 · SnowPause</h3>
                    <p>{native ? 'Windows x64 体验版　0.16.0' : '交互预览　·　仅在当前页面模拟桌面效果'}</p>
                    <b>专注时，让雪慢慢积起来</b>
                    <p>
                      从 25 或 50
                      分钟开始，也可以自定时长。完成一轮，积雪会在休息时融化。在「声音与提醒」可测试到点轻铃和提醒卡。15
                      秒试玩不记入今日统计。点击底部今日记录可进入专注日历。
                    </p>
                    <b>不打扰正在做的事</b>
                    <p>
                      {native
                        ? '拖动图画可移动面板。点减号收至托盘，右键托盘图标可操作计时和退出。'
                        : '点减号收起，再点右下角雪花返回。Windows 版可从系统托盘控制。'}{' '}
                      画面和统计留在本机。
                    </p>
                    <p>灵感来自 Esther 不二的 Snow Focus。独立设计与实现。</p>
                    <button className="blue apply" onClick={() => nav('')}>
                      知道了
                    </button>
                  </div>
                )}
              </section>
            )}
          </>
        )}
      </section>
      {!native && (
        <aside>
          <button aria-label="显示或收起雪间" onClick={() => (hidden ? open() : hide())}>
            <Snowflake size={20} weight="bold" />
            {hidden ? clock : '雪间'}
          </button>
        </aside>
      )}
    </main>
  )
}
