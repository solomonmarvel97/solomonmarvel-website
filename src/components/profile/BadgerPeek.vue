<script setup lang="ts">
import { nextTick, onMounted, onUnmounted, ref } from 'vue'
import { gsap, prefersReducedMotion } from '@/lib/gsap'
import { createBadgerMotion } from './badgerMotion'
import { createBadgerScene, H, W, type BadgerScene } from './badgerScene'

/**
 * The honey badger looking over the top edge of a card. Put it in a `relative` box. He visits
 * at random times and leaves again; tap him and he flinches back
 * with his claws still on the card, lets go one paw at a time, and slips behind it.
 * A still picture shows until the 3D poses are loaded, and stays if WebGL is off.
 */
const up = ref(false)
const alive3d = ref(false)
const body = ref<HTMLElement | null>(null)
const root = ref<HTMLElement | null>(null)
const canvas = ref<HTMLCanvasElement | null>(null)
const motion = createBadgerMotion()
const still = prefersReducedMotion()

let scene: BadgerScene | null = null
let observer: IntersectionObserver | null = null
let moves: gsap.core.Timeline | null = null
let raf = 0
let mounted = true

/** Seconds. He is a visitor, not furniture: he stays a while, goes, and comes back when he likes. */
const FIRST_VISIT = [3, 9] as const
const STAY = [14, 32] as const
const AWAY = [25, 90] as const
/** After a tap he stays hidden a little longer than it takes to forget. */
const SHY = [7, 18] as const

let timer = 0

function later([min, max]: readonly [number, number], next: () => void) {
  window.clearTimeout(timer)
  timer = window.setTimeout(next, gsap.utils.random(min, max) * 1000)
}

/** Distances in pixels. `BEHIND` puts him fully below the card edge; `OVER` lifts a paw clear of it. */
const BEHIND = 150
const OVER = -14
const PAW_BEHIND = 50

const paws = () => gsap.utils.toArray<HTMLElement>('.badger-paw', root.value)
const pawWindow = (paw: HTMLElement) => paw.parentElement as HTMLElement
/** A gripping paw hangs in front of the card. A free paw is cut off at the edge, so it passes behind. */
const GRIP = 'inset(-60px -20px -40px -20px)'
const FREE = 'inset(-60px -20px 0px -20px)'

function letGo(tl: gsap.core.Timeline, paw: HTMLElement, at: number, turn: number) {
  tl.to(paw, { y: OVER, rotation: turn * 0.5, duration: 0.2, ease: 'power2.out' }, at)
    .set(pawWindow(paw), { clipPath: FREE }, at + 0.2)
    .to(paw, { y: PAW_BEHIND, rotation: turn * 1.6, duration: 0.24, ease: 'power2.in' }, at + 0.22)
}

function grab(tl: gsap.core.Timeline, paw: HTMLElement, at: number, turn: number) {
  tl.set(pawWindow(paw), { clipPath: FREE }, at)
    .fromTo(paw, { y: PAW_BEHIND, rotation: turn }, { y: OVER - 2, immediateRender: false, duration: 0.26, ease: 'power2.out' }, at)
    .set(pawWindow(paw), { clipPath: GRIP }, at + 0.27)
    .to(paw, { y: 0, rotation: 0, duration: 0.15, ease: 'power3.in' }, at + 0.28)
    .to(paw, { scaleY: 0.92, duration: 0.06, yoyo: true, repeat: 1 }, at + 0.43)
}

/** Paws first, then only the eyes, then the rest of him. */
function comeBack(tl: gsap.core.Timeline, at: number, careful: boolean) {
  const [left, right] = paws()
  grab(tl, right, at, 10)
  grab(tl, left, at + 0.16, -10)
  if (careful) {
    tl.fromTo(body.value, { y: BEHIND, scale: 0.95, rotation: 0 }, { y: 36, immediateRender: false, duration: 0.7, ease: 'power2.out' }, at + 0.6)
      .call(() => motion.focus(-26, 4, performance.now(), 700), [], at + 0.95)
      .call(() => motion.focus(26, 4, performance.now(), 700), [], at + 1.6)
      .call(() => motion.focus(0, 0, performance.now(), 500), [], at + 2.25)
      .call(() => motion.calm(), [], at + 2.4)
    at += 1.9
  }
  tl.to(body.value, { y: 0, scale: 1, rotation: 0, duration: 0.75, ease: 'back.out(1.3)' }, at + 0.6)
}

