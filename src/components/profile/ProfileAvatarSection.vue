<script setup lang="ts">
import { ref, onMounted, onUnmounted } from 'vue'
import { Dialog, DialogContent } from '@/components/ui/dialog'
import BrandIcon from '@/components/ui/BrandIcon.vue'
import AvatarBalloons from './AvatarBalloons.vue'
import { gsap, prefersReducedMotion } from '@/lib/gsap'
import { useBirthdayEffects } from '@/composables/useBirthdayEffects'

defineProps<{
  isDark: boolean
}>()

const avatarOpen = ref(false)
const avatarRef = ref<HTMLElement | null>(null)
const particlesContainer = ref<HTMLElement | null>(null)
let orbitTimeline: gsap.core.Timeline | null = null
let orbitInterval: number | null = null
const { isBirthdayMonth } = useBirthdayEffects()

const rainbowColors = ['#FF0000', '#FF7F00', '#FFFF00', '#00FF00', '#0000FF', '#4B0082', '#9400D3', '#FF1493', '#00CED1', '#FF6347']
const goldColors = ['#FFD700', '#FFA500', '#FFEC8B', '#DAA520']
const allColors = [...rainbowColors, ...goldColors]

function createOrbitingParticles() {
  if (!particlesContainer.value || prefersReducedMotion()) return
  
  const particleCount = 8
  const avatarSize = avatarRef.value?.offsetWidth ?? 128
  const radius = avatarSize / 2 + 12
  const centerX = avatarSize / 2
  const centerY = avatarSize / 2
  
  for (let i = 0; i < particleCount; i++) {
    const particle = document.createElement('div')
    particle.className = 'absolute rounded-sm pointer-events-none'
    const size = 4 + Math.random() * 4
    particle.style.width = `${size}px`
    particle.style.height = `${size}px`
    particle.style.backgroundColor = allColors[Math.floor(Math.random() * allColors.length)]
    particle.style.opacity = '0.8'
    
    const startAngle = (i / particleCount) * Math.PI * 2
    particle.style.left = `${centerX}px`
    particle.style.top = `${centerY}px`
    particle.style.marginLeft = `-${size / 2}px`
    particle.style.marginTop = `-${size / 2}px`
    
    particlesContainer.value.appendChild(particle)
    
    const duration = 4 + Math.random() * 2
    
    const obj = { angle: startAngle }
    
    const timeline = gsap.timeline({ repeat: -1 })
    timeline.to(obj, {
      angle: startAngle + Math.PI * 2,
      duration: duration,
      ease: 'none',
      onUpdate: () => {
        const x = Math.cos(obj.angle) * radius
        const y = Math.sin(obj.angle) * radius
        particle.style.transform = `translate(${x}px, ${y}px)`
      }
    })
    
    if (orbitTimeline) {
      orbitTimeline.add(timeline, 0)
    }
  }
}

function clearParticles() {
  if (!particlesContainer.value) return
  particlesContainer.value.innerHTML = ''
}

function startOrbitCycle() {
  clearParticles()
  if (isBirthdayMonth.value) {
    createOrbitingParticles()
  }
}

onMounted(() => {
  if (!avatarRef.value) return
  
  if (!isBirthdayMonth.value) return
  
  orbitTimeline = gsap.timeline()
  
  startOrbitCycle()
  
  orbitInterval = window.setInterval(() => {
    startOrbitCycle()
  }, 120000) // 2 minutes
})

onUnmounted(() => {
  if (orbitTimeline) {
    orbitTimeline.kill()
  }
  if (orbitInterval) {
    clearInterval(orbitInterval)
  }
  clearParticles()
})
</script>

