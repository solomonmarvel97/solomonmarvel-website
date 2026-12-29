<script setup lang="ts">
defineProps<{
  isDark: boolean
  time: string
  weatherIcon: string
  tempC: number | null
}>()
</script>

<template>
  <footer class="overflow-hidden border-t border-border" aria-label="Site footer">
    <div class="mx-auto max-w-[1120px] px-4 pb-6 pt-12 sm:px-8 sm:pt-16" data-footer>
      <div class="[container-type:inline-size]">
        <p class="footer-wordmark m-0">Marv Magic</p>
      </div>
    </div>
    <div class="border-t border-border">
      <div
        class="mx-auto flex max-w-[1120px] flex-col gap-2 px-4 py-5 text-[12px] text-muted-foreground sm:flex-row sm:items-center sm:justify-between sm:px-8"
      >
        <div class="flex items-center gap-1.5" aria-label="Local time and weather">
          <span><time datetime="PT1M">{{ time }}</time> in Lagos, Nigeria</span>
          <span v-if="weatherIcon" class="text-[13px] leading-none" aria-label="Current weather">{{ weatherIcon }}</span>
          <span v-if="tempC !== null" aria-label="Temperature">{{ tempC }}°C</span>
        </div>
        <p class="m-0">
          This site is open source - feel free to
          <a
            href="https://github.com/solomonmarvel97/solomonmarvel-website"
            target="_blank"
            rel="noopener noreferrer"
            class="underline underline-offset-2 hover:text-foreground"
          >clone and use it on GitHub</a>.
        </p>
      </div>
    </div>
  </footer>
</template>

<style scoped>
/* Sized from the column, so the words fill the page width on every screen. */
.footer-wordmark {
  width: max-content;
  font-size: 20.4cqw;
  margin-left: -0.07em !important;
  font-weight: 400;
  line-height: 1;
  letter-spacing: -0.045em;
  white-space: nowrap;
  padding: 0 0.05em 0.08em 0;
  background: linear-gradient(180deg, hsl(var(--foreground)) 0%, hsl(var(--foreground) / 0.45) 100%);
  -webkit-background-clip: text;
  background-clip: text;
  color: transparent;
}
</style>
