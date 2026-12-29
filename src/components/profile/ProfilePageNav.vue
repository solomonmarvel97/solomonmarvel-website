<script setup lang="ts">
import { computed, ref, watch, onMounted, onUnmounted } from 'vue'
import { useRoute } from 'vue-router'
import { PhList, PhX, PhDotsThreeVertical, PhImage, PhSun, PhMoon, PhMonitor } from '@phosphor-icons/vue'
import { haptic } from '@/lib/haptics'
import { useTheme } from '@/composables/useTheme'

defineProps<{
  isDark: boolean
}>()

const emit = defineEmits<{
  changeWallpaper: []
  toggleTheme: []
}>()

const route = useRoute()
const { mode } = useTheme()
const themeStates = {
  light: { icon: PhSun, label: 'Light theme. Switch to dark' },
  dark: { icon: PhMoon, label: 'Dark theme. Switch to match your device' },
  system: { icon: PhMonitor, label: 'Matching your device. Switch to light' },
}
const themeState = computed(() => themeStates[mode.value])
const menuOpen = ref(false)
const controlsOpen = ref(false)
const navRoot = ref<HTMLElement | null>(null)
let mqCleanup: (() => void) | undefined

const items = [
  { to: '/', label: 'Work', exact: true },
  { to: '/experience', label: 'Experience', exact: true },
  { to: '/about', label: 'About', exact: true },
] as const

function isActive(to: string, exact: boolean) {
  return exact ? route.path === to : route.path === to
}

function closeMenu() {
  if (!menuOpen.value) return
  menuOpen.value = false
  document.body.style.overflow = ''
}

function closeControls() {
  controlsOpen.value = false
}

function toggleMenu() {
  closeControls()
  menuOpen.value = !menuOpen.value
  document.body.style.overflow = menuOpen.value ? 'hidden' : ''
  if (menuOpen.value) haptic.toggleOpen()
  else haptic.toggleClose()
}

function toggleControls() {
  closeMenu()
  controlsOpen.value = !controlsOpen.value
  if (controlsOpen.value) haptic.toggleOpen()
  else haptic.toggleClose()
}

function onTheme() {
  emit('toggleTheme')
  haptic.tap()
  closeControls()
}

function onWallpaper() {
  emit('changeWallpaper')
  haptic.tap()
}

function onDocPointer(e: PointerEvent) {
  if (!navRoot.value) return
  if (navRoot.value.contains(e.target as Node)) return
  closeMenu()
  closeControls()
}

function onKey(e: KeyboardEvent) {
  if (e.key !== 'Escape') return
  closeMenu()
  closeControls()
}

function onMqChange(e: MediaQueryListEvent) {
  if (e.matches) closeMenu()
}

watch(() => route.path, () => {
  closeMenu()
  closeControls()
})

onMounted(() => {
  document.addEventListener('pointerdown', onDocPointer)
  document.addEventListener('keydown', onKey)
  const mq = window.matchMedia('(min-width: 768px)')
  mq.addEventListener('change', onMqChange)
  mqCleanup = () => mq.removeEventListener('change', onMqChange)
})

onUnmounted(() => {
  document.removeEventListener('pointerdown', onDocPointer)
  document.removeEventListener('keydown', onKey)
  mqCleanup?.()
  document.body.style.overflow = ''
})

function iconBtnClass() {
  return [
    'h-11 w-11 shrink-0 items-center justify-center rounded-sm text-[13px] transition-colors touch-manipulation md:h-8 md:w-8',
    'text-foreground/80 hover:bg-accent hover:text-foreground',
  ]
}

function desktopLinkClass(active: boolean) {
  return [
    'inline-flex h-8 items-center rounded-sm px-2.5 text-[13px] font-normal transition-colors touch-manipulation',
    active
      ? 'bg-muted text-foreground'
      : 'text-muted-foreground hover:text-foreground',
  ]
}
</script>

