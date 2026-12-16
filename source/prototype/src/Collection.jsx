import React, { useState } from 'react'
import { Gift, LockSimple, NotePencil } from '@phosphor-icons/react'
import { copies, designs, stamps, unwrap } from './winter'

// Five layered boughs with snow caps. Keep the scene static between unlocks.
function jitter(i, seed) {
  const n = Math.sin(127.1 * i + seed) * 43758.5453
  return n - Math.floor(n)
}
function Grove({ count, parcel }) {
  return (
    <svg viewBox="0 0 372 202" className="grove" aria-label="雪夜里的圣诞树" role="img">
      <defs>
        <linearGradient id="sky" x2="0" y2="1">
          <stop stopColor="#0a214b" />
          <stop offset=".6" stopColor="#29588a" />
          <stop offset="1" stopColor="#8db1cf" />
        </linearGradient>
        <linearGradient id="fir" x2=".8" y2="1">
          <stop stopColor="#499a99" />
          <stop offset=".55" stopColor="#11656a" />
          <stop offset="1" stopColor="#073a54" />
        </linearGradient>
        <radialGradient id="gold">
          <stop stopColor="#ffdc85" stopOpacity=".72" />
          <stop offset="1" stopColor="#ffca58" stopOpacity="0" />
        </radialGradient>
        <path id="spruce" d="M0 -64L-12 -37L-5 -40L-20 -19L-9 -23L-26 0H26L9 -23L20 -19L5 -40L12 -37Z" />
      </defs>
      <rect width="372" height="202" fill="url(#sky)" />
      <circle cx="303" cy="42" r="40" fill="url(#gold)" opacity=".52" />
      <circle cx="303" cy="42" r="15" fill="#fff2c4" />
      <circle cx="296" cy="37" r="14.5" fill="#294f7a" />
      <path fill="#4777a4" d="M0 120L56 90L95 114L143 91L180 115L262 78L290 101L336 88L372 112V168H0Z" />
      <path fill="#bedcf1" d="M225 95L262 78L290 101L263 88L255 92L257 86Z M29 104L56 90L76 103L56 97Z" />
      {Array.from({ length: 25 }, (_, i) => (
        <use
          key={i}
          href="#spruce"
          transform={
            'translate(' +
            i * 16 +
            ' ' +
            (136 + (i % 6) * 4) +
            ') scale(' +
            (0.42 + ((i * 37) % 9) * 0.072) +
            ')'
          }
          fill="#1a476a"
          opacity=".77"
        />
      ))}
      <path fill="#c8deef" d="M0 137Q72 151 130 145T262 148T372 129V202H0Z" />
      <g transform="translate(272 119)">
        <path fill="#884638" d="M0 12L26 -7L52 12V34H0Z" />
        <path d="M-3 13L26 -9L55 13" stroke="#f1fbff" strokeWidth="6" strokeLinecap="round" fill="none" />
        <path d="M8 14H17V25H8ZM35 14H44V25H35Z" fill="#ffe688" />
        <circle cx="12" cy="18" r="18" fill="url(#gold)" />
        <circle cx="40" cy="18" r="18" fill="url(#gold)" />
      </g>
      <path fill="#eef8fe" d="M0 147Q61 127 132 152T372 133V202H0Z" />
      {[0, 34, 75, 352, 377].map((x, i) => (
        <use
          key={i}
          href="#spruce"
          transform={
            'translate(' +
            x +
            ' ' +
            (168 + (i % 2) * 10) +
            ') scale(' +
            (i === 2 ? 0.79 : 1.35 + (i % 2) * 0.44) +
            ')'
          }
          fill="#133f59"
        />
      ))}
      <path d="M0 160Q95 187 204 171T372 161V202H0Z" fill="#d5e7f7" />
      <path d="M0 183Q124 157 222 180T372 178V202H0Z" fill="#f5fbff" />
      <ellipse cx="182" cy="177" rx="80" ry="8" fill="#6089ac" opacity=".22" />
      <g transform="translate(180 0)">
        <path d="M-7 112H7V176H-7Z" fill="#825047" />
        {[4, 3, 2, 1, 0].map((i) => (
          <g
            key={i}
            transform={
              'translate(0 ' +
              (26 + i * 20) +
              ') scale(' +
              (0.41 + i * 0.164) +
              ' ' +
              (0.51 + i * 0.134) +
              ')'
            }
          >
            <path
              d="M0 -8Q-20 25 -70 48Q-65 55 -44 52L-49 57Q-30 60 -19 56Q0 67 19 56Q35 62 47 57L44 52Q68 55 70 48Q22 24 0 -8"
              fill="url(#fir)"
              stroke="#114764"
              strokeWidth="1.5"
            />
            <path
              d="M0 -8Q-22 26 -70 48Q-59 53 -38 42Q-42 48 -34 47Q-7 39 0 28Q20 44 39 46L33 40Q52 51 70 48Q21 24 0 -8"
              fill="#c3e3ef"
            />
            <path
              d="M0 -8Q-22 26 -70 48Q-58 48 -37 38Q-21 40 0 25Q39 42 40 40Q60 48 70 48Q21 24 0 -8"
              fill="#f6fcff"
            />
            <path d="M-43 37Q-7 62 44 34" stroke="#f6b66a" strokeWidth="1.7" fill="none" />
            {[-36, -15, 7, 26, 39].map((x, j) => (
              <g key={j} transform={'translate(' + x + ' ' + (48 - x * x * 0.006) + ')'}>
                <circle r="6.6" fill="url(#gold)" />
                <circle r="2.2" fill="#ffdf85" />
              </g>
            ))}
          </g>
        ))}
        {[
          [0, 53],
          [-16, 80],
          [21, 95],
          [-31, 119],
          [4, 130],
          [39, 143],
        ].map(([x, y], i) => (
          <g key={i} transform={'translate(' + x + ' ' + y + ')'}>
            <circle
              r="5"
              fill={i < count ? ['#ed6053', '#ffc457', '#69ddd2'][i % 3] : '#284965'}
              stroke="#efd194"
            />
            {i < count && (
              <>
                <circle r="11" fill="url(#gold)" opacity=".6" />
                <circle cx="-1.5" cy="-1.5" r="1.7" fill="white" />
              </>
            )}
          </g>
        ))}
        <circle cx="0" cy="23" r="23" fill="url(#gold)" />
        <path
          d="M0 10L4 19L14 20L6 27L8 37L0 31L-9 37L-6 27L-14 20L-4 19Z"
          fill="#ffe692"
          stroke="#fff4ce"
        />
      </g>
      {Array.from({ length: 87 }, (_, i) => (
        <circle
          key={i}
          cx={jitter(i, 12.7) * 372}
          cy={jitter(i, 47.3) * 172}
          r={jitter(i, 61) * 1.16 + 0.42}
          fill="#f4fbff"
          opacity=".72"
        />
      ))}
      {parcel &&
        [
          [-29, 0, '#a93245'],
          [17, -3, '#d25434'],
          [42, 3, '#167578'],
        ].map(([x, y, c], i) => (
          <g key={i} transform={'translate(' + (176 + x) + ' ' + (171 + y) + ')'}>
            <rect x="-13" y="-12" width="26" height="21" rx="2" fill={c} />
            <path
              d="M-13 -7H13M0 -13V9M0 -12Q-18 -24 -8 -23Q-3 -23 0 -12Q18 -27 9 -24Z"
              stroke="#ffda83"
              strokeWidth="3"
              fill="none"
            />
          </g>
        ))}
    </svg>
  )
}

