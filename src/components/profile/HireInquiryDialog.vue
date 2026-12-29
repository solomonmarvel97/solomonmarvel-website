<script setup lang="ts">
import { computed, nextTick, reactive, ref, watch } from 'vue'
import { Dialog, DialogContent } from '@/components/ui/dialog'
import Button from '@/components/ui/Button.vue'
import { PhX, PhSpinner } from '@phosphor-icons/vue'
import {
  inquiryForms,
  type InquiryIntent,
} from '@/profile/inquiries'

type CalCommand = (...args: unknown[]) => void
type CalApi = CalCommand & {
  config?: { forwardQueryParams?: boolean }
  loaded?: boolean
  ns?: Record<string, CalCommand>
  q?: unknown[]
}

declare global {
  interface Window {
    Cal?: CalApi
  }
}

function openCalBooking() {
  if (!window.Cal) throw new Error('Cal.com failed to load')

  const trigger = document.createElement('button')
  trigger.type = 'button'
  trigger.setAttribute('data-cal-link', 'mindstark/sync-with-marv')
  trigger.setAttribute('data-cal-namespace', 'sync-with-marv')
  trigger.setAttribute('data-cal-config', JSON.stringify({
    layout: 'month_view',
    useSlotsViewOnSmallScreen: 'true',
  }))
  trigger.style.display = 'none'
  document.body.appendChild(trigger)
  trigger.click()
  window.setTimeout(() => trigger.remove(), 1000)
}

const props = withDefaults(defineProps<{
  open: boolean
  isDark: boolean
  intent?: InquiryIntent
}>(), {
  intent: 'engagement',
})

const emit = defineEmits<{
  'update:open': [value: boolean]
}>()

const form = reactive({
  name: '',
  email: '',
  company: '',
  industry: '',
  workflow: '',
  timeline: '',
  role: '',
  message: '',
  website: '',
})

const submitting = ref(false)
const errorMessage = ref('')
const success = ref(false)

const config = computed(() => inquiryForms[props.intent])

watch(
  () => props.intent,
  () => {
    resetForm()
    errorMessage.value = ''
    success.value = false
  },
)

watch(
  () => props.open,
  (open) => {
    if (open) {
      errorMessage.value = ''
      success.value = false
    }
  },
)

function resetForm() {
  form.name = ''
  form.email = ''
  form.company = ''
  form.industry = ''
  form.workflow = ''
  form.timeline = ''
  form.role = ''
  form.message = ''
  form.website = ''
}

function close() {
  emit('update:open', false)
}

function onDialogOpen(v: boolean) {
  emit('update:open', v)
}

function inputClass() {
  return [
    'w-full rounded-sm border px-3 py-2 text-[16px] outline-none sm:text-[13px] transition-colors',
    'border-input bg-background text-foreground placeholder:text-muted-foreground focus:border-ring',
  ].join(' ')
}

function labelClass() {
  return [
    'mb-1.5 block text-[12px] font-normal',
    'text-foreground',
  ].join(' ')
}

function fieldId(key: string) {
  return `inquiry-${props.intent}-${key}`
}

async function onSubmit() {
  if (submitting.value) return

  errorMessage.value = ''
  submitting.value = true

  const isLocal = window.location.hostname === 'localhost'

  try {
    if (!isLocal) {
      const res = await fetch('/api/contact', {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify({
          intent: props.intent,
          name: form.name,
          email: form.email,
          company: form.company,
          industry: form.industry,
          workflow: form.workflow,
          timeline: form.timeline,
          role: form.role,
          message: form.message,
          website: form.website,
        }),
      })

      const data = (await res.json().catch(() => ({}))) as { error?: string; ok?: boolean }

      if (!res.ok) {
        errorMessage.value = data.error || 'Failed to send. Please try again.'
        return
      }
    }

    success.value = true
    resetForm()
    close()

    await nextTick()
    try {
      openCalBooking()
    } catch (error: unknown) {
      console.error('Cal.com error:', error)
    }
  } catch {
    errorMessage.value = 'Network error. Please try again.'
  } finally {
    submitting.value = false
  }
}
</script>