<template>
  <div class="mx-auto max-w-[1120px] px-4 sm:px-8">
    <div class="relative -mt-16 mb-5 sm:-mt-[88px]">
      <div
        ref="particlesContainer"
        class="absolute left-0 top-0 h-32 w-32 pointer-events-none sm:h-44 sm:w-44"
      />
      <div
        ref="avatarRef"
        data-avatar
        class="relative z-10 h-32 w-32 shrink-0 cursor-pointer sm:h-44 sm:w-44"
        @click="avatarOpen = true"
      >
        <div class="h-full w-full overflow-hidden rounded-sm bg-muted ring-4 ring-background">
          <AvatarBalloons :is-dark="isDark" />
          <img
            src="/profile/profile.webp?v=3"
            alt="Solomon Marvelous, vertical AI integrations expert based in Lagos, Nigeria"
            data-avatar-img
            class="w-full h-full object-cover"
            loading="eager"
            fetchpriority="high"
            decoding="auto"
            @error="(e) => (e.target as HTMLImageElement).style.display = 'none'"
          />
        </div>
      </div>

      <Dialog :open="avatarOpen" @update:open="avatarOpen = $event">
        <DialogContent :is-dark="isDark" @close="avatarOpen = false">
          <div
            class="rounded-sm overflow-hidden shadow-2xl w-[min(88vw,360px)] bg-card ring-1 ring-border"
          >
            <div class="relative">
              <img
                src="/profile/profile.webp?v=3"
                alt="Solomon Marvelous, vertical AI integrations expert based in Lagos, Nigeria"
                data-modal-img
                class="w-full aspect-square object-cover block"
              />
              <button
                type="button"
                class="absolute top-3 right-3 w-8 h-8 rounded-sm flex items-center justify-center text-[12px] backdrop-blur-sm transition-colors"
                :class="isDark ? 'bg-black/40 text-white hover:bg-black/60' : 'bg-white/60 text-black hover:bg-white/80'"
                @click="avatarOpen = false"
              >✕</button>
            </div>

            <div class="px-5 pt-4 pb-5">
              <p class="text-[15px] font-normal leading-snug text-foreground">Solomon Marvelous</p>
              <p class="text-[12px] mt-0.5 mb-4 leading-snug text-muted-foreground">Technology Leader - Founder &amp; CEO @JobBox | Connecting Companies With People, AI &amp; Data @Boltcliq. F.D.E / S.A / E.A</p>

              <div class="flex items-center gap-3 mb-4">
                <a
                  href="https://x.com/marvmargic"
                  target="_blank"
                  rel="noopener noreferrer"
                  class="flex items-center justify-center w-8 h-8 rounded-sm transition-colors bg-muted text-foreground hover:bg-accent"
                >
                  <BrandIcon name="x" :size="15" />
                </a>
                <a
                  href="https://linkedin.com/in/superdeveloper"
                  target="_blank"
                  rel="noopener noreferrer"
                  class="flex items-center justify-center w-8 h-8 rounded-sm transition-colors bg-muted text-foreground hover:bg-accent"
                >
                  <BrandIcon name="linkedin" :size="18" />
                </a>
                <a
                  href="https://github.com/solomonmarvel97"
                  target="_blank"
                  rel="noopener noreferrer"
                  class="flex items-center justify-center w-8 h-8 rounded-sm transition-colors bg-muted text-foreground hover:bg-accent"
                >
                  <BrandIcon name="github" :size="18" />
                </a>
                <a
                  href="https://docs.google.com/document/d/1G5WJOKDGw8FgIhJObvLY5wW3E5nl87iklANG676QOh8/edit?usp=sharing"
                  target="_blank"
                  rel="noopener noreferrer"
                  class="flex items-center justify-center w-8 h-8 rounded-sm transition-colors bg-muted text-foreground hover:bg-accent"
                  aria-label="Solomon Marvelous resume"
                >
                  <BrandIcon name="google-docs" :size="18" />
                </a>
              </div>

              <a
                href="https://linkedin.com/in/superdeveloper"
                target="_blank"
                rel="noopener noreferrer"
                class="btn btn-primary w-full"
              >
                <BrandIcon name="linkedin" :size="18" />
                Connect on LinkedIn
              </a>
            </div>
          </div>
        </DialogContent>
      </Dialog>
    </div>
  </div>
</template>
