<script setup lang="ts">
import { positioning } from '@/profile/positioning'
import type { InquiryIntent } from '@/profile/inquiries'

defineProps<{
  isDark: boolean
  offerings: ReadonlyArray<{ title: string; description: string }>
}>()

const emit = defineEmits<{
  inquiry: [intent: InquiryIntent]
}>()
</script>

<template>
  <section aria-label="How Solomon Marvelous helps businesses scale with AI" class="mb-10">
    <h2
      class="text-[11px] uppercase tracking-wider mb-4 text-muted-foreground"
      data-writing-label
    >{{ positioning.pitchHeading }}</h2>
    <p
      class="text-[12px] italic mb-4 text-muted-foreground"
      data-writing-row
    >{{ positioning.contrarian }}</p>

    <div
      class="text-[13px] leading-[1.65] space-y-3 mb-5 text-foreground/80"
    >
      <p data-writing-row>{{ positioning.salesHook }}</p>
      <p data-writing-row>{{ positioning.salesProblem }}</p>
      <p data-writing-row>{{ positioning.salesOutcome }}</p>
      <p data-writing-row>{{ positioning.salesAuthority }}</p>
      <p data-writing-row>
        <button
          type="button"
          class="underline underline-offset-2 text-foreground decoration-muted-foreground/50"
          @click="emit('inquiry', 'engagement')"
        >{{ positioning.salesCta }}</button>
      </p>
    </div>

    <ul class="list-none p-0 m-0 space-y-3" aria-label="Vertical AI offerings">
      <li
        v-for="item in offerings"
        :key="item.title"
        data-writing-row
        class="py-2 border-b last:border-0 border-border"
      >
        <p
          class="text-[13px] font-normal mb-0.5 text-foreground"
        >{{ item.title }}</p>
        <p
          class="text-[12px] leading-[1.6] text-muted-foreground"
        >{{ item.description }}</p>
      </li>
    </ul>
  </section>
</template>
