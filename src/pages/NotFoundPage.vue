<script setup lang="ts">
import { onMounted } from 'vue'
import { useRouter } from 'vue-router'

const router = useRouter()

onMounted(() => {
  document.title = '404 - Page Not Found'
})
</script>

<template>
  <div
    class="min-h-screen font-sans flex flex-col items-center justify-center px-6 text-center transition-colors duration-300 bg-background text-foreground"
  >
    <p
      class="text-[11px] uppercase tracking-widest mb-4 text-muted-foreground"
    >404</p>

    <h1
      class="text-[32px] font-normal tracking-tight mb-3 leading-tight text-foreground"
    >Page not found.</h1>

    <p
      class="text-[13px] mb-8 max-w-[320px] leading-relaxed text-muted-foreground"
    >
      This page doesn't exist or may have moved. Head back to the home page.
    </p>

    <div class="flex items-center gap-3">
      <button
        @click="router.push('/')"
        class="btn btn-primary"
      >Go home</button>
      <button
        @click="router.back()"
        class="btn btn-outline"
      >Go back</button>
    </div>
  </div>
</template>
