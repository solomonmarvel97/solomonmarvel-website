<script setup lang="ts">
import type { faqs } from '@/profile/positioning'

defineProps<{
  isDark: boolean
  items: typeof faqs
}>()
</script>

<template>
  <section aria-label="Questions about working with Solomon Marvelous" class="mb-12">
    <h2
      class="text-[11px] uppercase tracking-wider mb-4 text-muted-foreground"
      data-writing-label
    >Questions buyers ask</h2>
    <ul class="list-none p-0 m-0 lg:grid lg:grid-cols-2 lg:gap-x-16" aria-label="Frequently asked questions">
      <li
        v-for="item in items"
        :key="item.question"
        data-writing-row
        class="border-b py-3 last:border-0 border-border lg:border-b-0 lg:border-t"
      >
        <p
          class="text-[13px] font-normal mb-1 text-foreground"
        >{{ item.question }}</p>
        <p
          class="text-[12px] leading-[1.65] text-muted-foreground"
        >{{ item.answer }}</p>
      </li>
    </ul>
  </section>
</template>
