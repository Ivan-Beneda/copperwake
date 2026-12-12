// Render a pair of white bitmap fonts and standard BMFont text descriptors.
// The development tools are local. Neither fonts nor a browser are needed at run time.
import { readFileSync, writeFileSync, existsSync, mkdirSync } from 'node:fs'
import { dirname, join, resolve } from 'node:path'
import { fileURLToPath } from 'node:url'
import { createRequire } from 'node:module'

const here = dirname(fileURLToPath(import.meta.url))
const output = resolve(process.argv[2] ?? join(here, '../../Content/Folio'))
const local = createRequire(join(process.cwd(), 'package.json'))
const { chromium } = local('playwright')
const alphabet = Array.from({ length: 95 }, (_, i) => String.fromCharCode(i + 32)).join('') +
  'ÁÄČĎÉĚÍĹĽŇÓÔÖŔŘŠŤÚŮÜÝŽáäčďéěíĺľňóôöŕřšťúůüýž´°•·–—…„“”‘’×'
const faces = [
  { file: 'Book', font: 'figtree', size: 56, weight: 625 },
  { file: 'Display', font: 'fraunces', size: 106, weight: 675 }
]

function save(name, value) {
  const path = join(output, name)
  const target = Buffer.from(value)
  if (existsSync(path)) {
    if (!readFileSync(path).equals(target)) throw Error('Different output at ' + path + '. Use a clean destination.')
  } else {
    writeFileSync(path, value, { flag: 'wx' })
    if (!readFileSync(path).equals(target)) throw Error('Verification failed at ' + name)
  }
  console.info(name, target.length, 'bytes')
}

mkdirSync(output, { recursive: true })
const browser = await chromium.launch({ channel: 'msedge', headless: true })
try {
  const page = await browser.newPage({ viewport: { width: 1000, height: 800 } })
  for (const face of faces) {
    const packagePath = dirname(local.resolve('@fontsource-variable/' + face.font))
    const data = (range) => readFileSync(join(packagePath, 'files',
        face.font + '-' + range + '-wght-normal.woff2')).toString('base64')
    const result = await page.evaluate(async ({ face, alphabet, latin, ext }) => {
      const fonts = []
      for (const [source, range] of [[latin, 'U+0000-00FF,U+2000-206F'], [ext, 'U+0100-024F']]) {
        const font = new FontFace('CourierAtlas', 'url(data:font/woff2;base64,' + source +
            ') format("woff2")', { weight: '100 900', unicodeRange: range })
        await font.load()
        document.fonts.add(font)
        fonts.push(font)
      }
      const canvas = document.createElement('canvas')
      const width = 1536
      const height = 1536
      canvas.width = width
      canvas.height = height
      const ctx = canvas.getContext('2d')
      ctx.font = face.weight + ' ' + face.size + 'px CourierAtlas'
      ctx.fillStyle = '#ffffff'
      ctx.fontKerning = 'normal'
      ctx.textRendering = 'geometricPrecision'
      const baseline = Math.round(face.size * .817)
      const glyphs = []
      let x = 1, y = 1, bottom = 0
      for (const ch of alphabet) {
        const metric = ctx.measureText(ch)
        const left = Math.ceil(metric.actualBoundingBoxLeft) + 2
        const rise = Math.ceil(metric.actualBoundingBoxAscent) + 2
        const w = Math.ceil(metric.actualBoundingBoxRight) + left + 2
        const h = Math.ceil(metric.actualBoundingBoxDescent) + rise + 2
        if (x + w > width - 1) { x = 1; y = bottom + 1 }
        bottom = Math.max(bottom, y + h)
        if (bottom > height) throw Error('Font outgrew its page')
        ctx.fillText(ch, x + left, y + rise)
        const id = ch.codePointAt(0)
        glyphs.push({ id, x, y, width: w, height: h,
          xoffset: -left, yoffset: baseline - rise, xadvance: Math.round(metric.width),
          page: 0, chnl: 8 })
        x += w + 1
      }

      // Capture pairs from the actual font shaping engine. Disable the page
      // before measuring the next typeface so identical CSS names never collide.
      const pairs = []
      const eligible = Array.from(alphabet).filter((ch) => /[a-zA-ZÁ-ž.,’]/u.test(ch))
      const advance = eligible.map((ch) => ctx.measureText(ch).width)
      for (const [j, first] of eligible.entries()) {
        for (const [k, second] of eligible.entries()) {
          const amount = Math.round(ctx.measureText(first + second).width - advance[j] - advance[k])
          if (Math.abs(amount) >= 1 && Math.abs(amount) < face.size * .17) {
            pairs.push({ first: first.codePointAt(0), second: second.codePointAt(0), amount })
          }
        }
      }
      const cropped = document.createElement('canvas')
      cropped.width = width
      cropped.height = bottom + 1
      cropped.getContext('2d').drawImage(canvas, 0, 0)
      for (const font of fonts) document.fonts.delete(font)
      return { glyphs, pairs, png: cropped.toDataURL(), width, height: bottom + 1, baseline }
    }, { face, alphabet, latin: data('latin'), ext: data('latin-ext') })
    const { glyphs, pairs, png, width, height, baseline } = result
    const list = (entry) => Object.entries(entry).map(([k, v]) => k + '=' + v).join(' ')
    const lines = [
      'info face="' + face.font + '" size=' + face.size + ' bold=0 italic=0 unicode=1 smooth=1 aa=1',
      'common lineHeight=' + face.size + ' base=' + baseline +
        ' scaleW=' + width + ' scaleH=' + height + ' pages=1 packed=0',
      'page id=0 file="' + face.file + '.png"',
      'chars count=' + glyphs.length,
      ...glyphs.map((g) => 'char ' + list(g)),
      'kernings count=' + pairs.length,
      ...pairs.map((k) => 'kerning ' + list(k))
    ]
    save(face.file + '.fnt', lines.join('\n') + '\n')
    save(face.file + '.png', Buffer.from(png.split(',')[1], 'base64'))
    save('License-' + face.font + '.txt', readFileSync(join(packagePath, 'LICENSE')))
  }
} finally {
  await browser.close()
}
