<script setup lang="ts">
import BrandIcon from '@/components/ui/BrandIcon.vue'
import { positioning } from '@/profile/positioning'

defineProps<{
  isDark: boolean
}>()
</script>

<template>
  <div class="mb-8" data-header itemscope itemtype="https://schema.org/Person">
    <h1
      class="text-[14px] font-normal leading-snug"
      data-name
      :class="'text-foreground'"
      itemprop="name"
    >Solomon Marvelous</h1>
    <div class="mt-3 flex flex-col gap-3">
      <p
        class="m-0 text-[12px] leading-[1.55] text-foreground"
        itemprop="jobTitle"
      >{{ positioning.title }}</p>
      <p
        class="m-0 text-[12px] leading-[1.55] text-muted-foreground"
      >{{ positioning.headline }}</p>
      <p
        class="m-0 text-[12px] leading-[1.55] text-muted-foreground"
      >{{ positioning.subhead }}</p>
    </div>

    <div class="flex flex-wrap items-center gap-2 mt-4 mb-3">
      <a
        href="https://x.com/marvmargic"
        target="_blank"
        rel="noopener noreferrer me"
        class="flex items-center justify-center w-8 h-8 rounded-sm transition-colors bg-muted text-foreground hover:bg-accent"
        itemprop="sameAs"
        aria-label="Solomon Marvelous on X (formerly Twitter)"
      >
        <BrandIcon name="x" :size="15" />
      </a>
      <a
        href="https://linkedin.com/in/superdeveloper"
        target="_blank"
        rel="noopener noreferrer me"
        class="flex items-center justify-center w-8 h-8 rounded-sm transition-colors bg-muted text-foreground hover:bg-accent"
        itemprop="sameAs"
        aria-label="Solomon Marvelous on LinkedIn"
      >
        <BrandIcon name="linkedin" :size="18" />
      </a>
      <a
        href="https://github.com/solomonmarvel97"
        target="_blank"
        rel="noopener noreferrer me"
        class="flex items-center justify-center w-8 h-8 rounded-sm transition-colors bg-muted text-foreground hover:bg-accent"
        itemprop="sameAs"
        aria-label="Solomon Marvelous on GitHub"
      >
        <BrandIcon name="github" :size="18" />
      </a>
      <a
        href="https://docs.google.com/document/d/1G5WJOKDGw8FgIhJObvLY5wW3E5nl87iklANG676QOh8/edit?usp=sharing"
        target="_blank"
        rel="noopener noreferrer"
        class="flex items-center justify-center w-8 h-8 rounded-sm transition-colors bg-muted text-foreground hover:bg-accent"
        aria-label="Solomon Marvelous resume"
      >
        <BrandIcon name="google-docs" :size="18" />
      </a>
      <a
        href="mailto:me@solomonmarvel.com"
        class="btn btn-outline ml-1"
      ><BrandIcon name="gmail" :size="16" />Email</a>
    </div>
  </div>
</template>
