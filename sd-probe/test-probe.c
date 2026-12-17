#include "hani_sd_probe.h"
#include <assert.h>
#include <stdlib.h>
typedef struct {uint8_t mbr[512],vbr[512],info[512],backup[512];unsigned calls,unstable,fail;} Mock;
static void put16(uint8_t*p,unsigned v){p[0]=v;p[1]=v>>8;}
static void put32(uint8_t*p,uint32_t v){for(int i=0;i<4;i++)p[i]=v>>(8*i);}
static int rd(void*ctx,uint32_t lba,uint8_t*out){Mock*m=ctx; m->calls++;if(m->fail&&lba==32768)return -7;const uint8_t*p=lba==0?m->mbr:lba==32768?m->vbr:lba==32769?m->info:lba==32774?m->backup:NULL;assert(p);memcpy(out,p,512);if(m->unstable&&lba==32768&&m->calls%2==0)out[100]^=1;return 0;}
static void make(Mock*m){memset(m,0,sizeof *m);m->mbr[510]=0x55;m->mbr[511]=0xaa;m->mbr[450]=7;put32(m->mbr+454,32768);put32(m->mbr+458,125000000);
uint8_t*v=m->vbr;v[0]=0xeb;v[510]=0x55;v[511]=0xaa;put16(v+11,512);v[13]=64;put16(v+14,32);v[16]=2;put32(v+28,32768);put32(v+32,125000000);put32(v+36,16000);put32(v+44,2);put16(v+48,1);put16(v+50,6);memcpy(v+82,"FAT32   ",8);memcpy(m->backup,v,512);put32(m->info,0x41615252);put32(m->info+484,0x61417272);put32(m->info+508,0xaa550000);}
int main(void){Mock m;uint8_t a[512],b[512];hani_sd_report r;
make(&m);r=hani_sd_probe(rd,&m,125100000,a,b);assert(r.reads==12&&r.volumes==1&&!r.errors&&!r.mismatches);
make(&m);memset(m.vbr+82,0,8);r=hani_sd_probe(rd,&m,125100000,a,b);assert(r.reads==12&&r.volumes==1);
make(&m);m.vbr[13]=3;r=hani_sd_probe(rd,&m,125100000,a,b);assert(r.reads==6&&r.volumes==1);
make(&m);m.unstable=1;r=hani_sd_probe(rd,&m,125100000,a,b);assert(r.mismatches==1&&r.volumes==0);
make(&m);m.fail=1;r=hani_sd_probe(rd,&m,125100000,a,b);assert(r.errors==1&&r.volumes==0);
make(&m);r=hani_sd_probe(rd,&m,100000,a,b);assert(r.reads==3&&r.volumes==0);
make(&m);m.mbr[450]=0xee;r=hani_sd_probe(rd,&m,125100000,a,b);assert(r.reads==3&&r.volumes==0);
puts("PASS 7 scenarios");return 0;}