export function Collection({ book, setBook, write, canWrite, demo }) {
  const pending = book.earned - book.opened
  const [sample, setSample] = useState(false)
  const [chosen, select] = useState(() => (book.opened ? (book.opened - 1) % 6 : -1))
  const [fresh, setFresh] = useState(false)
  const count = Math.min(book.opened, 6)
  const preview = demo && !pending && !sample
  const next = book.opened % 6
  function open() {
    if (pending) {
      setBook(unwrap)
      select(next)
      setFresh(true)
    } else if (preview) {
      setSample(true)
      select(next)
      setFresh(false)
    }
  }
  const owned = chosen >= 0 && copies(book, chosen) > 0
  return (
    <div className="collection">
      <div className="scene">
        <Grove count={count} parcel={pending > 0 || preview} />
        <span>累计专注 {book.earned} 轮</span>
      </div>
      <div className="parcel">
        <strong aria-live="polite">
          {sample && !owned
            ? '试玩预览 · ' + designs[chosen]
            : fresh
              ? '收到「' + designs[chosen] + '」'
              : pending
                ? '树下有 ' + pending + ' 份礼物'
                : preview
                  ? '试拆一份冬日礼物'
                  : count === 6
                    ? '六枚邮票已集齐'
                    : '每完成一轮专注，树下多一份礼物'}
        </strong>
        {pending > 0 || preview ? (
          <button className="blue" onClick={open}>
            <Gift size={17} />
            {pending ? '拆礼物' : '试拆'}
          </button>
        ) : null}
      </div>
      <div className="albumTitle">
        <b>冬日邮票</b>
        <span>{count} / 6</span>
      </div>
      <div className="stamps">
        {designs.map((name, i) => {
          const have = copies(book, i)
          const see = have || (sample && i === next)
          return (
            <button
              key={i}
              disabled={!see}
              aria-label={see ? name : '未收集 ' + (i + 1)}
              aria-pressed={chosen === i}
              onClick={() => {
                select(i)
                setFresh(false)
              }}
            >
              {see ? <img src={stamps[i]} alt={name} /> : <LockSimple size={17} />}
              {have > 1 && <small>×{have}</small>}
            </button>
          )
        })}
      </div>
      <div className="albumFoot">
        <span>
          {sample && !owned
            ? '试玩邮票不存入收藏'
            : owned
              ? designs[chosen] + ' · 可重复使用'
              : '正式专注才计入收藏'}
        </span>
        <button disabled={!owned || !canWrite} onClick={() => write(chosen)}>
          <NotePencil size={17} />
          {canWrite ? '贴到贺卡' : '休息时写'}
        </button>
      </div>
    </div>
  )
}
