#include "tempo25.h"
#include <math.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
int main(){
 int tones[]={0,85,110,137,173,200,230,255,300,440,-1};
 for(int pct=85;pct<=100;pct++)for(int v=0;v<11;v++){
 int f=tones[v],debt=0,total=0,cross=0,prev=0;
 for(int b=0;b<400;b++){
  int16_t x[FRAME24+EXTRA24],orig[FRAME24];
  for(int i=0;i<FRAME24;i++)orig[i]=x[i]=f<0?(rand()%65536)-32768:30000*sin(2*M_PI*f*(b*FRAME24+i)/24000.);
  int n=stretch25(x,&debt,pct);
  assert(n>=0&&n<=EXTRA24);
  assert(!memcmp(x,orig,400*2)&&!memcmp(x+FRAME24+n-200,orig+FRAME24-200,400));
  for(int i=0;i<FRAME24+n;i++){if(prev<=0&&x[i]>0)cross++;prev=x[i];}
  total+=FRAME24+n;
 }
 double speed=400.*FRAME24/total,hz=24000.*cross/total;
 printf("%d Hz -> %.2f Hz, speed %.4f\n",f,hz,speed);
 assert(fabs(speed-pct/100.)<0.0015);
 if(f>0)assert(fabs(hz-f)<1.0);
 }
}
