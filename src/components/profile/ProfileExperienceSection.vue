<script setup lang="ts">
import { ref } from 'vue'
import type { ExperienceGroup } from '@/profile/data'

defineProps<{
  isDark: boolean
  experience: ExperienceGroup[]
}>()

const openKey = ref<string | null>(null)

function isOpen(company: string) {
  return openKey.value === company
}

function toggle(company: string) {
  openKey.value = openKey.value === company ? null : company
}

function onEnter(company: string) {
  if (window.matchMedia('(hover: hover) and (pointer: fine)').matches) {
    openKey.value = company
  }
}

function onLeave(company: string) {
  if (!window.matchMedia('(hover: hover) and (pointer: fine)').matches) return
  if (openKey.value === company) openKey.value = null
}
</script>

<template>
  <section
    aria-label="Experience of Solomon Marvelous"
    class="mb-16"
    itemscope
    itemtype="https://schema.org/Person"
  >
    <h2
      class="text-[11px] uppercase tracking-wider mb-4 text-muted-foreground"
      data-writing-label
    >Experience</h2>
    <ol
      class="list-none p-0 m-0 grid gap-2"
      aria-label="Work history by company"
    >
      <li
        v-for="group in experience"
        :key="group.company"
        itemprop="worksFor"
        itemscope
        itemtype="https://schema.org/Organization"
        data-writing-row
        class="rounded-sm border transition-colors duration-200 border-border bg-card"
        @pointerenter="onEnter(group.company)"
        @pointerleave="onLeave(group.company)"
      >
        <button
          type="button"
          class="flex w-full min-h-11 items-start justify-between gap-3 px-3.5 py-3 text-left touch-manipulation"
          :aria-expanded="isOpen(group.company)"
          :aria-controls="`experience-${group.company.replace(/\W+/g, '-').toLowerCase()}`"
          @click="toggle(group.company)"
        >
          <span class="min-w-0">
            <span
              class="block text-[13px] font-normal leading-snug text-foreground"
              itemprop="name"
            >{{ group.company }}</span>
            <span
              v-if="group.detail"
              class="mt-0.5 block text-[11px] leading-snug text-muted-foreground"
            >{{ group.detail }}</span>
            <span
              v-if="!isOpen(group.company)"
              class="mt-1 block text-[11px] leading-snug text-muted-foreground"
            >{{ group.roles[0]?.role }}{{ group.roles.length > 1 ? ` · +${group.roles.length - 1}` : '' }}</span>
          </span>
          <span
            class="mt-0.5 shrink-0 text-[11px] tabular-nums text-muted-foreground"
            aria-hidden="true"
          >{{ isOpen(group.company) ? '−' : '+' }}</span>
        </button>

        <div
          :id="`experience-${group.company.replace(/\W+/g, '-').toLowerCase()}`"
          class="grid transition-[grid-template-rows] duration-200 ease-out"
          :class="isOpen(group.company) ? 'grid-rows-[1fr]' : 'grid-rows-[0fr]'"
        >
          <div class="overflow-hidden">
            <div
              class="border-t px-3.5 pt-2.5 border-border"
            >
              <p
                class="mb-2 text-[12px] leading-[1.55] text-muted-foreground"
              >{{ group.summary }}</p>
              <ul
                class="list-none p-0 m-0 pb-1"
                :aria-label="`Roles at ${group.company}`"
              >
                <li
                  v-for="item in group.roles"
                  :key="item.role"
                  class="flex items-baseline justify-between gap-3 py-1.5"
                >
                  <span
                    class="min-w-0 text-[12px] leading-snug text-foreground/80"
                    itemprop="jobTitle"
                  >{{ item.role }}</span>
                  <span
                    v-if="item.period"
                    class="shrink-0 text-[11px] tabular-nums text-muted-foreground"
                  >{{ item.period }}</span>
                </li>
              </ul>
              <div class="mb-3 flex flex-wrap items-center gap-3">
                <RouterLink
                  v-if="group.page"
                  :to="group.page"
                  class="inline-block text-[11px] font-normal underline-offset-2 hover:underline text-foreground"
                >Read more</RouterLink>
                <a
                  v-if="group.url"
                  :href="group.url"
                  target="_blank"
                  rel="noopener noreferrer"
                  class="inline-block text-[11px] font-normal underline-offset-2 hover:underline text-muted-foreground"
                  itemprop="url"
                >Visit site</a>
              </div>
            </div>
          </div>
        </div>
      </li>
    </ol>
  </section>
</template>
