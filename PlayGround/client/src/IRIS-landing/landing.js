const root = document.documentElement
const art = document.querySelector('.art')
const themeButton = document.querySelector('.theme')
const motionButton = document.querySelector('.motion')
const reduced = matchMedia('(prefers-reduced-motion: reduce)')
const demo = document.querySelector('.watch')
const dialog = document.querySelector('dialog')
const movie = dialog.querySelector('video')
const canvas = document.querySelector('.stardust')
const ctx = canvas.getContext('2d')

function recall(key) {
  try { return localStorage.getItem(key) } catch { return null }
}

function remember(key, value) {
  try { localStorage.setItem(key, value) } catch { /* Private file preview */ }
}

function setTheme(theme) {
  root.dataset.theme = theme
  themeButton.setAttribute('aria-label', theme === 'dark' ? 'Switch to light mode' : 'Switch to dark mode')
  document.querySelector('meta[name=theme-color]').content = theme === 'dark' ? '#080e12' : '#edf4ef'
}

setTheme(recall('iris-landing-theme') === 'light' ? 'light' : 'dark')
themeButton.hidden = false
themeButton.addEventListener('click', () => {
  setTheme(root.dataset.theme === 'dark' ? 'light' : 'dark')
  remember('iris-landing-theme', root.dataset.theme)
  drawDust()
})

// A light layer of drifting particles suspended over the illustrated aperture.
const particles = Array.from({length: 215}, () => ({
  a: Math.random() * Math.PI * 2,
  r: .13 + Math.random() * .36,
  speed: (Math.random() - .3) * .105,
  pulse: .6 + Math.random() * 1.8,
  radius: .0005 + Math.random() ** 3 * .0016
}))
let time = 0
let previous = 0
let frame = 0
let paused = reduced.matches || recall('iris-landing-pause') === 'true'
let inView = true

function drawDust() {
  const side = canvas.width
  ctx.clearRect(0, 0, side, side)
  ctx.fillStyle = root.dataset.theme === 'dark' ? '#b6ffe1' : '#076645'
  for (const p of particles) {
    const a = p.a + time * p.speed
    const r = p.r + .006 * Math.sin(a * 7 + time)
    const flicker = (.5 + .5 * Math.cos(time * p.pulse + p.a * 4))
    ctx.globalAlpha = .07 + .84 * flicker ** 3
    ctx.beginPath()
    ctx.arc((.5 + r * Math.cos(a)) * side, (.5 + r * Math.sin(a)) * side, side * p.radius, 0, Math.PI * 2)
    ctx.fill()
  }
}

function tick(now) {
  if (now - previous >= 32) {
    time += Math.min(60, now - previous) / 1000
    previous = now
    drawDust()
  }
  frame = requestAnimationFrame(tick)
}

function updateMotion() {
  const still = paused || !inView || document.hidden || dialog.open
  root.dataset.paused = String(paused)
  root.dataset.still = String(still)
  motionButton.querySelector('span').textContent = paused ? 'Play animation' : 'Pause animation'
  cancelAnimationFrame(frame)
  if (!still) frame = requestAnimationFrame(tick)
}

new ResizeObserver(() => {
  canvas.width = canvas.height = Math.round(canvas.clientWidth * Math.min(2, devicePixelRatio))
  drawDust()
}).observe(art)

new IntersectionObserver(([entry]) => {
  inView = entry.isIntersecting
  updateMotion()
}).observe(art)
motionButton.hidden = false
motionButton.addEventListener('click', () => {
  paused = !paused
  remember('iris-landing-pause', paused)
  updateMotion()
})
reduced.addEventListener('change', () => {
  paused = reduced.matches
  updateMotion()
})
document.addEventListener('visibilitychange', updateMotion)
updateMotion()

window.addEventListener('pointermove', e => {
  if (root.dataset.still === 'true' || e.pointerType !== 'mouse') return
  art.style.setProperty('--dx', ((e.clientX / innerWidth - .5) * 13) + 'px')
  art.style.setProperty('--dy', ((e.clientY / innerHeight - .5) * 13) + 'px')
})

demo.addEventListener('click', e => {
  if (!dialog.showModal || e.ctrlKey || e.metaKey || e.shiftKey || e.altKey) return
  e.preventDefault()
  if (!movie.getAttribute('src')) movie.src = demo.href
  dialog.showModal()
  updateMotion()
  movie.play().catch(() => { /* Native controls remain available. */ })
})
dialog.querySelector('.close').addEventListener('click', () => dialog.close())
dialog.addEventListener('click', event => {
  if (event.target !== dialog) return
  const rect = dialog.getBoundingClientRect()
  if (event.clientX < rect.left || event.clientX > rect.right ||
      event.clientY < rect.top || event.clientY > rect.bottom) dialog.close()
})
dialog.addEventListener('close', () => {
  movie.pause()
  movie.currentTime = 0
  updateMotion()
  demo.focus({ preventScroll:true })
})
