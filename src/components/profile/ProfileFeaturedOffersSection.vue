<script setup lang="ts">
import type { FeaturedOffer } from '@/profile/positioning'
import type { InquiryIntent } from '@/profile/inquiries'

defineProps<{
  isDark: boolean
  offers: readonly FeaturedOffer[]
}>()

const emit = defineEmits<{
  inquiry: [intent: InquiryIntent]
}>()
</script>

<template>
  <section aria-label="Ways to work with Solomon Marvelous" class="mb-10">
    <h2
      class="text-[11px] uppercase tracking-wider mb-4 text-muted-foreground"
      data-writing-label
    >Work with me</h2>
    <ul class="list-none p-0 m-0" aria-label="Engagement options">
      <li
        v-for="item in offers"
        :key="item.title"
        data-writing-row
        class="flex flex-col gap-2 border-b py-3 last:border-0 sm:flex-row sm:items-center sm:justify-between sm:gap-4 border-border"
      >
        <div class="min-w-0">
          <p
            class="text-[10px] uppercase tracking-widest mb-1 text-muted-foreground"
          >{{ item.tier }}</p>
          <p
            class="text-[13px] font-normal mb-0.5 text-foreground"
          >{{ item.title }}</p>
          <p
            class="text-[12px] leading-[1.6] text-muted-foreground"
          >{{ item.description }}</p>
        </div>
        <button
          type="button"
          class="btn btn-neutral shrink-0 self-start sm:self-center"
          @click="emit('inquiry', item.intent)"
        >{{ item.cta }}</button>
      </li>
    </ul>
  </section>
</template>
