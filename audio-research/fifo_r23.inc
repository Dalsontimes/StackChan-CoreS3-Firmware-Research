#define FIFO22 40
#define GET22(x) __atomic_load_n(&(x), __ATOMIC_ACQUIRE)
#define PUT22(x,v) __atomic_store_n(&(x), (v), __ATOMIC_RELEASE)
static esp_err_t audioR01Write(AudioOut, const void *, size_t, size_t *, uint32_t);
static void pump22(void *arg) {
 AudioOut a=arg;
 uint32_t rd=0, pos=0, last=0, first=0;
 while (!GET22(a->quit22)) {
  uint32_t pending=GET22(a->wr22)-rd;
  if (!pending) {vTaskDelay(1);continue;}
  uint32_t now=(uint32_t)esp_timer_get_time();
  if (!first) first=now;
  if (!rd && pending<39 && !GET22(a->draining) && now-first<2150000) {vTaskDelay(1);continue;}
  if(!rd) a->prime23=pending;
  size_t n=0;
  esp_err_t e=audioR01Write(a,a->fifo22+pos*a->dma_buf_size,a->dma_buf_size,&n,200);
  now=(uint32_t)esp_timer_get_time();
  if (rd && now-last>256000) a->gap23++;
  if (rd && now-last>a->max22) a->max22=now-last;
  last=now;
  if (e!=ESP_OK || n!=a->dma_buf_size) a->errors22++;
  pos=(pos+1)%FIFO22;
  PUT22(a->rd22,++rd);
 }
 PUT22(a->done22,1);
 vTaskDelete(NULL);
}
static void end22(AudioOut a) {
 if(!a->fifo22)return;
 PUT22(a->quit22,1);
 while(!GET22(a->done22)) vTaskDelay(1);
 printf("[AUDIO-R23] prime=%u gaps256=%u\n",(unsigned)a->prime23,(unsigned)a->gap23);
 printf("[AUDIO-R22] queued=%u sent=%u max_write_gap_us=%u errors=%u peak=%u\n",
  (unsigned)a->wr22,(unsigned)a->rd22,(unsigned)a->max22,(unsigned)a->errors22,(unsigned)a->peak22);
 heap_caps_free(a->fifo22);a->fifo22=NULL;
}
static void begin22(AudioOut a) {
 if(!a->onWritable || a->elements || a->task || a->sampleRate!=24000 ||
    a->numChannels!=1 || a->bitsPerSample!=16 || a->fifo22)return;
 a->fifo22=heap_caps_malloc(FIFO22*a->dma_buf_size,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
 if(!a->fifo22)return;
 a->gap23=a->prime23=a->quit22=a->done22=a->rd22=a->wr22=a->pos22=a->peak22=a->max22=a->errors22=0;
 if(xTaskCreate(pump22,"pcm22",4096,a,7,NULL)!=pdPASS){
  heap_caps_free(a->fifo22);a->fifo22=NULL;return;
 }
 a->bytesWritable=FIFO22*a->dma_buf_size;
}
static esp_err_t queue22(AudioOut a,const void *src,size_t n,size_t *written,uint32_t timeout) {
 if(!a->fifo22)return audioR01Write(a,src,n,written,timeout);
 uint32_t used=a->wr22-GET22(a->rd22);
 if(used>=FIFO22 || n!=a->dma_buf_size){*written=0;return ESP_FAIL;}
 c_memcpy(a->fifo22+a->pos22*n,src,n);
 a->pos22=(a->pos22+1)%FIFO22;
 if(used+1>a->peak22)a->peak22=used+1;
 PUT22(a->wr22,a->wr22+1);
 *written=n;return ESP_OK;
}
