<script setup lang="ts">
import { positioning } from '@/profile/positioning'
import type { InquiryIntent } from '@/profile/inquiries'
import BadgerPeek from './BadgerPeek.vue'

defineProps<{
  isDark: boolean
}>()

const emit = defineEmits<{
  inquiry: [intent: InquiryIntent]
}>()
</script>

<template>
  <div
    class="relative mt-20 flex flex-wrap items-center justify-between gap-4 rounded-sm px-4 py-3 mb-8 border border-border bg-card lg:mt-0"
  >
    <BadgerPeek />
    <div class="flex flex-col gap-0.5 min-w-0">
      <div class="flex items-center gap-2">
        <span class="text-[12px] font-normal text-foreground">{{ positioning.availabilityTitle }}</span>
        <span class="w-1.5 h-1.5 rounded-sm bg-emerald-500 animate-pulse shrink-0" />
      </div>
      <p class="text-[11px] leading-snug text-muted-foreground">{{ positioning.availabilitySubtitle }}</p>
    </div>
    <button
      type="button"
      class="btn btn-primary shrink-0"
      @click="emit('inquiry', 'engagement')"
    >{{ positioning.availabilityCta }} →</button>
  </div>
</template>
