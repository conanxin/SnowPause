import React, { memo } from 'react'
import lit from './cabin1.png'
import dark from './cabin0.png'

// Use the same mountain profile at different hours. A new random skyline
// on each timer update would shimmer and make the clock harder to read.
const woods = Array.from({ length: 68 }, (_, i) => ({
  x: i * 6.5 - 5,
  y: 147 + Math.sin(i * 0.16) * 6,
  h: 8 + 15 * (0.5 + 0.5 * Math.sin(87 * i)) + 9 * (i % 3),
}))
export const Valley = memo(function Valley({ light, preview = false, lights = true }) {
  const id = preview ? 'sample' : 'scene'
  const [sky, horizon, mist, crag, slope, tree, near, snow, sun] = [
    [],
    ['#4688bb', '#cae9f7', '#f9fbef', '#789ebf', '#bad3e6', '#386584', '#194463', '#e3f2fc', '#fff9cd'],
    ['#5b548f', '#ffae85', '#ffe1b7', '#966d8c', '#e8afac', '#563f66', '#292e52', '#f5cfcc', '#ffedab'],
    ['#091c46', '#355789', '#8ca4cf', '#274470', '#5577a3', '#193355', '#102646', '#b7d5f1', '#fff6d1'],
  ][light]
  const ref = (name) => 'url(#' + id + name + ')'
  return (
    <svg className="valley" aria-hidden="true" viewBox="0 0 420 210" preserveAspectRatio="xMidYMid slice">
      <defs>
        <linearGradient id={id + 'sky'} x2="0" y2="1">
          <stop stopColor={sky} />
          <stop offset=".53" stopColor={horizon} />
          <stop offset=".72" stopColor={mist} />
        </linearGradient>
        <linearGradient id={id + 'shade'}>
          <stop stopColor="#031a40" stopOpacity=".77" />
          <stop offset=".415" stopColor="#062453" stopOpacity=".64" />
          <stop offset=".63" stopColor="#1c355d" stopOpacity="0" />
        </linearGradient>
        <linearGradient id={id + 'bank'} x2="0" y2="1">
          <stop stopColor={mist} />
          <stop offset="1" stopColor={slope} />
        </linearGradient>
        <radialGradient id={id + 'halo'}>
          <stop stopColor={sun} stopOpacity=".94" />
          <stop offset="1" stopColor={sun} stopOpacity="0" />
        </radialGradient>
        <g id={id + 'fir'}>
          <path
            fill="currentColor"
            d="M0 0l-12 36 6-3-12 23 8-3-13 24 10-4-14 25 27-6 27 6-14-25 10 4-13-24 8 3-12-23 6 3Z"
          />
          <path
            fill={snow}
            opacity=".83"
            d="M0 2L-10 33 -2 25 8 32 1 15Z M-3 32L-16 53 -3 46 8 50 0 42Z M-9 54L-20 73 -7 65 5 70 -3 63Z M-11 76L-24 95 -6 85 5 89 -7 82Z"
          />
        </g>
      </defs>
      <rect width="420" height="210" fill={ref('sky')} />
      {light === 3 &&
        woods.map(({ x }, i) => (
          <circle key={i} cx={x} cy={13 + ((i * 87) % 94)} r={i % 4 ? 0.7 : 1.25} fill="#fffef0" />
        ))}
      <g
        transform={
          'translate(' + (preview ? 137 : 253) + ' ' + (preview ? 79 : light === 2 ? 83 : 56) + ')'
        }
      >
        <circle r="61" fill={ref('halo')} />
        <circle r={light === 2 ? 17 : 13} fill={sun} />
      </g>
      <path
        fill={mist}
        opacity=".53"
        d="M0 87Q90 64 161 79L232 81 137 84 262 89 0 91ZM298 62L366 57 409 59 380 62 420 64Z"
      />
      <path
        fill={slope}
        d="M0 95L59 63 112 107 164 83 199 100 222 95 260 112 312 88 329 95 380 61 420 95V180H0Z"
      />
      <path
        fill={crag}
        d="M0 153L86 112 105 117 155 90 211 120 230 116 262 137 305 103 335 85 350 92 397 65 420 78V175H0Z"
      />
      <path
        fill={snow}
        d="M78 117L155 90 211 120 172 108 181 117 152 100 135 112 142 102ZM275 129L335 85 350 92 397 65 420 78 395 73 381 86 385 78 349 102 334 92 315 111 321 102Z"
      />
      <path fill={tree} opacity=".68" d="M0 124Q95 92 212 149L420 100V171H0Z" />
      <g color={tree}>
        {woods.map(({ x, y, h }, i) => (
          <use
            key={i}
            href={'#' + id + 'fir'}
            transform={'translate(' + x + ' ' + (y - h) + ') scale(' + h / 100 + ')'}
          />
        ))}
      </g>
      <path fill={ref('bank')} d="M0 145Q130 123 290 161Q335 117 420 136V210H0Z" />
      <path fill={snow} d="M0 161Q118 126 272 170Q372 137 420 158V210H0Z" />
      <g color={near}>
        {[
          [7, 53, 124],
          [103, 129, 47],
          [34, 102, 90],
          [176, 119, 51],
          [208, 111, 56],
          [380, 60, 124],
          [406, 32, 174],
          [352, 94, 65],
        ].map(([x, y, h]) => (
          <use
            key={x}
            href={'#' + id + 'fir'}
            transform={'translate(' + x + ' ' + y + ') scale(' + h / 100 + ')'}
          />
        ))}
      </g>
      <path fill={ref('bank')} d="M0 183Q65 152 183 187T420 172V210H0Z" />
      {preview ? (
        <image href={lights ? lit : dark} x="101" y="51" width="218" height="109" />
      ) : (
        <>
          <image href={lights ? lit : dark} x="190" y="72" width="227" height="113.5" />
          <path fill={ref('shade')} d="M0 0H420V210H0Z" />
        </>
      )}
    </svg>
  )
})
