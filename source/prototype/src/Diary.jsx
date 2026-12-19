import React, { useMemo, useState } from 'react'
import {
  CaretLeft,
  CaretRight,
  BookOpenText,
  EnvelopeSimple,
  EnvelopeOpen,
  Gift,
  House,
  Footprints,
  TreeEvergreen,
  StarFour,
  BellSimple,
  Jar,
  Lightbulb,
  Snowflake,
  BookmarkSimple,
  MusicNotes,
  Coffee,
  ArrowRight,
  Stamp,
  Star,
  Hourglass,
  LightbulbFilament,
  Cake,
} from '@phosphor-icons/react'
import { daysInBook, describe, forResident, keepsakes, exampleBook, who, outings, shortDate, moment } from './diary'
import { seasonOf, scenes, specialGifts, specialLetter } from './seasons'
import { scenePicture } from './Seasons'
import { friendship } from './relationships'
import './diary.css'
import visit from './visit1.webp'
import exchange from './visit2.webp'
import stroll from './visit3.webp'
import woods from './park22.webp'
import village from './grow5.webp'
const icons = [null, House, Gift, Footprints, TreeEvergreen]
const art = [village, visit, exchange, stroll, woods]
const objects = [BellSimple, BookmarkSimple, TreeEvergreen, Jar, MusicNotes, Coffee, Lightbulb, Snowflake]
const specialsIcons = [Star, Hourglass, LightbulbFilament, Cake]
const tabs = [
  ['日记', BookOpenText],
  ['礼物', Gift],
  ['来信', EnvelopeSimple],
]
function Letter({ letter, close }) {
  return (
    <article className="letterPage">
      <div className="postmark">
        <span>
          {shortDate(letter.date)} · {letter.special ? '节日来信' : letter.time.slice(0, 5)}
        </span>
        <Stamp size={30} weight="duotone" />
      </div>
      <h3>{letter.subject}</h3>
      <p>给桌前的你</p>
      <p>{letter.body}</p>
      <p>{letter.ending}</p>
      <div className="signature">时常想起你的　{letter.from.name}</div>
      <button onClick={close}>
        <CaretLeft />
        回到信箱
      </button>
    </article>
  )
}
export function Diary({ book, roster, editions, days, today, opened, readLetter, error, visit: goVisit }) {
  const [tab, selectTab] = useState(0),
    [person, setPerson] = useState(''),
    [cursor, turn] = useState(''),
    [letter, open] = useState(null),
    [demo, trial] = useState(false),
    [limit, more] = useState(24)
  const archive = useMemo(() => (demo ? exampleBook(today) : book), [demo, today, book])
  const residents = new Map()
  if (!demo)
    for (const p of roster?.people || []) if (p.state === 2) residents.set(who(p, editions), p.name)
  for (const [id, name] of archive.names)
    if (!residents.has(id)) residents.set(id, name + (demo ? '' : ' · 旧友'))
  const data = useMemo(() => forResident(archive, person), [archive, person])
  const specialDays = data.specials || []
  const dates = useMemo(
    () => daysInBook([...data.events, ...specialDays], person || demo ? null : days, today),
    [data, person, demo, days, today],
  )
  const date = dates.includes(cursor) ? cursor : today
  const idx = dates.indexOf(date)
  const events = data.events.filter((e) => e.date === date)
  const todayExtras = specialDays.filter((e) => e.date === date)
  const cover = todayExtras[0]
  const page = events[0],
    focus = !demo && !person && days[date]
  const unseen = (l) => !demo && !opened[l.id]
  const unread = data.letters.filter(unseen).length
  const choose = (next) => {
    selectTab(next)
    open(null)
    more(24)
  }
  const filter = (id) => {
    setPerson(id)
    turn('')
    open(null)
    more(24)
  }
  const sample = () => {
    trial(!demo)
    filter('')
    choose(0)
  }
  const read = (l) => {
    choose(2)
    open(l)
    if (!demo) readLetter(l.id)
  }
  const mark = tab === 1 ? data.gifts.length : tab === 2 ? data.letters.length : events.length
  const items = tab === 1 ? data.gifts : data.letters
  const letterCount = data.letters.length
  const heading = cover
    ? scenes[cover.kind + 3]
    : page
      ? [
          '',
          '门前的热可可',
          !demo && seasonOf(date) ? '两份小礼物' : '两份冬日礼物',
          !demo && seasonOf(date) ? '并肩散步' : '雪地里的两行脚印',
          '沿着林间小路',
        ][page.kind]
      : focus
        ? '村里的灯亮了'
        : '等一行新脚印'
  return (
    <div className="villageBook">
      <div className="diaryFilter">
        <select aria-label="查看谁的记忆" value={person} onChange={(e) => filter(e.target.value)}>
          <option value="">全村的记忆</option>
          {[...residents].map(([id, name]) => (
            <option key={id} value={id}>
              {+id[0] + 1} · {name}
            </option>
          ))}
        </select>
        {demo ? (
          <button className="sampleLink" onClick={sample}>
            示例 · 返回我的日记
          </button>
        ) : (
          <span>
            {data.events.length} 次同行　{data.gifts.length} 份礼物
          </span>
        )}
      </div>
      <div className="bookTabs">
        {tabs.map(([title, Icon], i) => (
          <button key={i} aria-pressed={tab === i} onClick={() => choose(i)}>
            <Icon size={17} weight="duotone" />
            {title}
            {i === 2 && unread > 0 && <i className="mailDot" title={unread + ' 封未读'} />}
          </button>
        ))}
      </div>
      {(error || book.skipped > 0) && !demo && (
        <small role="alert">部分记录未能读写，请检查本机日记文件。</small>
      )}
      {tab === 0 && (
        <div className="diaryDate">
          <button
            className="earlier"
            aria-label="上一篇"
            disabled={idx <= 0}
            onClick={() => {
              turn(dates[idx - 1])
              more(24)
            }}
          >
            <CaretLeft />
          </button>
          <button
            title="回到今天"
            onClick={() => {
              turn('')
              more(24)
            }}
          >
            {shortDate(date)}
            {date === today ? ' · 今天' : ' · 回今天'}
          </button>
          <button
            aria-label="下一篇"
            disabled={idx >= dates.length - 1}
            onClick={() => {
              turn(dates[idx + 1])
              more(24)
            }}
          >
            <CaretRight />
          </button>
        </div>
      )}
      <div className="bookScroll" key={[tab, person, date, demo, letter?.id].join(':')}>
        {tab === 0 && (
          <>
            <div className="diaryArt">
              <img
                src={
                  cover
                    ? scenePicture(cover.kind + 3)
                    : !demo && seasonOf(date)
                      ? scenePicture(seasonOf(date))
                      : art[page?.kind || 0]
                }
                alt=""
              />
              <strong>{heading}</strong>
              {focus && (
                <span>
                  专注 {focus.rounds} 轮 · {focus.minutes} 分钟
                </span>
              )}
            </div>
            {todayExtras.map((entry) => {
              const l = specialLetter(entry),
                Icon = specialsIcons[entry.kind - 1]
              return (
                <div className="storyRow" key={entry.id}>
                  <div className="storyIcon">
                    <Icon size={22} weight="duotone" />
                  </div>
                  <div>
                    <div className="storyLine">
                      <b>{entry.person ? entry.person.name + '的生日' : scenes[entry.kind + 3]}</b>
                      <button onClick={() => read(l)}>
                        <EnvelopeSimple size={15} />
                        {unseen(l) ? '读新信' : '读信'}
                      </button>
                    </div>
                    <p>
                      {l.from.name}寄来了一份{specialGifts[entry.kind - 1]}。
                    </p>
                    <small>节日限定 · {l.subject}</small>
                  </div>
                </div>
              )
            })}
            {!page && !cover && (
              <div className="bookEmpty">
                <b>{focus ? '今天的专注已记下' : '今天还没有同行的故事'}</b>
                <p>
                  {person
                    ? '邀请这位雪人出门，完整相约后就有新的回忆。'
                    : '两位雪人完成相约或森林漫游后，故事就会写在这里。'}
                </p>
                <div>
                  {!demo && (
                    <button onClick={goVisit}>
                      去相约 <ArrowRight />
                    </button>
                  )}
                  {!demo && !book.events.length && <button onClick={sample}>试读示例日记</button>}
                </div>
              </div>
            )}
            {cover && !demo && !book.events.length && (
              <button className="sampleLink" onClick={sample}>
                试读示例日记
              </button>
            )}
            {events.slice(0, limit).map((e) => {
              const Icon = icons[e.kind]
              return (
                <div key={e.id} className="storyRow">
                  <div className={'storyIcon k' + e.kind}>
                    <Icon size={21} weight="duotone" />
                  </div>
                  <div>
                    <div className="storyLine">
                      <b>{outings[e.kind]}</b>
                      <span>
                        {e.time.slice(0, 5)}
                        {e.automatic ? ' · 自动' : ''}
                        {moment(e) ? ' · ' + moment(e) : ''}
                      </span>
                      {e.letter && (!person || e.letter.from.id === person) && (
                        <button onClick={() => read(e.letter)}>
                          <EnvelopeSimple size={15} />
                          {unseen(e.letter) ? '读新信' : '读信'}
                        </button>
                      )}
                    </div>
                    <p>{describe(e)}</p>
                    <small>
                      {friendship(e.bond)} · 第 {e.bond} 次同行
                    </small>
                  </div>
                </div>
              )
            })}
          </>
        )}
        {tab === 1 && (
          <>
            <div className="shelfText">
              <b>{person ? '相关礼物' : '全村礼物架'}</b>
              <span>
                常规 {new Set(items.filter((g) => !g.special).map((g) => g.item)).size}/{keepsakes.length}
                　限定 {new Set(items.filter((g) => g.special).map((g) => g.item)).size}/
                {specialGifts.length}
              </span>
            </div>
            {!items.length && (
              <div className="bookEmpty">
                <Gift size={40} weight="duotone" />
                <b>第一份礼物会是什么？</b>
                <p>让两位雪人完整交换一次礼物，彼此收到的纪念品都会留在这里。</p>
                {!demo && (
                  <button onClick={goVisit}>
                    去换礼物 <ArrowRight />
                  </button>
                )}
              </div>
            )}
            <div className="giftShelf">
              {items.slice(0, limit).map((g) => {
                const Icon = (g.special ? specialsIcons : objects)[g.item]
                return (
                  <button
                    key={g.id}
                    onClick={() => {
                      turn(g.date)
                      choose(0)
                    }}
                    title="翻到相约当天"
                  >
                    <div className={'trinket t' + g.item}>
                      <Icon weight="duotone" size={36} />
                      <StarFour size={10} weight="fill" />
                    </div>
                    <b>{g.special ? '限定 · ' + specialGifts[g.item] : keepsakes[g.item]}</b>
                    <span>
                      {g.from.name} 送给 {g.to.name}
                    </span>
                    <small>
                      {shortDate(g.date)}
                      <CaretRight size={12} />
                    </small>
                  </button>
                )
              })}
            </div>
          </>
        )}
        {tab === 2 &&
          (letter ? (
            <Letter letter={letter} close={() => open(null)} />
          ) : (
            <>
              <div className="shelfText">
                <b>{person ? '寄来的信' : '村口信箱'}</b>
                <span>
                  {letterCount} 封来信　{unread} 封未读
                </span>
              </div>
              {!letterCount && (
                <div className="bookEmpty">
                  <EnvelopeOpen size={40} weight="duotone" />
                  <b>等雪人寄来一封信</b>
                  <p>每对雪人的第一段新记忆，都会收到发起者写给你的信。此后偶尔还会有新信。</p>
                </div>
              )}
              {data.letters.slice(0, limit).map((l) => (
                <button key={l.id} className="envelope" onClick={() => read(l)}>
                  {unseen(l) ? <EnvelopeSimple size={26} weight="duotone" /> : <EnvelopeOpen size={26} />}
                  <span>
                    <b>{l.subject}</b>
                    <small>
                      {l.from.name}　·　{shortDate(l.date)}
                    </small>
                  </span>
                  {unseen(l) && <i className="mailDot" />}
                  <CaretRight size={16} />
                </button>
              ))}
            </>
          ))}
        {!letter && mark > limit && (
          <button className="loadBook" onClick={() => more(limit + 24)}>
            展开更多
          </button>
        )}
      </div>
    </div>
  )
}
