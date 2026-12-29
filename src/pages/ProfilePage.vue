<script setup lang="ts">
import { ref, onMounted } from 'vue'
import { usePageMeta } from '@/composables/usePageMeta'
import { useProfileSectionAnimations } from '@/composables/useProfilePageAnimations'
import { injectProfileStructuredData } from '@/profile/injectStructuredData'
import {
  businessOfferings,
} from '@/profile/data'
import { featuredOffers, seo } from '@/profile/positioning'
import type { InquiryIntent } from '@/profile/inquiries'
import ProfileFeaturedOffersSection from '@/components/profile/ProfileFeaturedOffersSection.vue'
import ProfileBusinessValueSection from '@/components/profile/ProfileBusinessValueSection.vue'

defineProps<{
  isDark: boolean
}>()

const emit = defineEmits<{
  inquiry: [intent: InquiryIntent]
}>()

const title = seo.homeTitle
const description = seo.homeDescription
const imageAlt = seo.imageAlt

usePageMeta({
  title,
  description,
  canonical: 'https://www.solomonmarvel.com/',
  keywords: seo.keywords,
  og: {
    type: 'profile',
    title,
    description,
    url: 'https://www.solomonmarvel.com/',
    image: 'https://www.solomonmarvel.com/profile/og-banner.png',
    imageWidth: 1200,
    imageHeight: 630,
    imageAlt,
  },
  twitter: {
    title,
    description,
    image: 'https://www.solomonmarvel.com/profile/og-banner.png',
    imageAlt,
  },
})

const pageRoot = ref<HTMLElement | null>(null)
useProfileSectionAnimations(pageRoot)

onMounted(() => {
  document.title = title
  injectProfileStructuredData()
})
</script>

<template>
  <div ref="pageRoot">
    <ProfileFeaturedOffersSection :is-dark="isDark" :offers="featuredOffers" @inquiry="emit('inquiry', $event)" />
    <ProfileBusinessValueSection
      :is-dark="isDark"
      :offerings="businessOfferings"
      @inquiry="emit('inquiry', $event)"
    />
  </div>
</template>
