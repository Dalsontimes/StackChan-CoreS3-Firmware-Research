#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <assert.h>
#include <pthread.h>
#include <unistd.h>
typedef int esp_err_t;
#define ESP_OK 0
#define ESP_FAIL -1
#define c_memcpy memcpy
#define heap_caps_malloc(n,f) malloc(n)
#define heap_caps_free free
#define pdPASS 1
#define vTaskDelete(x) return
#define vTaskDelay(n) usleep(100)
typedef struct {uint8_t *fifo22; uint32_t rd22,wr22,pos22,peak22,quit22,done22,max22,errors22,mode22,prime23,gap23;
int draining,onWritable,elements,task,sampleRate,numChannels,bitsPerSample,dma_buf_size,bytesWritable;} Record,*AudioOut;
static pthread_t thread;
static void *runner(void *);
#define xTaskCreate(f,name,sz,arg,pri,handle) (!pthread_create(&thread,NULL,runner,arg))
static int t,count;
static int esp_timer_get_time(void){return t+=1000;}
#include "fifo_r23.inc"
static void *runner(void *p){pump22(p);return NULL;}
static int audioR01Write(AudioOut a,const void *p,size_t n,size_t *w,uint32_t timeout){
 assert(n==2048);for(int i=0;i<512;i++)assert(((int*)p)[i]==count);count++;*w=n;usleep(150);return 0;}
int main(){
 Record r={.sampleRate=24000,.numChannels=1,.bitsPerSample=16,.onWritable=1,.dma_buf_size=2048};
 begin22(&r);assert(r.fifo22);
 int data[512];size_t w;
 for(int i=0;i<2049;i++){
  for(int j=0;j<512;j++)data[j]=i;
  while(queue22(&r,data,sizeof(data),&w,200)!=ESP_OK)usleep(100);
  memset(data,0,sizeof(data));if(i%75==0)usleep(4000);
 }
 PUT22(r.draining,1);while(GET22(r.rd22)!=2049)usleep(100);
 end22(&r);pthread_join(thread,NULL);assert(count==2049&&!r.fifo22&&!r.errors22);
}
