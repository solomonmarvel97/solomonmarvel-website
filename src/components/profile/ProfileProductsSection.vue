<script setup lang="ts">
import { ref } from 'vue'
import { useRouter } from 'vue-router'
import { PhX, PhArrowSquareOut } from '@phosphor-icons/vue'
import { Dialog, DialogContent } from '@/components/ui/dialog'
import { haptic } from '@/lib/haptics'
import type { Product } from '@/profile/data'

defineProps<{
  isDark: boolean
  products: Product[]
}>()

const router = useRouter()
const openProduct = ref<Product | null>(null)

function open(item: Product) {
  if (item.page) {
    haptic.tap()
    router.push(item.page)
    return
  }
  openProduct.value = item
  haptic.tap()
}

function close() {
  openProduct.value = null
}
</script>

<template>
  <section aria-label="Products built by Solomon Marvelous" class="mb-12">
    <h2
      class="text-[11px] uppercase tracking-wider mb-4 text-muted-foreground"
      data-writing-label
    >Products</h2>
    <ul class="list-none p-0 m-0" aria-label="Products by Solomon Marvelous">
      <li
        v-for="item in products"
        :key="item.title"
        data-writing-row
        class="border-b last:border-0 border-border"
      >
        <button
          type="button"
          class="flex w-full items-start gap-3 py-[9px] text-left touch-manipulation"
          @click="open(item)"
        >
          <span class="w-8 shrink-0 pt-0.5 text-[12px] text-muted-foreground">{{ item.year }}</span>
          <span class="min-w-0 flex-1">
            <span class="flex min-w-0 items-center gap-1.5">
              <span class="truncate text-[13px] font-normal text-foreground">{{ item.title }}</span>
              <span
                v-if="item.isNew"
                class="inline-flex shrink-0 items-center gap-1 rounded-sm border border-[#e57d9b] px-1.5 py-0.5 text-[9px] leading-none text-[#e57d9b]"
              >
                <span class="h-1 w-1 rounded-sm bg-[#e57d9b] animate-pulse" />
                New
              </span>
            </span>
            <span class="mt-0.5 block text-[12px] leading-snug text-muted-foreground">{{ item.pitch }}</span>
          </span>
        </button>
      </li>
    </ul>

    <Dialog :open="!!openProduct" @update:open="(v) => { if (!v) close() }">
      <DialogContent v-if="openProduct" :is-dark="isDark" @close="close">
        <div
          class="relative w-[min(92vw,440px)] max-h-[min(85vh,640px)] overflow-y-auto rounded-sm shadow-2xl bg-card ring-1 ring-border"
          role="dialog"
          aria-modal="true"
          :aria-labelledby="'product-title-' + openProduct.title"
        >
          <div
            class="sticky top-0 z-[1] flex items-start justify-between gap-3 border-b px-5 py-4 border-border bg-card"
          >
            <div class="min-w-0 pr-8">
              <p class="m-0 text-[11px] text-muted-foreground">{{ openProduct.year }}</p>
              <h3
                :id="'product-title-' + openProduct.title"
                class="m-0 mt-0.5 text-[16px] font-normal leading-snug text-foreground"
              >{{ openProduct.title }}</h3>
            </div>
            <button
              type="button"
              class="absolute right-3 top-3 flex h-8 w-8 shrink-0 items-center justify-center rounded-sm transition-colors text-foreground/80 hover:bg-accent hover:text-foreground"
              aria-label="Close"
              @click="close"
            >
              <PhX :size="18" weight="bold" aria-hidden="true" />
            </button>
          </div>

          <div class="space-y-3 px-5 py-4">
            <p
              class="m-0 text-[13px] leading-relaxed text-foreground/80"
            >{{ openProduct.pitch }}</p>
            <p
              v-for="(paragraph, i) in openProduct.detail"
              :key="i"
              class="m-0 text-[13px] leading-relaxed text-muted-foreground"
            >{{ paragraph }}</p>
          </div>

          <div
            v-if="openProduct.url"
            class="border-t px-5 py-4 border-border"
          >
            <a
              :href="openProduct.url"
              target="_blank"
              rel="noopener noreferrer"
              class="inline-flex items-center gap-1.5 text-[13px] font-normal transition-colors text-foreground hover:text-foreground"
            >
              {{ openProduct.urlLabel || 'Open product' }}
              <PhArrowSquareOut :size="14" weight="bold" aria-hidden="true" />
            </a>
          </div>
        </div>
      </DialogContent>
    </Dialog>
  </section>
</template>
