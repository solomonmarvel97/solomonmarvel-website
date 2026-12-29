<script setup lang="ts">
import { ref } from 'vue'
import { useProfileSectionAnimations } from '@/composables/useProfilePageAnimations'
import { achievements, companies, products, skills } from '@/profile/data'
import type { InquiryIntent } from '@/profile/inquiries'
import ProfileAchievementsSection from './ProfileAchievementsSection.vue'
import ProfileCompaniesSection from './ProfileCompaniesSection.vue'
import ProfileFractionalCtoCard from './ProfileFractionalCtoCard.vue'
import ProfileProductsSection from './ProfileProductsSection.vue'
import ProfileSkillsSection from './ProfileSkillsSection.vue'

/** Right column. What it shows depends on the page; on phones it stacks around the page content. */
defineProps<{
  isDark: boolean
  path: string
}>()

const emit = defineEmits<{
  inquiry: [intent: InquiryIntent]
}>()

const asideRoot = ref<HTMLElement | null>(null)
useProfileSectionAnimations(asideRoot)
</script>

<template>
  <aside
    ref="asideRoot"
    aria-label="Highlights"
    class="contents lg:col-start-2 lg:row-span-2 lg:row-start-1 lg:block lg:min-w-0"
  >
    <ProfileFractionalCtoCard :is-dark="isDark" class="order-2" @inquiry="emit('inquiry', $event)" />
    <div class="order-4 min-w-0">
      <ProfileAchievementsSection v-if="path !== '/jobbox'" :is-dark="isDark" :achievements="achievements" />
      <ProfileCompaniesSection v-if="path === '/experience'" :is-dark="isDark" :companies="companies" />
      <ProfileSkillsSection v-if="path === '/' || path === '/about'" :is-dark="isDark" :skills="skills" />
      <ProfileProductsSection v-if="path === '/' || path === '/jobbox'" :is-dark="isDark" :products="products" />
    </div>
  </aside>
</template>
