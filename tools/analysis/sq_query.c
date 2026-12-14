// Slot-based calcHash query tool used for Round 24 (docs/reference/asset-hash-ids.md).
// build: gcc -O3 -o sq_query sq_query.c
// stdin lines: label | id,id,@state:shift | slot | slot ...   ('-' = empty token)
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
typedef uint32_t u;
static u rl(u x,int r){r&=31;return r?x<<r|x>>(32-r):x;}
static void H(const char*s,u*h,int*k){*h=0;*k=0;for(;*s;s++){int c=*s,v;if(c>='A'&&c<='Z')v=c-64;else if(c>='0'&&c<='9')v=c-42;else continue;*k=(*k+v)&31;*h^=1u<<*k;}}
typedef struct{char*s;u h;int k;}T;
static T*sl[12];static int n[12],ns;static u id[1024];static int st[1024],ni;static int cur[12];static long long cnt;static char*lab;static unsigned char bl[1<<20];
static void rec(int d,u h,int k){ if(d==ns){cnt++;if(!bl[(h^h>>13)&0xfffff])return;for(int i=0;i<ni;i++)if(id[i]==h&&(st[i]<0||st[i]==k)){printf("  HIT %s %08x%s ",lab,h,st[i]>=0?"@":"");for(int j=0;j<ns;j++)if(strcmp(sl[j][cur[j]].s,"-"))printf("%s%s",j?"_":"",sl[j][cur[j]].s);puts("");}return;}
 for(int i=0;i<n[d];i++){cur[d]=i;rec(d+1,h^rl(sl[d][i].h,k),(k+sl[d][i].k)&31);}}
int main(){char*l=0;size_t c=0;while(getline(&l,&c,stdin)>0){l[strcspn(l,"\n")]=0;if(!*l||*l=='#')continue;char*sv,*p=strtok_r(l,"|",&sv);lab=p;p=strtok_r(0,"|",&sv);ni=0;ns=0;cnt=0;char*s2;for(char*q=strtok_r(p,", ",&s2);q;q=strtok_r(0,", ",&s2)){if(*q=='@'){char*e;id[ni]=strtoul(q+1,&e,16);st[ni++]=atoi(e+1);}else{id[ni]=strtoul(q,0,16);st[ni++]=-1;}}
 while((p=strtok_r(0,"|",&sv))){sl[ns]=malloc(sizeof(T)*200000);n[ns]=0;for(char*q=strtok_r(p,", ",&s2);q;q=strtok_r(0,", ",&s2)){T*t=&sl[ns][n[ns]++];t->s=q;H(q,&t->h,&t->k);}ns++;}
 int fs=0;for(int i=0;i<ni;i++)fs+=st[i]>=0;
 memset(bl,0,sizeof bl);for(int i=0;i<ni;i++)bl[(id[i]^id[i]>>13)&0xfffff]=1;rec(0,0,0);printf("%s: cands=%lld ids=%d expFP=%.4f\n",lab,cnt,ni,cnt*((ni-fs)+fs/32.0)/4294967296.0);}}
