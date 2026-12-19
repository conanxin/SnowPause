import React, { useState, useEffect } from 'react'
import {
  House,
  Gift,
  Footprints,
  Play,
  Stop,
  PencilSimple,
  Heart,
  Check,
  Plus,
} from '@phosphor-icons/react'
import { natures, plans, shifts, hours, awake, friendship, validName } from './relationships'
const art = import.meta.glob('./visit*.webp', { eager: true, import: 'default' })
const icons = [House, Gift, Footprints]
const shorten = (s) => (Array.from(s).length > 4 ? Array.from(s).slice(0, 3).join('') + '…' : s)

export function People({ roster, meeting, send, slot, cfg, change, available, build, portraits, Toggle }) {
  const [chosen, pick] = useState(null),
    [partner, setPartner] = useState(-1),
    [kind, select] = useState(2)
  const [draft, edit] = useState(null),
    [feedback, note] = useState('')
  useEffect(() => {
    const host = window.chrome.webview
    function update({ data }) {
      if (data === 'profile saved') {
        edit(null)
        note('档案已保存')
      }
      if (data === 'profile error') note('保存失败，请检查名字和雪人状态。')
      if (data === 'meeting blocked') note('暂时无法出门，请检查全屏或雪人状态。')
      if (data === 'meeting stopped') note('相约已结束，本次不计入友谊。')
      if (data === 'meeting done') note('相约完成，友谊增加 1 次。')
      if (data === 'meeting preview') note('预览结束，没有改变友谊记录。')
    }
    host.addEventListener('message', update)
    send('roster')
    return () => {
      host.removeEventListener('message', update)
      send('meet leave')
    }
  }, [send])
  if (!roster) return <p>正在打开雪人的小屋…</p>
  const { people, bonds, hour, hidden } = roster
  const ready = people.filter((r) => r.state === 2)
  const demo = ready.length < 2
  const active = meeting?.kind > 0
  const current =
    active && !meeting.demo
      ? meeting.a
      : people[chosen]?.state === 2
        ? chosen
        : people[slot]?.state === 2
          ? slot
          : (ready[0]?.id ?? slot)
  const person = people[current]
  const others = ready
    .filter((r) => r.id !== current)
    .sort((x, y) => bonds[current][y.id] - bonds[current][x.id])
  const mate =
    active && !meeting.demo ? meeting.b : (others.find((r) => r.id === partner)?.id ?? others[0]?.id)
  const times = bonds[current][mate] || 0
  const action = active ? meeting.kind : kind
  const invite = demo || person.state !== 2
  if (draft && people[draft.id].state === 2) {
    const name = draft.name.trim()
    return (
      <div className="personEdit">
        <div className="portrait13">
          <img src={portraits[people[draft.id].look]} alt="" />
          <div>
            <b>雪人 {draft.id + 1}</b>
            <span>换装和移动会保留档案与友谊。</span>
          </div>
        </div>
        <label>
          名字
          <input
            autoComplete="off"
            maxLength={8}
            value={draft.name}
            onChange={(e) => {
              note('')
              edit({ ...draft, name: e.target.value })
            }}
            placeholder="给雪人取个名字"
          />
        </label>
        <b>性格</b>
        <div className="pills">
          {natures.map((s, i) => (
            <button key={s} aria-pressed={draft.nature === i} onClick={() => edit({ ...draft, nature: i })}>
              {s}
            </button>
          ))}
        </div>
        <small>
          {
            [
              '喜欢去朋友家串门，见面会用力挥手。',
              '喜欢交换小礼物，走路时会轻轻蹦跳。',
              '喜欢结伴散步，步子轻缓。',
            ][draft.nature]
          }
        </small>
        <b>作息</b>
        <div className="pills">
          {shifts.map((s, i) => (
            <button key={s} aria-pressed={draft.shift === i} onClick={() => edit({ ...draft, shift: i })}>
              {s}
            </button>
          ))}
        </div>
        <small>{hours[draft.shift]} 可自动相约，手动邀请不限时段。</small>
        <small role="status">
          {feedback ||
            (!validName(name) ? '请填写 1 到 8 个字，避开竖线。' : '推倒雪人会清除它的档案和相关友谊。')}
        </small>
        <div className="personActions">
          <button
            onClick={() => {
              note('')
              edit(null)
            }}
          >
            取消
          </button>
          <button
            className="blue"
            disabled={!validName(name)}
            onClick={() => send(['profile', draft.id, draft.nature, draft.shift, name].join(' '))}
          >
            <Check size={17} />
            保存档案
          </button>
        </div>
      </div>
    )
  }
  return (
    <div className="people13">
      <div className="peopleScene">
        <img src={art['./visit' + action + '.webp']} alt={plans[action - 1] + '场景示例'} />
        <div>
          <b>
            {active
              ? (meeting.demo ? '示例' : meeting.auto ? '自动相约' : '相约中') + ' · ' + plans[action - 1]
              : '冬日村庄 · ' + plans[action - 1]}
          </b>
          <span>{active ? meeting.left + ' 秒' : '场景示例'}</span>
        </div>
        {active && <i style={{ width: ((12 - meeting.left) * 100) / 12 + '%' }} />}
      </div>
      <div className="locals13">
        {people.map((p) => (
          <button
            key={p.id}
            disabled={active}
            aria-label={'居民 ' + (p.id + 1)}
            aria-pressed={p.id === current && p.state === 2}
            title={p.state === 2 ? p.name : '去堆雪人'}
            onClick={() => {
              if (p.state !== 2) {
                build(p.id)
                return
              }
              pick(p.id)
              setPartner(-1)
              note('')
            }}
          >
            {p.state === 2 ? (
              <>
                <img src={portraits[p.look]} alt="" />
                <b>{p.name}</b>
              </>
            ) : (
              <>
                <Plus size={12} />
                {p.state ? '继续' : '雪人 ' + (p.id + 1)}
              </>
            )}
          </button>
        ))}
      </div>
      {person.state === 2 ? (
        <div className="identity13">
          <span>
            {natures[person.nature]} · {shifts[person.shift]} ·{' '}
            {awake(person.shift, hour) ? '醒着' : '休息中'}
          </span>
          <button
            disabled={active}
            onClick={() => {
              pick(person.id)
              note('')
              edit(person)
            }}
          >
            <PencilSimple size={15} />
            编辑档案
          </button>
        </div>
      ) : (
        <div className="identity13">
          <b>先堆两位雪人，认识新朋友</b>
          <button onClick={() => build(current)}>去堆雪人</button>
        </div>
      )}
      {invite ? (
        <div className="bond13">可先用两位示例雪人预览，体验不计入友谊。</div>
      ) : (
        <div className="bond13">
          <label>
            邀请
            <select
              aria-label="邀请伙伴"
              disabled={active}
              value={mate}
              onChange={(e) => {
                setPartner(+e.target.value)
                note('')
              }}
            >
              {others.map((p) => (
                <option key={p.id} value={p.id}>
                  {p.id + 1} · {p.name}
                </option>
              ))}
            </select>
          </label>
          <span title="累计 1 次成为熟人，2 次成为好友，5 次成为挚友">
            <Heart weight="fill" size={15} /> {friendship(times)} · {times} 次
          </span>
        </div>
      )}
      <div className="activity13 pills">
        {plans.map((name, i) => {
          const Icon = icons[i]
          return (
            <button
              key={name}
              disabled={active}
              aria-pressed={action === i + 1}
              onClick={() => {
                note('')
                select(i + 1)
              }}
            >
              <Icon weight="duotone" size={16} />
              {name}
            </button>
          )
        })}
      </div>
      <Toggle
        checked={!!cfg.social}
        onChange={(social) => {
          change({ social })
          note('')
        }}
      >
        按作息自动相约
      </Toggle>
      <div role="status" className="meetNote">
        {active
          ? meeting.demo
            ? '示例雪人正在村庄里相约。'
            : shorten(people[meeting.a].name) +
              ' 邀请 ' +
              shorten(people[meeting.b].name) +
              ' · ' +
              plans[action - 1]
          : feedback ||
            (!available
              ? '空闲或休息时可相约，请先结束玩雪。'
              : hidden && !invite
                ? '请先在堆雪人页面点「全部显示」。'
                : cfg.social
                  ? '两位雪人醒着时自动出门，结束后间隔 3 分钟。'
                  : invite
                    ? '点击上方空位，就能堆自己的雪人。'
                    : '完整相约增加 1 次友谊，累计 5 次成为挚友。')}
      </div>
      <button
        className="blue"
        disabled={!active && (!available || (!invite && hidden))}
        onClick={() => {
          note('')
          send(
            active
              ? 'meet stop'
              : invite
                ? 'meet ' + kind + ' 0 3 1'
                : ['meet', kind, current, mate, 0].join(' '),
          )
        }}
      >
        {active ? (
          <>
            <Stop weight="fill" size={16} />
            结束相约
          </>
        ) : (
          <>
            <Play weight="fill" size={16} />
            {invite ? '预览' : '一起'}
            {plans[kind - 1]} · 12 秒
          </>
        )}
      </button>
    </div>
  )
}
