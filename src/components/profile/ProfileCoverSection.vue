<script setup lang="ts">
defineProps<{
  isDark: boolean
}>()
</script>

<template>
  <div class="relative w-full h-44 sm:h-56 overflow-hidden leading-none bg-muted" data-cover>
    <!-- One skyline, painted by day and by night. Lazy loading means only the visible one is downloaded. -->
    <img
      v-for="time in (['day', 'night'] as const)"
      :key="time"
      v-show="isDark === (time === 'night')"
      :src="`/profile/cover-${time}.webp`"
      alt=""
      width="1672"
      height="471"
      class="absolute inset-x-0 bottom-0 h-[165%] w-full object-cover object-right-bottom sm:h-full"
      loading="lazy"
      decoding="async"
    />
  </div>
</template>
