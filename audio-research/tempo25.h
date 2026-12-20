#include <stdint.h>
#include <string.h>
// Mono 24 kHz, 60 ms. Keep both edges intact. Find similar waveform
// regions, insert one pitch period (or a multiple) with a 10 ms overlap.
// Carry timing error to the next packet rather than forcing a fixed lag.
enum { FRAME24=1440, EXTRA24=480, CROSS24=240 };
static int stretch25(int16_t *x,int *debt,int pct) {
 if(pct<85 || pct>=100)return 0;
 int step=(FRAME24*(100-pct)+pct/2)/pct;
 int goal=*debt+step;
 if(goal<48){*debt=goal;return 0;}
 int lag=0,mid=0;
 uint32_t best=UINT32_MAX;
 for(int m=500;m<=1000;m+=250){
  for(int k=60;k<=EXTRA24;k++){
   uint32_t err=0,power=1200;
   for(int i=m;i<m+CROSS24;i+=4){
    int p=x[i]>>7,q=x[i-k]>>7;
    err+=(p-q)*(p-q);
    power+=p*p+q*q;
   }
   int d=k-goal;
   uint32_t cost=(err*128u)/(1+power/256u)+d*d/8;
   if(cost<best){best=cost;mid=m;lag=k;}
  }
 }
 // Strong transient or poor match: defer a single insertion.
 if(best>14500 && goal<175 && step<130){*debt=goal;return 0;}
 if(goal-lag>270)lag=goal-270;
 *debt=goal-lag;
 if(*debt>270)*debt=270;
 int end=mid+CROSS24;
 memmove(x+end,x+end-lag,(FRAME24-end+lag)*sizeof(*x));
 for(int i=CROSS24-1;i>=0;--i){
  int j=mid+i;
  x[j]=(int16_t)(((CROSS24-i)*x[j]+i*x[j-lag])/CROSS24);
 }
 return lag;
}