<template>
  <Dialog :open="open" @update:open="onDialogOpen">
    <DialogContent :is-dark="isDark" :close-on-outside="false" @close="close">
      <div
        class="relative w-[min(92vw,440px)] max-h-[min(85vh,640px)] overflow-y-auto rounded-sm shadow-2xl bg-card ring-1 ring-border"
      >
        <div
          class="sticky top-0 z-[1] flex items-start justify-between gap-3 border-b px-5 py-4 bg-card border-border"
        >
          <div class="min-w-0 pr-8">
            <h2
              class="m-0 text-[1.125rem] font-normal leading-snug text-foreground"
            >
              {{ config.title }}
            </h2>
            <p class="mt-1 mb-0 text-[12px] leading-snug text-muted-foreground">
              {{ config.subtitle }}
            </p>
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

        <div v-if="success" class="px-5 py-8 text-center">
          <p class="m-0 text-[15px] font-normal text-foreground">
            {{ config.successTitle }}
          </p>
          <p class="mt-2 mb-6 text-[13px] leading-relaxed text-muted-foreground">
            {{ config.successBody }}
          </p>
          <Button type="button" variant="default" size="sm" class="text-[12px] font-normal" @click="close">
            Close
          </Button>
        </div>

        <form v-else class="flex flex-col" @submit.prevent="onSubmit">
          <div class="absolute -left-[9999px] top-auto h-0 w-0 overflow-hidden" aria-hidden="true">
            <label :for="fieldId('website')">Website</label>
            <input :id="fieldId('website')" v-model="form.website" type="text" tabindex="-1" autocomplete="off" />
          </div>

          <div class="space-y-4 px-5 py-5">
            <div>
              <label :for="fieldId('name')" :class="labelClass()">Name</label>
              <input
                :id="fieldId('name')"
                v-model="form.name"
                type="text"
                required
                maxlength="120"
                autocomplete="name"
                placeholder="Your name"
                :class="inputClass()"
              />
            </div>

            <div>
              <label :for="fieldId('email')" :class="labelClass()">Email</label>
              <input
                :id="fieldId('email')"
                v-model="form.email"
                type="email"
                required
                maxlength="254"
                autocomplete="email"
                placeholder="you@company.com"
                :class="inputClass()"
              />
            </div>

            <div>
              <label :for="fieldId('company')" :class="labelClass()">
                Company <span class="font-light opacity-60">(optional)</span>
              </label>
              <input
                :id="fieldId('company')"
                v-model="form.company"
                type="text"
                maxlength="160"
                autocomplete="organization"
                placeholder="Company or project"
                :class="inputClass()"
              />
            </div>

            <div v-for="field in config.fields" :key="field.key">
              <label :for="fieldId(field.key)" :class="labelClass()">
                {{ field.label }}
                <span v-if="!field.required" class="font-light opacity-60">(optional)</span>
              </label>
              <textarea
                v-if="field.type === 'textarea'"
                :id="fieldId(field.key)"
                v-model="form[field.key]"
                :required="field.required"
                maxlength="5000"
                rows="4"
                :placeholder="field.placeholder"
                :class="[inputClass(), 'resize-y min-h-[96px] max-h-[200px]']"
              />
              <input
                v-else
                :id="fieldId(field.key)"
                v-model="form[field.key]"
                type="text"
                :required="field.required"
                maxlength="200"
                :placeholder="field.placeholder"
                :class="inputClass()"
              />
            </div>

            <p
              v-if="errorMessage"
              class="m-0 text-[12px] leading-snug text-red-500"
              role="alert"
            >
              {{ errorMessage }}
            </p>
          </div>

          <div
            class="flex justify-end gap-2 border-t px-5 py-4 border-border"
          >
            <Button
              type="button"
              variant="ghost"
              size="sm"
              class="text-[12px] text-foreground/80 hover:bg-accent hover:text-foreground"
              :disabled="submitting"
              @click="close"
            >
              Cancel
            </Button>
            <Button
              type="submit"
              variant="default"
              size="sm"
              class="gap-1 text-[12px] font-normal"
              :disabled="submitting"
            >
              <PhSpinner v-if="submitting" :size="13" weight="bold" class="animate-spin" aria-hidden="true" />
              {{ submitting ? 'Sending…' : config.submit }}
            </Button>
          </div>
        </form>
      </div>
    </DialogContent>
  </Dialog>
</template>