<template>
  <header
    ref="navRoot"
    data-nav
    class="sticky top-0 z-40 border-b pt-[env(safe-area-inset-top)] backdrop-blur-md border-border bg-background/85"
  >
    <a
      href="#main-content"
      class="sr-only focus:not-sr-only focus:absolute focus:left-4 focus:top-3 focus:z-50 focus:rounded-sm focus:px-3 focus:py-2 focus:text-[12px] focus:font-normal focus:bg-primary focus:text-primary-foreground"
    >Skip to content</a>

    <div class="mx-auto flex h-14 max-w-[1120px] items-center gap-2 px-4 sm:h-16 sm:gap-3 sm:px-8">
      <RouterLink
        to="/"
        class="flex min-w-0 flex-1 items-center touch-manipulation md:flex-none md:max-w-[40%]"
        aria-label="Solomon Marvelous, home"
        @click="closeMenu"
      >
        <span
          class="min-w-0 truncate text-[13px] font-normal leading-none text-foreground"
        >Solomon Marvelous</span>
      </RouterLink>

      <nav class="ml-auto hidden items-center gap-1 md:flex" aria-label="Primary">
        <RouterLink
          v-for="item in items"
          :key="item.to"
          :to="item.to"
          :class="desktopLinkClass(isActive(item.to, item.exact))"
          :aria-current="isActive(item.to, item.exact) ? 'page' : undefined"
        >{{ item.label }}</RouterLink>
      </nav>

      <div class="relative ml-auto flex shrink-0 items-center gap-0.5 md:ml-2">
        <button
          type="button"
          class="flex"
          :class="iconBtnClass()"
          :aria-label="themeState.label"
          :title="themeState.label"
          @click="onTheme"
        >
          <Transition name="theme-icon" mode="out-in">
            <component :is="themeState.icon" :key="mode" :size="18" aria-hidden="true" />
          </Transition>
        </button>
        <button
          type="button"
          class="flex"
          :class="iconBtnClass()"
          aria-label="More options"
          title="More options"
          :aria-expanded="controlsOpen"
          aria-controls="appearance-menu"
          aria-haspopup="menu"
          @click="toggleControls"
        >
          <PhDotsThreeVertical :size="18" weight="bold" />
        </button>
        <div
          v-show="controlsOpen"
          id="appearance-menu"
          role="menu"
          class="absolute right-0 top-full z-50 mt-1 min-w-[220px] rounded-sm border py-1 shadow-lg border-border bg-background"
        >
          <button
            type="button"
            role="menuitem"
            class="flex min-h-11 w-full items-center gap-2.5 px-3 text-left text-[13px] font-normal transition-colors touch-manipulation text-foreground hover:bg-accent"
            @click="onWallpaper"
          >
            <PhImage :size="16" weight="bold" class="w-5 shrink-0" />
            Change wallpaper
          </button>
        </div>
        <button
          type="button"
          class="flex md:hidden"
          :class="iconBtnClass()"
          :aria-label="menuOpen ? 'Close menu' : 'Open menu'"
          :aria-expanded="menuOpen"
          aria-controls="mobile-nav"
          @click="toggleMenu"
        >
          <PhX v-if="menuOpen" :size="18" weight="bold" />
          <PhList v-else :size="18" weight="bold" />
        </button>
      </div>
    </div>

    <div
      v-show="menuOpen"
      id="mobile-nav"
      class="absolute inset-x-0 top-full border-b shadow-lg md:hidden border-border bg-background"
    >
      <nav aria-label="Mobile primary" class="mx-auto max-w-[1120px] px-4 py-2 sm:px-8">
        <RouterLink
          v-for="item in items"
          :key="item.to"
          :to="item.to"
          class="flex min-h-11 items-center rounded-sm px-3 text-[15px] font-normal transition-colors touch-manipulation"
          :class="isActive(item.to, item.exact)
            ? ('bg-muted text-foreground')
            : ('text-foreground/80 active:bg-accent')"
          :aria-current="isActive(item.to, item.exact) ? 'page' : undefined"
          @click="closeMenu"
        >{{ item.label }}</RouterLink>
      </nav>
    </div>
  </header>

  <div
    v-show="menuOpen"
    class="fixed inset-0 z-30 bg-black/40 md:hidden"
    aria-hidden="true"
    @click="closeMenu"
  />
</template>

<style scoped>
.theme-icon-enter-active,
.theme-icon-leave-active {
  transition: opacity 120ms ease, transform 120ms ease;
}
.theme-icon-enter-from {
  opacity: 0;
  transform: rotate(-45deg) scale(0.7);
}
.theme-icon-leave-to {
  opacity: 0;
  transform: rotate(45deg) scale(0.7);
}
@media (prefers-reduced-motion: reduce) {
  .theme-icon-enter-active,
  .theme-icon-leave-active {
    transition: none;
  }
}
</style>
