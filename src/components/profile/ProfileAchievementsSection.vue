<script setup lang="ts">
defineProps<{
  isDark: boolean
  achievements: ReadonlyArray<{ value: string; label: string }>
}>()
</script>

<template>
  <section
    aria-label="Career highlights"
    class="mb-12 grid grid-cols-2 gap-3 sm:grid-cols-3 lg:grid-cols-2"
    data-achievements
  >
    <div
      v-for="item in achievements"
      :key="item.label"
      class="flex min-h-[4.5rem] last:odd:col-span-2 sm:last:odd:col-span-1 lg:last:odd:col-span-2 min-w-0 flex-col items-center justify-center gap-0.5 rounded-sm px-3 py-3 text-center border border-border bg-card"
    >
      <span class="text-[16px] font-normal tracking-tight text-foreground">{{ item.value }}</span>
      <span class="text-balance text-[10px] leading-tight text-muted-foreground">{{ item.label }}</span>
    </div>
  </section>
</template>
