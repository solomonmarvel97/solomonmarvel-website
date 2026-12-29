import { computed, ref, watch } from 'vue'

export type ThemeMode = 'light' | 'dark' | 'system'

/** The order the nav icon steps through. */
const ORDER: ThemeMode[] = ['light', 'dark', 'system']

function savedMode(): ThemeMode {
  const saved = localStorage.getItem('theme')
  return saved === 'light' || saved === 'system' ? saved : 'dark'
}

// Module-level singleton - shared across all components
const mode = ref<ThemeMode>(savedMode())
const device = window.matchMedia('(prefers-color-scheme: dark)')
const deviceDark = ref(device.matches)
device.addEventListener('change', (e) => { deviceDark.value = e.matches })

const isDark = computed(() => (mode.value === 'system' ? deviceDark.value : mode.value === 'dark'))

// Runs on import (main.ts), so the right theme is on before the first paint.
watch(isDark, (dark) => document.documentElement.classList.toggle('dark', dark), { immediate: true, flush: 'sync' })

export function useTheme() {
  function toggleTheme() {
    mode.value = ORDER[(ORDER.indexOf(mode.value) + 1) % ORDER.length]
    localStorage.setItem('theme', mode.value)
  }

  return { isDark, mode, toggleTheme }
}
