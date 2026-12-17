#ifndef HANI_SD_PROBE_H
#define HANI_SD_PROBE_H
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <inttypes.h>
typedef int (*hani_sd_read_fn)(void *, uint32_t, uint8_t *);
typedef struct {uint32_t reads,errors,mismatches,volumes; } hani_sd_report;
static unsigned hp16(const uint8_t *p){return (unsigned)p[0]|((unsigned)p[1]<<8);}
static uint32_t hp32(const uint8_t *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static int hp_sig(const uint8_t *p){return hp16(p+510)==0xaa55;}
static int hp_pow2(unsigned n){return n && !(n&(n-1));}
static int hp_repeat(hani_sd_read_fn read,void *ctx,uint32_t lba,uint8_t *a,uint8_t *b,hani_sd_report *r){
    for(unsigned i=0;i<3;i++){
        r->reads++;
        int err=read(ctx,lba,i?b:a);
        if(err){r->errors++;printf("[PH104B SD] read-error lba=%" PRIu32 " try=%u err=%d\n",lba,i+1,err);return 0;}
        if(i && memcmp(a,b,512)){r->mismatches++;printf("[PH104B SD] unstable lba=%" PRIu32 " try=%u\n",lba,i+1);return 0;}
    }
    return 1;
}
static void hp_volume(hani_sd_read_fn read,void *ctx,uint32_t lba,uint64_t span,uint8_t *a,uint8_t *b,hani_sd_report *r){
    if(!hp_repeat(read,ctx,lba,a,b,r))return;
    r->volumes++;
    unsigned bps=hp16(a+11),spc=a[13],reserved=hp16(a+14),nf=a[16],root=hp16(a+17),fat16=hp16(a+22),ver=hp16(a+42),fsinfo=hp16(a+48),backup=hp16(a+50);
    uint32_t total=hp16(a+19)?hp16(a+19):hp32(a+32),fat=hp32(a+36),rootcl=hp32(a+44),hidden=hp32(a+28);
    int jump=a[0]==0xeb||a[0]==0xe9||a[0]==0xe8;
    int label=!memcmp(a+82,"FAT32   ",8),exfat=!memcmp(a+3,"EXFAT   ",8);
    int signature=hp_sig(a);uint64_t overhead=(uint64_t)reserved+(uint64_t)nf*fat;
    uint64_t clusters=(spc && total>overhead)?(total-overhead)/spc:0;
    int plausible=signature&&jump&&bps==512&&hp_pow2(spc)&&spc<=128&&reserved&&nf>=1&&nf<=2&&!root&&!fat16&&fat&&total<=span&&clusters>=65525&&clusters<0x0ffffff5&&rootcl>=2&&rootcl<clusters+2&&ver==0&&(uint64_t)fat*512/4>=clusters+2;
    printf("[PH104B SD] vbr lba=%" PRIu32 " sig=%d jump=%d fat32label=%d exfat=%d bps=%u spc=%u reserved=%u fats=%u root=%u fat16=%u ver=%u\n",lba,signature,jump,label,exfat,bps,spc,reserved,nf,root,fat16,ver);
    printf("[PH104B SD] bpb total=%" PRIu32 " fat32=%" PRIu32 " hidden=%" PRIu32 " rootcl=%" PRIu32 " clusters=%" PRIu64 " fsinfo=%u backup=%u plausible=%d\n",total,fat,hidden,rootcl,clusters,fsinfo,backup,plausible);
    if(!plausible)return;
    // Only bounded reserved-area reads; no filesystem repairs or writes.
    uint8_t primary[90];memcpy(primary,a,sizeof primary);
    if(fsinfo && fsinfo<reserved && fsinfo<span && (uint64_t)lba+fsinfo<=UINT32_MAX && hp_repeat(read,ctx,lba+fsinfo,a,b,r))
        printf("[PH104B SD] fsinfo lba=%" PRIu32 " valid=%d\n",lba+fsinfo,hp32(a)==0x41615252&&hp32(a+484)==0x61417272&&hp32(a+508)==0xaa550000);
    if(backup && backup<reserved && backup<span && (uint64_t)lba+backup<=UINT32_MAX && hp_repeat(read,ctx,lba+backup,a,b,r))
        printf("[PH104B SD] backup lba=%" PRIu32 " sig=%d first90_match=%d\n",lba+backup,hp_sig(a),!memcmp(primary,a,sizeof primary));
}
static hani_sd_report hani_sd_probe(hani_sd_read_fn read,void *ctx,uint64_t capacity,uint8_t *a,uint8_t *b){
    hani_sd_report r={0}; if(!capacity||!hp_repeat(read,ctx,0,a,b,&r))return r;
    if(!hp_sig(a)){printf("[PH104B SD] sector0 signature invalid\n");return r;}
    // SFD candidate requires a recognizable signature or structurally plausible FAT32 BPB.
    if(!memcmp(a+82,"FAT32   ",8)||!memcmp(a+3,"EXFAT   ",8)||((a[0]==0xeb||a[0]==0xe9)&&hp16(a+11)==512&&hp_pow2(a[13])&&hp16(a+14)&&!hp16(a+17)&&hp32(a+36))){
        hp_volume(read,ctx,0,capacity,a,b,&r);return r;
    }
    uint32_t starts[4],sizes[4];unsigned types[4];
    for(unsigned i=0;i<4;i++){const uint8_t *p=a+446+i*16;types[i]=p[4];starts[i]=hp32(p+8);sizes[i]=hp32(p+12);}
    for(unsigned i=0;i<4;i++){
        printf("[PH104B SD] mbr slot=%u type=%02x start=%" PRIu32 " count=%" PRIu32 "\n",i+1,types[i],starts[i],sizes[i]);
        if(!types[i]||!starts[i]||!sizes[i]||types[i]==0xee||types[i]==5||types[i]==0xf||types[i]==0x85||(uint64_t)starts[i]+sizes[i]>capacity)continue;
        hp_volume(read,ctx,starts[i],sizes[i],a,b,&r);
    }
    return r;
}
#endif
