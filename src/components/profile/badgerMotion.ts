import { MAX_PITCH, MAX_YAW, type BadgerPose } from './badgerScene'

/**
 * How he moves, copied from real animals: the eyes jump to a target first, the head follows late and with
 * weight, and the eyes slide back to the middle as it arrives. He blinks on bigger looks and when idle.
 */
const EYE_X = 24
const EYE_Y = 15
const clamp = (v: number, limit: number) => Math.max(-limit, Math.min(limit, v))
const between = (a: number, b: number) => a + Math.random() * (b - a)

export function createBadgerMotion() {
  // All angles in degrees. `target` is where he wants to look in the world.
  let targetX = 0
  let targetY = 0
  let gazeX = 0
  let gazeY = 0
  let headX = 0
  let headY = 0
  let speedX = 0
  let speedY = 0
  let goalX = 0
  let goalY = 0
  let headStartsAt = 0
  let driftX = 0
  let driftY = 0
  let nextDrift = 0
  let nextGlance = 0
  let nextBlink = 1500
  let blinkAt = -1000
  let lastPointer = -Infinity
  let last = 0
  /** Until then he ignores the pointer: something else has his attention. */
  let busyUntil = 0
  let alarm = 0
  let alarmed = false

  function lookAt(x: number, y: number, now: number) {
    const jump = Math.hypot(x - targetX, y - targetY)
    if (jump > 16 && now - blinkAt > 900 && Math.random() < 0.55) blinkAt = now
    targetX = x
    targetY = y
  }

  /** The pointer, in pixels from his face. */
  function pointer(dx: number, dy: number, now: number) {
    lastPointer = now
    if (now < busyUntil) return
    lookAt((Math.atan(dx / 420) * 180) / Math.PI * 0.62, (Math.atan(dy / 420) * 180) / Math.PI * 0.42, now)
  }

  /** Look at one spot for a while, whatever the pointer does. */
  function focus(x: number, y: number, now: number, ms: number) {
    lookAt(x, y, now)
    busyUntil = now + ms
    nextGlance = now + ms
  }

  /** A sudden touch: a hard blink, then wide eyes straight at the visitor. */
  function startle(now: number) {
    focus(0, -3, now, 1800)
    blinkAt = now
    nextBlink = now + 2600
    alarmed = true
  }

  function calm() {
    alarmed = false
  }

  function step(now: number): BadgerPose {
    const dt = Math.min((now - last) / 1000, 0.05)
    last = now

    if (now - lastPointer > 4000 && now > nextGlance) {
      const rest = Math.random() < 0.4
      lookAt(rest ? between(-4, 4) : between(-34, 34), rest ? between(-2, 3) : between(-9, 13), now)
      nextGlance = now + between(1300, 4200)
    }
    if (now > nextDrift) {
      driftX = between(-0.9, 0.9)
      driftY = between(-0.6, 0.6)
      nextDrift = now + between(350, 1300)
    }

    // Eyes: nearly instant.
    const quick = 1 - Math.exp(-dt / 0.035)
    gazeX += (targetX + driftX - gazeX) * quick
    gazeY += (targetY + driftY - gazeY) * quick

    // Head: only bothers when the eyes are strained or have settled off centre, then moves like a weight on a spring.
    const wantX = clamp(targetX * 0.82, MAX_YAW)
    const wantY = clamp(targetY * 0.75, MAX_PITCH)
    const off = Math.hypot(wantX - goalX, wantY - goalY)
    if (off < 3) headStartsAt = now + 140
    else if (now > headStartsAt || off > 22) {
      goalX = wantX
      goalY = wantY
    }
    const stiffness = 42
    const damping = 11.6
    // Small steps keep the spring steady when frames are slow.
    for (let left = dt; left > 0; left -= 0.01) {
      const h = Math.min(left, 0.01)
      speedX += ((goalX - headX) * stiffness - speedX * damping) * h
      speedY += ((goalY - headY) * stiffness - speedY * damping) * h
      headX += speedX * h
      headY += speedY * h
    }
    alarm += ((alarmed ? 1 : 0) - alarm) * (1 - Math.exp(-dt / 0.12))
    const breath = Math.sin(now / 1000 * 1.9)
    const yaw = clamp(headX + Math.sin(now / 2300) * 0.5, MAX_YAW)
    const pitch = clamp(headY + breath * 0.45, MAX_PITCH)

    if (now > nextBlink) {
      blinkAt = now
      nextBlink = now + (Math.random() < 0.18 ? 320 : between(2400, 6200))
    }
    // Down fast, a short hold, up slower.
    const b = now - blinkAt
    const lid = b < 0 ? 0 : b < 75 ? b / 75 : b < 115 ? 1 : b < 285 ? Math.pow(1 - (b - 115) / 170, 1.6) : 0

    return {
      yaw,
      pitch,
      gazeX: clamp(gazeX - yaw, EYE_X),
      gazeY: clamp(gazeY - pitch, EYE_Y),
      lid,
      pupil: 0.385 + 0.012 * Math.sin(now / 1700) + 0.1 * alarm,
    }
  }

  return { pointer, focus, startle, calm, step }
}
