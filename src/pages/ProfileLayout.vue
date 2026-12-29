<script setup lang="ts">
import { ref, computed, onMounted } from 'vue'
import { useRoute } from 'vue-router'
import { gsap, prefersReducedMotion } from '@/lib/gsap'
import { useProfilePageAnimations } from '@/composables/useProfilePageAnimations'
import { useTheme } from '@/composables/useTheme'
import { useProfileClockWeather } from '@/composables/useProfileClockWeather'
import { coverImages } from '@/profile/data'
import { faqs } from '@/profile/positioning'
import ProfileLoadingBar from '@/components/profile/ProfileLoadingBar.vue'
import BirthdayCelebration from '@/components/BirthdayCelebration.vue'
import BirthdayBanner from '@/components/BirthdayBanner.vue'
import ProfileCoverSection from '@/components/profile/ProfileCoverSection.vue'
import ProfileAvatarSection from '@/components/profile/ProfileAvatarSection.vue'
import ProfileIdentityHeader from '@/components/profile/ProfileIdentityHeader.vue'
import ProfileCollaborationCta from '@/components/profile/ProfileCollaborationCta.vue'
import ProfileFaqSection from '@/components/profile/ProfileFaqSection.vue'
import ProfileAside from '@/components/profile/ProfileAside.vue'
import ProfilePageNav from '@/components/profile/ProfilePageNav.vue'
import ProfileTimeWeatherFooter from '@/components/profile/ProfileTimeWeatherFooter.vue'
import HireInquiryDialog from '@/components/profile/HireInquiryDialog.vue'
import type { InquiryIntent } from '@/profile/inquiries'

const route = useRoute()
const coverImage = ref('')
const pageLoading = ref(true)
const hireDialogOpen = ref(false)
const inquiryIntent = ref<InquiryIntent>('engagement')

function openInquiry(intent: InquiryIntent = 'engagement') {
  inquiryIntent.value = intent
  hireDialogOpen.value = true
}

const pageRoot = ref<HTMLElement | null>(null)
useProfilePageAnimations(pageRoot)

function pickCover(exclude = '') {
  const current = exclude.split('?')[0]
  const pool = coverImages.filter(src => src !== current)
  const list = pool.length ? pool : coverImages
  return list[Math.floor(Math.random() * list.length)] + '?auto=compress&cs=tinysrgb&w=1200&h=400&fit=crop'
}

function changeWallpaper() {
  coverImage.value = pickCover(coverImage.value)
}

const { isDark, toggleTheme: _toggleTheme } = useTheme()

function toggleTheme() {
  _toggleTheme()

  if (prefersReducedMotion() || !pageRoot.value) return

  gsap.fromTo(
    pageRoot.value,
    { opacity: 0.6 },
    { opacity: 1, duration: 0.3, ease: 'power2.out' },
  )
}

const { time, weatherIcon, tempC } = useProfileClockWeather()

const mainLabel = computed(() => {
  if (route.path === '/about') return 'Solomon Marvelous - About Marv Solomon'
  if (route.path === '/experience') return 'Solomon Marvelous - Experience'
  if (route.path === '/jobbox') return 'Solomon Marvelous - JobBox'
  return 'Solomon Marvelous - Vertical AI Integrations'
})

onMounted(() => {
  coverImage.value = pickCover()
  setTimeout(() => { pageLoading.value = false }, 900)
})
</script>

<template>
  <div
    ref="pageRoot"
    role="document"
    :class="[
      'min-h-screen font-sans transition-colors duration-300 scrollbar-hide',
      'bg-background text-foreground',
    ]"
  >
    <ProfileLoadingBar :page-loading="pageLoading" />
    <BirthdayCelebration />

    <ProfilePageNav
      :is-dark="isDark"
      @change-wallpaper="changeWallpaper"
      @toggle-theme="toggleTheme"
    />

    <ProfileCoverSection
      :is-dark="isDark"
      :cover-image="coverImage"
    />

    <main id="main-content" class="scroll-mt-16" :aria-label="mainLabel">
      <ProfileAvatarSection :is-dark="isDark" />

      <div class="mx-auto max-w-[1120px] px-4 sm:px-8 pb-10">
        <!-- Phones stack: header, availability, page, then the rest of the right column. -->
        <div class="flex flex-col lg:grid lg:grid-cols-[minmax(0,1fr)_340px] lg:grid-rows-[auto_1fr] lg:gap-x-16">
          <ProfileIdentityHeader :is-dark="isDark" class="order-1 lg:col-start-1 lg:row-start-1" />
          <div class="order-3 min-w-0 lg:col-start-1 lg:row-start-2">
            <RouterView v-slot="{ Component }">
              <component :is="Component" :is-dark="isDark" @inquiry="openInquiry" />
            </RouterView>
          </div>
          <ProfileAside :key="route.path" :is-dark="isDark" :path="route.path" @inquiry="openInquiry" />
        </div>
        <template v-if="route.path === '/'">
          <ProfileFaqSection :is-dark="isDark" :items="faqs" />
          <ProfileCollaborationCta :is-dark="isDark" @inquiry="openInquiry" />
        </template>
      </div>
    </main>

    <ProfileTimeWeatherFooter
      :is-dark="isDark"
      :time="time"
      :weather-icon="weatherIcon"
      :temp-c="tempC"
    />
    <BirthdayBanner />
    <HireInquiryDialog v-model:open="hireDialogOpen" :is-dark="isDark" :intent="inquiryIntent" />
  </div>
</template>
