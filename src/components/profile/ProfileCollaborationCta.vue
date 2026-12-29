<script setup lang="ts">
import BrandIcon from '@/components/ui/BrandIcon.vue'
import { positioning } from '@/profile/positioning'
import type { InquiryIntent } from '@/profile/inquiries'

defineProps<{
  isDark: boolean
}>()

const emit = defineEmits<{
  inquiry: [intent: InquiryIntent]
}>()
</script>

<template>
  <div class="mb-10 rounded-sm border border-border bg-card px-6 py-8 text-center">
    <p class="text-[11px] uppercase tracking-widest mb-2 text-muted-foreground">{{ positioning.ctaKicker }}</p>
    <h2 class="text-[22px] font-normal tracking-tight mb-2 text-foreground">{{ positioning.ctaHeadline }}</h2>
    <p class="text-[13px] mb-6 max-w-[420px] mx-auto leading-relaxed text-muted-foreground">
      {{ positioning.ctaBody }}
    </p>
    <div class="flex items-center justify-center gap-3 flex-wrap">
      <button
        type="button"
        class="btn btn-primary"
        @click="emit('inquiry', 'engagement')"
      >{{ positioning.availabilityCta }}</button>
      <a
        href="mailto:me@solomonmarvel.com?subject=Vertical%20AI%20integration"
        class="btn btn-outline"
      ><BrandIcon name="gmail" :size="16" />Send an email</a>
    </div>
  </div>
</template>