/** A different place along the card each time. The CSS value is the closest he gets to the right end. */
function pickSpot() {
  const el = root.value
  const card = el?.parentElement
  if (!el || !card) return
  el.style.right = ''
  const nearest = parseFloat(getComputedStyle(el).right)
  const furthest = card.clientWidth - el.offsetWidth - 16
  if (furthest > nearest) el.style.right = `${Math.round(gsap.utils.random(nearest, furthest))}px`
}

function arrive(careful: boolean) {
  up.value = true
  void nextTick(() => {
    if (!mounted) return
    pickSpot()
    gsap.set(body.value, { y: BEHIND, scale: 0.95, rotation: 0 })
    gsap.set(paws(), { y: PAW_BEHIND, scaleY: 1 })
    gsap.set(paws().map(pawWindow), { clipPath: FREE })
    if (!careful) motion.calm()
    moves = gsap.timeline({ onComplete: () => later(STAY, leave) })
    comeBack(moves, 0, careful)
  })
}

function goAway(until: readonly [number, number], careful: boolean) {
  up.value = false
  later(until, () => arrive(careful))
}

/** He has seen enough: a look to the side, then he lets go and sinks, in no hurry. */
function leave() {
  // Not while someone is playing with him.
  if (body.value?.matches(':hover')) return later([4, 8], leave)
  const [left, right] = paws()
  const side = Math.random() < 0.5 ? -1 : 1
  motion.focus(30 * side, 6, performance.now(), 3000)
  moves = gsap.timeline({ onComplete: () => goAway(AWAY, Math.random() < 0.5) })
    .to(body.value, { y: 14, rotation: 1.5 * side, duration: 0.7, ease: 'sine.inOut' }, 0.7)
  letGo(moves, side < 0 ? right : left, 1.2, 8 * side)
  letGo(moves, side < 0 ? left : right, 1.6, -8 * side)
  moves.to(body.value, { y: BEHIND, scale: 0.94, rotation: 3 * side, duration: 0.8, ease: 'power1.in' }, 1.55)
}

function duck() {
  if (moves?.isActive()) return
  window.clearTimeout(timer)
  const [left, right] = paws()
  motion.startle(performance.now())
  moves = gsap.timeline({ onComplete: () => goAway(SHY, true) })
    // Back off: the body jerks down and away, the claws dig in and hold his weight.
    .to(body.value, { y: 30, scale: 0.9, rotation: -1.5, duration: 0.17, ease: 'power3.out' }, 0)
    .to([left, right], { y: 2, scaleY: 0.94, duration: 0.12, ease: 'power2.out' }, 0.04)
    .to(body.value, { y: 25, rotation: 1, duration: 0.5, ease: 'sine.inOut' }, 0.17)
    .to([left, right], { y: 0, scaleY: 1, duration: 0.3 }, 0.4)
  // Then let go, one paw after the other, and sink as the second one leaves.
  letGo(moves, left, 0.85, -12)
  moves.to(body.value, { y: 44, rotation: -3, duration: 0.3, ease: 'sine.inOut' }, 0.9)
  letGo(moves, right, 1.12, 12)
  moves.to(body.value, { y: BEHIND, rotation: 2, scale: 0.88, duration: 0.42, ease: 'power2.in' }, 1.24)
}

function onMove(e: PointerEvent) {
  if (!root.value) return
  const box = root.value.getBoundingClientRect()
  motion.pointer(e.clientX - box.left - box.width / 2, e.clientY - box.top - box.height * 0.55, performance.now())
}

function tick(now: number) {
  scene?.draw(motion.step(now))
  raf = requestAnimationFrame(tick)
}

function stop() {
  cancelAnimationFrame(raf)
  raf = 0
}

