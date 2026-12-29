import { createApp } from 'vue'
import App from './App.vue'
import router from './router'
import './composables/useTheme' // applies the saved theme before mount
import './index.css'

createApp(App).use(router).mount('#root')
