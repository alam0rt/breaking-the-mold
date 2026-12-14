/* stem_share.c - find name stems shared by several uncracked asset ids.
 *   gcc -O2 -o /tmp/stem_share tools/analysis/stem_share.c
 *   stem_share ROOTS.txt STEMS.txt TAILS.txt TARGETS.txt
 * Word files: one entry per line. TARGETS: "<hex id> <hex level bitmask>" per line.
 * Prints root+stem when >= 2 targets that share a level both complete with a tail.
 * Drop near-duplicate ids (Hamming distance <= 5) from TARGETS first, or they swamp the
 * output. One hit is noise; trust a stem only if words, images and levels agree.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
typedef unsigned u;static u rl(u x,int s){s&=31;return s?(x<<s)|(x>>(32-s)):x;}
static void add(u*h,int*s,const char*p){for(;*p;p++){int c=toupper(*p),v=c>='A'&&c<='Z'?c-64:c>='0'&&c<='9'?c-42:0;if(v){*s=(*s+v)&31;*h^=1u<<*s;}}}
typedef struct{u h;int s;char*w;}W;
static int ld(const char*f,W**o){FILE*fp=fopen(f,"r");char b[512];int n=0,c=1024;W*a=malloc(c*sizeof(W));while(fgets(b,512,fp)){b[strcspn(b,"\n")]=0;if(n==c)a=realloc(a,(c*=2)*sizeof(W));u h=0;int s=0;add(&h,&s,b);a[n++]=(W){h,s,strdup(b)};}*o=a;fclose(fp);return n;}
int main(int c,char**v){W*R,*A,*B;int r=ld(v[1],&R),a=ld(v[2],&A),b=ld(v[3],&B);u id[512],mk[512];int n=0;FILE*f=fopen(v[4],"r");while(fscanf(f,"%x %x",id+n,mk+n)==2)n++;
u cap=1;while(cap<3u*b)cap<<=1;int*V=malloc(4ull*cap);memset(V,-1,4ull*cap);unsigned char*bf=calloc(1<<26,1);
for(int i=0;i<b;i++){u k=(B[i].h*2654435761u)&(cap-1);k=(B[i].h*2654435761u>>4)&(cap-1);int d=0;while(V[k]>=0){if(B[V[k]].h==B[i].h){d=1;break;}k=(k+1)&(cap-1);}if(d)continue;V[k]=i;u z=(B[i].h*2654435761u)>>3;bf[z>>3]|=1<<(z&7);}
for(int i=0;i<r;i++)for(int j=0;j<a;j++){u h=R[i].h^rl(A[j].h,R[i].s);int s=(R[i].s+A[j].s)&31;int ht[64],hb[64],m=0;for(int t=0;t<n;t++){u g=rl(id[t]^h,32-s);u z=(g*2654435761u)>>3;if(!(bf[z>>3]>>(z&7)&1))continue;u k=(g*2654435761u>>4)&(cap-1);for(;V[k]>=0;k=(k+1)&(cap-1))if(B[V[k]].h==g){if(m<64){ht[m]=t;hb[m++]=V[k];}break;}}
if(m<2)continue;int ok=0;for(int x=0;x<m;x++)for(int y=0;y<x;y++)if(mk[ht[x]]&mk[ht[y]])ok=1;if(!ok)continue;printf("%d %s%s",m,R[i].w,A[j].w);for(int x=0;x<m;x++)printf(" | %08x %s",id[ht[x]],B[hb[x]].w);puts("");}}