onMounted(async () => {
  // Coming and going is all movement, so visitors who turned motion off do not see him.
  if (still) return
  later(FIRST_VISIT, () => arrive(false))
  if (!canvas.value || !root.value) return
  try {
    const made = await createBadgerScene(canvas.value)
    if (!mounted) return made.dispose()
    scene = made
  } catch (error) {
    console.warn('The badger stays still:', error)
    return
  }
  scene.draw(motion.step(performance.now()))
  alive3d.value = true
  canvas.value.addEventListener('webglcontextlost', () => { alive3d.value = false; stop() })
  window.addEventListener('pointermove', onMove, { passive: true })
  observer = new IntersectionObserver(([entry]) => {
    stop()
    if (entry.isIntersecting && alive3d.value) raf = requestAnimationFrame(tick)
  })
  observer.observe(root.value)
})

onUnmounted(() => {
  mounted = false
  window.clearTimeout(timer)
  moves?.kill()
  window.removeEventListener('pointermove', onMove)
  observer?.disconnect()
  stop()
  scene?.dispose()
})
</script>

<template>
  <div ref="root" class="badger-peek" v-show="up" aria-hidden="true">
    <!-- Clipped at the card edge, so he hides behind the card. -->
    <div class="badger-window">
      <div ref="body" class="badger-body" @click="duck">
        <div class="badger-lean">
          <img class="badger-tail" src="/badger/tail.webp" alt="" width="400" height="400" />
          <img v-show="!alive3d" class="badger-head" src="/badger/front.webp" alt="" :width="W" :height="H" />
          <canvas v-show="alive3d" ref="canvas" class="badger-head" :width="W" :height="H" />
        </div>
      </div>
    </div>
    <div v-for="side in ['left', 'right']" :key="side" class="badger-paw-window" :class="`badger-paw-window--${side}`">
      <div class="badger-paw"><img src="/badger/paw.webp" alt="" width="200" height="184" /></div>
    </div>
  </div>
</template>

<style scoped>
.badger-peek {
  position: absolute;
  right: 34px;
  bottom: 100%;
  width: 150px;
  height: 113px;
}
/* One-line card: keep his claws off the button on the right. */
@media (min-width: 560px) and (max-width: 1023px) {
  .badger-peek {
    right: 200px;
  }
}
.badger-window {
  position: absolute;
  inset: -24px -34px 0 -14px;
  overflow: hidden;
  pointer-events: none;
}
.badger-body {
  position: absolute;
  left: 14px;
  top: 24px;
  width: 150px;
  cursor: pointer;
  pointer-events: auto;
  transform-origin: 50% 100%;
}
.badger-lean {
  transition: transform 280ms cubic-bezier(0.3, 1.4, 0.5, 1);
}
.badger-body:hover .badger-lean {
  transform: translateY(-4px);
}
.badger-head {
  position: relative;
  display: block;
  width: 100%;
  height: auto;
  transform-origin: 50% 100%;
  animation: badger-breathe 3.3s ease-in-out infinite;
}
.badger-tail {
  position: absolute;
  left: 72px;
  top: 14px;
  width: 124px;
  max-width: none;
  height: auto;
  transform-origin: 40% 92%;
  animation: badger-wag 3.6s ease-in-out infinite;
}
.badger-body:hover .badger-tail {
  animation-duration: 1.4s;
}
/* Its bottom edge is the card edge; the paw hangs over it. */
.badger-paw-window {
  position: absolute;
  bottom: 0;
  width: 46px;
  height: 17px;
  pointer-events: none;
}
.badger-paw-window--left { left: 12px; }
.badger-paw-window--right { right: 12px; }
.badger-paw {
  width: 46px;
  transform-origin: 50% 30%;
}
.badger-paw img {
  display: block;
  width: 100%;
  max-width: none;
  height: auto;
}
.badger-paw-window--right img {
  animation: badger-tap 6.8s ease-in-out 3s infinite;
}
@keyframes badger-breathe {
  50% { transform: scale(1.006, 1.012); }
}
@keyframes badger-wag {
  0%, 100% { transform: rotate(-2deg); }
  38% { transform: rotate(6deg); }
  62% { transform: rotate(1deg); }
  80% { transform: rotate(4deg); }
}
@keyframes badger-tap {
  0%, 86%, 92%, 98%, 100% { transform: none; }
  89%, 95% { transform: translateY(-5px); }
}
@media (prefers-reduced-motion: reduce) {
  .badger-lean {
    transition: none;
  }
  .badger-head,
  .badger-tail,
  .badger-paw-window--right img {
    animation: none;
  }
}
</style>
