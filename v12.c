/* CAIN-42 V11 lambda engine. Searches for list programs built from small synthesised functions:
 * per-element maps, filters, sorts by a computed key, repeats, ranges, if-then-else, large constants.
 * stdin: one task per line "id nex | in | out | in | out ..." ; stdout: "id<TAB>cost<TAB>evals<TAB>program" or "id\t-1\tevals\t".
 * Every function is total: division or remainder by 0 gives 0, nth outside the list gives 0, values clamp to +-30000. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#define ML 64
#define NX 24
#define MAXE 24000
#define MAXP 1600
#define STR 1200
typedef int16_t S; typedef struct{int n;S v[ML];}Li;
typedef struct{uint8_t op,c,b;int x,y;uint32_t off;uint64_t h;}Ex; /* b: boolean */
enum{T0,ADD,SUB,MUL,DIV,MOD,MAX_,MIN_,ABSD,NTH,EQ,LT,AND,OR,NOT,NO};
static const char*ON[]={"","+","-","*","/","%","max","min","absd","nth","=","<","and","or","not"};
static int X;static Li In[NX],Tg[NX];
static Ex E[MAXE];static int nE;static S*A;static uint32_t nA;static int32_t H[1<<16];
static int P,Pn[NX],Po[NX];static S ex_of[MAXP],jj[MAXP];static const Li*Src;
static char tn[256][STR/4];
static void context(const Li*,int,int);static void grow(int,int);
/* V12: self-written library. Learned expressions become one-step building blocks. */
#define ML_ 120
static char lib[ML_][STR/4];static int libc_[ML_],nlib;static char an_[110][12];static S av_[110][MAXP];static int nav;static int nT;static long evals,budget;
static int best;static char bp[STR];
static int mined[40],nm;
static inline int cl(long v){return v>30000?30000:v<-30000?-30000:(int)v;}
static uint64_t hs(const S*v,int n){uint64_t h=0x243F6A8885A308D3ULL,g=0x13198A2E03707344ULL,w[2];int i=0;
 for(;i+8<=n;i+=8){memcpy(w,v+i,16);h=(h^w[0])*0x9E3779B97F4A7C15ULL;h^=h>>32;g=(g^w[1])*0xC2B2AE3D27D4EB4FULL;g^=g>>32;}
 if(i<n){w[0]=w[1]=0;memcpy(w,v+i,2*(n-i));h=(h^w[0])*0x9E3779B97F4A7C15ULL;h^=h>>32;g=(g^w[1])*0xC2B2AE3D27D4EB4FULL;g^=g>>32;}
 h^=g*0xFF51AFD7ED558CCDULL;h^=h>>29;h*=0xC4CEB9FE1A85EC53ULL;h^=h>>32;return h;}
static int look(uint64_t h,int b){for(uint32_t i=(h+b)&65535;H[i]>=0;i=(i+1)&65535)if(E[H[i]].h==h&&E[H[i]].b==b)return H[i];return -1;}
#define VAL(e) (A+E[e].off)
#define ARENA (24u<<20)
static int addv(const S*v,int op,int c,int b,int x,int y,uint64_t h){
 if(nE>=MAXE||nA+P>ARENA)return -2; E[nE]=(Ex){op,c,b,x,y,nA,h};memcpy(A+nA,v,2*P);nA+=P;
 uint32_t i=(h+b)&65535;while(H[i]>=0)i=(i+1)&65535;H[i]=nE;return nE++;}
static void app(char*o,const char*s){size_t n=strlen(o);if(n+strlen(s)<STR-1)strcpy(o+n,s);}
static void show(int e,char*o){if(E[e].op==T0){app(o,tn[E[e].x]);return;}app(o,"(");app(o,ON[E[e].op]);app(o," ");show(E[e].x,o);if(E[e].op!=NOT&&E[e].op!=NTH){app(o," ");show(E[e].y,o);}app(o,")");}
static inline int f2(int op,int a,int b){switch(op){case ADD:return cl(a+b);case SUB:return cl(a-b);case MUL:return cl((long)a*b);case DIV:return b?a/b:0;case MOD:{if(!b)return 0;int r=a%b;return r&&((r<0)!=(b<0))?r+b:r;}
 case MAX_:return a>b?a:b;case MIN_:return a<b?a:b;case ABSD:return abs(a-b);case EQ:return a==b;case LT:return a<b;case AND:return a&&b;case OR:return a||b;}return 0;}
/* ---- current problem: wrappers around the piece being solved ---- */
static char pre[STR],post[STR];static int wc;static Li T[NX];static const char*srcs;static int srcc;
static void offer(int c,const char*core){c+=wc;if(c<best){best=c;bp[0]=0;app(bp,pre);app(bp,core);app(bp,post);}}
static char B_[STR];
#define CORE(c,...) do{if((c)+srcc+wc<best){char t1[STR]="",t2[STR]="",t3[STR]="",t4[STR]="";(void)t1;(void)t2;(void)t3;(void)t4;__VA_ARGS__;offer((c)+srcc,B_);}}while(0)
static int same(const Li*o){for(int x=0;x<X;x++)if(o[x].n!=T[x].n||memcmp(o[x].v,T[x].v,2*o[x].n))return 0;return 1;}
static int len1,samelen,perm,sub,dbl,tot,distinct;static uint64_t gh,ga,gb;static S goal[MAXP];
static int build_mode;static char lenx[STR];
/* test an integer expression given its values */
static void testint(const S*v,uint64_t h,int c,int op,int x,int y){
#define SH(t) do{if(op==T0)app(t,tn[x]);else{app(t,"(");app(t,ON[op]);app(t," ");show(x,t);if(op!=NOT&&op!=NTH){app(t," ");show(y,t);}app(t,")");}}while(0)
 if(samelen&&h==gh&&!memcmp(v,goal,2*P)){if(build_mode)CORE(c+1,SH(t1);snprintf(B_,STR,"(build %s %s %s)",srcs,lenx,t1));else CORE(c+1,SH(t1);snprintf(B_,STR,"(map %s %s)",srcs,t1));}
 if(build_mode)return;
 if(len1){int ok=1,k;static const char*nm_[]={"sum","prod","maxl","minl"};for(k=0;k<4;k++){ok=1;for(int e=0;e<X&&ok;e++){long s=k==0?0:k==1?1:Pn[e]?v[Po[e]]:0;for(int i=0;i<Pn[e];i++){int q=v[Po[e]+i];if(k==0)s+=q;else if(k==1)s=cl(s*q);else if(k==2)s=q>s?q:s;else s=q<s?q:s;}ok=cl(s)==T[e].v[0];}if(ok)CORE(c+2,SH(t1);snprintf(B_,STR,"(%s (map %s %s))",nm_[k],srcs,t1));}}
 if(distinct&&!samelen){int ok=1;for(int e=0;e<X&&ok;e++){int n=0;for(int i=0;i<Pn[e]&&ok;i++){int q=v[Po[e]+i],z=0;while(z<n&&T[e].v[z]!=q)z++;if(z==n){if(n<T[e].n&&T[e].v[n]==q)n++;else ok=0;}else if(z>n)ok=0;}ok=ok&&n==T[e].n;}if(ok)CORE(c+2,SH(t1);snprintf(B_,STR,"(uniq (map %s %s))",srcs,t1));}
 if(perm)for(int d=0;d<2;d++){int ok=1;for(int e=0;e<X&&ok;e++){int n=Pn[e];S id[ML];for(int i=0;i<n;i++){int k=i;while(k>0&&(d?v[Po[e]+id[k-1]]<v[Po[e]+i]:v[Po[e]+id[k-1]]>v[Po[e]+i])){id[k]=id[k-1];k--;}id[k]=i;}for(int i=0;i<n&&ok;i++)ok=Src[e].v[id[i]]==T[e].v[i];}if(ok)CORE(c+2,SH(t1);snprintf(B_,STR,"(%s %s %s)",d?"sortdesc":"sortby",srcs,t1));}
 {int ok=1,s=0;for(int i=0;i<P&&ok;i++){ok=v[i]>=0;s+=v[i];ok=ok&&s<=tot;}if(ok&&s==tot){ /* v as a length: repeat or range */
   int r1=1;for(int e=0;e<X&&ok;e++){int s2=0;for(int i=0;i<Pn[e];i++)s2+=v[Po[e]+i];ok=s2==T[e].n;}
   if(ok){S rq[MAXP];uint8_t free_[MAXP];for(int e=0;e<X;e++){int k=0;for(int i=0;i<Pn[e];i++){int m=v[Po[e]+i];free_[Po[e]+i]=!m;for(int z=0;z<m;z++,k++){if(!z)rq[Po[e]+i]=T[e].v[k];else{ok=ok&&T[e].v[k]==rq[Po[e]+i];}r1=r1&&T[e].v[k]==z+1;}}}
    if(r1)CORE(c+2,SH(t1);snprintf(B_,STR,"(ranges %s 1 %s)",srcs,t1));
    if(ok)for(int q=0;q<nE&&E[q].c<=3;q++)if(!E[q].b){S*w=VAL(q);int g=1;for(int i=0;i<P&&g;i++)g=free_[i]||w[i]==rq[i];if(g){CORE(c+2+E[q].c,show(q,t1);SH(t2);snprintf(B_,STR,"(repeat %s %s %s)",srcs,t1,t2));break;}}}}}
 /* range from a low-cost start up to v */
 if(c<=3&&tot>0)for(int q=0;q<nE&&E[q].c<=1;q++)if(!E[q].b){S*w=VAL(q);int ok=1;for(int e=0;e<X&&ok;e++){int k=0;for(int i=0;i<Pn[e]&&ok;i++)for(int z=w[Po[e]+i];z<=v[Po[e]+i]&&ok;z++,k++)ok=k<T[e].n&&T[e].v[k]==z;ok=ok&&k==T[e].n;}if(ok)CORE(c+2+E[q].c,show(q,t1);SH(t2);snprintf(B_,STR,"(ranges %s %s %s)",srcs,t1,t2));}
}
static Li fs[NX];
static void testbool(const S*p,int c,int op,int x,int y){
 if(build_mode)return;int k=0,ok=1,ag=len1?31:0,lenok=1,m1=1,m2=1,m3=1,m4=1;
 for(int e=0;e<X;e++){int n=0,o=Po[e],N=Pn[e],fi=-1,la=-1;long s=0,pr=1;int fl=0,ll=0;const S*sv=Src[e].v;
  for(int i=0;i<N;i++)if(p[o+i]){if(fi<0)fi=i;la=i;if(ok&&(n>=T[e].n||sv[i]!=T[e].v[n]))ok=0;if(!n)fl=sv[i];ll=sv[i];n++;s+=sv[i];pr=cl(pr*sv[i]);}
  if(n!=T[e].n){ok=0;lenok=0;}
  if(ag){int t=T[e].v[0];if(cl(s)!=t)ag&=~1;if(pr!=t)ag&=~2;if(n!=t)ag&=~4;if(!n||fl!=t)ag&=~8;if(!n||ll!=t)ag&=~16;}
  int a=fi<0?N:fi; if(m1)m1=a==T[e].n&&!memcmp(sv,T[e].v,2*a);              /* before the first p */
  if(m2){int b=fi<0?N:fi;m2=N-b==T[e].n&&!memcmp(sv+b,T[e].v,2*(N-b));}       /* from the first p on */
  if(m3){int b=la+1;m3=N-b==T[e].n&&!memcmp(sv+b,T[e].v,2*(N-b));}            /* after the last p */
  if(m4){int b=fi<0?N:fi+1;m4=N-b==T[e].n&&!memcmp(sv+b,T[e].v,2*(N-b));}}    /* after the first p */
 if(ok)CORE(c+1,SH(t1);snprintf(B_,STR,"(filter %s %s)",srcs,t1));
 static const char*an[]={"sum","prod","len","head","last"};for(k=0;k<5;k++)if(ag>>k&1)CORE(c+2,SH(t1);snprintf(B_,STR,"(%s (filter %s %s))",an[k],srcs,t1));
 if(m1)CORE(c+1,SH(t1);snprintf(B_,STR,"(before %s %s)",srcs,t1));if(m2)CORE(c+1,SH(t1);snprintf(B_,STR,"(from %s %s)",srcs,t1));
 if(m3)CORE(c+1,SH(t1);snprintf(B_,STR,"(afterlast %s %s)",srcs,t1));if(m4)CORE(c+1,SH(t1);snprintf(B_,STR,"(after %s %s)",srcs,t1));
 if(lenok&&!ok&&tot>=4&&c<=5){S rq[MAXP];for(int e=0;e<X;e++){int n=0;for(int i=0;i<Pn[e];i++)if(p[Po[e]+i])rq[Po[e]+i]=T[e].v[n++];}
  for(int q=0;q<nE&&E[q].c<=4;q++)if(!E[q].b){S*w=VAL(q);int g=1;for(int i=0;i<P&&g;i++)g=!p[i]||w[i]==rq[i];if(g){CORE(c+2+E[q].c,SH(t1);show(q,t2);snprintf(B_,STR,"(mapif %s %s %s)",srcs,t1,t2));break;}}}
}
static void term(const char*nm_,S*v,int c){if(nav<110){strcpy(an_[nav],nm_);memcpy(av_[nav++],v,2*P);}uint64_t h=hs(v,P);evals++;if(look(h,0)>=0||nT>=250)return;strcpy(tn[nT],nm_);int e=addv(v,T0,c,0,nT,0,h);if(e>=0){nT++;testint(v,h,c,T0,nT-1,0);}}
static const Li*pos_src(int e){return &Src[e];}
/* evaluates a library expression at every position; returns -1 if it uses a name this context lacks, else 1 for true/false, 0 for a number */
static int lev(const char**s,S*o){while(**s==' ')++*s;char t[32];int n=0;
 if(**s!='('){while(**s&&**s!=' '&&**s!=')'&&n<31)t[n++]=*(*s)++;t[n]=0;if((t[0]>='0'&&t[0]<='9')||t[0]=='-'){int q=atoi(t);for(int k=0;k<P;k++)o[k]=q;return 0;}
  for(int i=0;i<nav;i++)if(!strcmp(an_[i],t)){memcpy(o,av_[i],2*P);return 0;}return -1;}
 ++*s;while(**s!=' '&&n<31)t[n++]=*(*s)++;t[n]=0;int op=0;for(int i=1;i<NO;i++)if(!strcmp(ON[i],t))op=i;if(!op)return -1;
 S a[MAXP],b[MAXP];if(lev(s,a)<0)return -1;if(op!=NOT&&op!=NTH&&lev(s,b)<0)return -1;while(**s==' ')++*s;if(**s==')')++*s;evals++;
 if(op==NOT)for(int k=0;k<P;k++)o[k]=!a[k];else if(op==NTH)for(int k=0;k<P;k++){const Li*q=pos_src(ex_of[k]);o[k]=a[k]>=1&&a[k]<=q->n?q->v[a[k]-1]:0;}else for(int k=0;k<P;k++)o[k]=f2(op,a[k],b[k]);
 return op>=EQ;}
static void addlib(void){for(int l=0;l<nlib;l++){S v[MAXP];const char*s=lib[l];int b=lev(&s,v);if(b<0)continue;uint64_t h=hs(v,P);evals++;if(look(h,b)>=0||nT>=250)continue;strcpy(tn[nT],lib[l]);int e=addv(v,T0,libc_[l],b,nT,0,h);if(e<0)continue;nT++;
  if(b)testbool(v,libc_[l],T0,nT-1,0);else testint(v,h,libc_[l],T0,nT-1,0);}}
/* position context: elements of the source (build=0) or output positions (build=1), or one position per example (scalar=1) */
static void context(const Li*src,int build,int scalar){
 Src=src;build_mode=build;P=0;nE=0;nA=0;nT=0;nav=0;memset(H,255,sizeof H);
 for(int e=0;e<X;e++){Po[e]=P;Pn[e]=scalar?1:build?T[e].n:src[e].n;for(int i=0;i<Pn[e]&&P<MAXP;i++){ex_of[P]=e;jj[P]=i+1;P++;}}
 tot=0;len1=1;samelen=1;distinct=1;perm=1;
 for(int e=0;e<X;e++){tot+=T[e].n;len1&=T[e].n==1;samelen&=T[e].n==Pn[e];perm&=T[e].n==Pn[e];for(int i=0;i<T[e].n;i++)for(int k=0;k<i;k++)if(T[e].v[i]==T[e].v[k])distinct=0;}
 if(build||scalar)perm=0;
 if(perm)for(int e=0;e<X&&perm;e++)for(int i=0;i<Pn[e]&&perm;i++){int a=0,b=0;for(int k=0;k<Pn[e];k++){a+=src[e].v[k]==src[e].v[i];b+=T[e].v[k]==src[e].v[i];}perm=a==b;}
 if(samelen){for(int i=0;i<P;i++)goal[i]=T[ex_of[i]].v[jj[i]-1];gh=hs(goal,P);}
 S v[MAXP];
#define TM(nm,c,ex) do{for(int i=0;i<P;i++){const Li*s=pos_src(ex_of[i]);const Li*in=&In[ex_of[i]];int j=jj[i],n=s->n;(void)s;(void)in;(void)j;(void)n;v[i]=cl(ex);}term(nm,v,c);}while(0)
 if(!scalar){TM("x",1,j<=n?s->v[j-1]:0);TM("j",1,j);}
 TM("n",1,n);TM("fst",1,n?s->v[0]:0);TM("lst",1,n?s->v[n-1]:0);TM("snd",1,n>1?s->v[1]:0);
 char b[12];for(int k=0;k<=10;k++){sprintf(b,"%d",k);TM(b,1,k);}
 TM("a1",1,in->n?in->v[0]:0);TM("a2",1,in->n>1?in->v[1]:0);TM("az",2,in->n?in->v[in->n-1]:0);TM("an",1,in->n);
 TM("mx",1,({int m=n?s->v[0]:0;for(int k=1;k<n;k++)if(s->v[k]>m)m=s->v[k];m;}));TM("mn",1,({int m=n?s->v[0]:0;for(int k=1;k<n;k++)if(s->v[k]<m)m=s->v[k];m;}));
 TM("sum",1,({long m=0;for(int k=0;k<n;k++)m+=s->v[k];m;}));
 TM("uq",2,({int m=0;for(int k=0;k<n;k++){int z=0;while(s->v[z]!=s->v[k])z++;m+=z==k;}m;}));
 if(!scalar){TM("prv",2,j>1&&j-1<=n?s->v[j-2]:0);TM("nxt",2,j<n?s->v[j]:0);
  TM("opp",2,j<=n?s->v[n-j]:0);TM("cin",2,({int m=0;if(j<=n)for(int k=0;k<in->n;k++)m+=in->v[k]==s->v[j-1];m;}));
  TM("ones",2,j<=n?abs(s->v[j-1])%10:0);TM("tens",2,j<=n?abs(s->v[j-1])/10%10:0);
  TM("dsum",2,({int m=0;if(j<=n)for(int q=abs(s->v[j-1]);q;q/=10)m+=q%10;m;}));TM("dprod",2,({int m=0;if(j<=n){int q=abs(s->v[j-1]);m=q?1:0;for(;q;q/=10)m*=q%10;}m;}));
  TM("cnt",1,({int m=0;if(j<=n)for(int k=0;k<n;k++)m+=s->v[k]==s->v[j-1];m;}));TM("sofar",1,({int m=0;if(j<=n)for(int k=0;k<j;k++)m+=s->v[k]==s->v[j-1];m;}));
  TM("cmax",1,({int m=n?s->v[0]:0;for(int k=1;k<j&&k<n;k++)if(s->v[k]>m)m=s->v[k];m;}));TM("cmin",2,({int m=n?s->v[0]:0;for(int k=1;k<j&&k<n;k++)if(s->v[k]<m)m=s->v[k];m;}));
  TM("csum",2,({long m=0;for(int k=0;k<j&&k<n;k++)m+=s->v[k];m;}));TM("cprod",2,({long m=1;for(int k=0;k<j&&k<n;k++)m=cl(m*s->v[k]);m;}));
  TM("rank",1,({int m=0;if(j<=n)for(int k=0;k<n;k++)m+=s->v[k]<s->v[j-1];m;}));TM("pmax",2,({int m=-30000;for(int k=0;k<j-1&&k<n;k++)if(s->v[k]>m)m=s->v[k];m;}));}
 for(int k=0;k<nm;k++){sprintf(b,"%d",mined[k]);TM(b,2,mined[k]);}
 addlib();
}
static void grow(int maxc,int store){
 S v[MAXP];int lo[16]={0},hi[16]={0};int c0=0;
 for(int i=0;i<nE;i++){}                                  /* terminals are cost 1 then 2, not contiguous: index by scan */
 static int L[16][MAXE];int nL[16]={0};for(int i=0;i<nE;i++)L[E[i].c][nL[E[i].c]++]=i;(void)lo;(void)hi;(void)c0;
 static const int OR_[]={NOT,EQ,LT,MOD,AND,OR,MUL,ADD,SUB,DIV,NTH,ABSD,MAX_,MIN_};
 for(int c=2;c<=maxc;c++)for(int oi=0;oi<NO-1;oi++){int op=OR_[oi];
  if(op==NOT||op==NTH){int n=nL[c-1];for(int i=0;i<n;i++){int a=L[c-1][i];if(op==NOT?E[a].op==NOT:E[a].b)continue;if(evals>budget)return;evals++;S*p=VAL(a);
    if(op==NOT)for(int k=0;k<P;k++)v[k]=!p[k];else for(int k=0;k<P;k++){const Li*s=pos_src(ex_of[k]);v[k]=p[k]>=1&&p[k]<=s->n?s->v[p[k]-1]:0;}
    uint64_t h=hs(v,P);int b=op==NOT;if(look(h,b)>=0)continue;if(c+srcc+wc<best){if(b)testbool(v,c,op,a,0);else testint(v,h,c,op,a,0);}
    if(c<=store){int e=addv(v,op,c,b,a,0,h);if(e>=0)L[c][nL[c]++]=e;}}continue;}
  int bo=op==AND||op==OR,br=op>=EQ,com=op==ADD||op==MUL||op==MAX_||op==MIN_||op==ABSD||op==EQ||bo;
  for(int ca=1;ca<c-1;ca++){int cb=c-1-ca;if(com&&ca>cb)continue;int na=nL[ca],nb=nL[cb];
   for(int i=0;i<na;i++){int a=L[ca][i];if(E[a].b!=bo)continue;S*p=VAL(a);
    for(int q=com&&ca==cb?i+1:0;q<nb;q++){int d=L[cb][q];if(E[d].b!=bo)continue;if(op==MOD&&E[a].op==T0&&(tn[E[a].x][0]>='0'&&tn[E[a].x][0]<='9'))continue;if(evals>budget)return;evals++;S*r=VAL(d);
     switch(op){
#define LP(O,e_) case O:for(int k=0;k<P;k++){int a_=p[k],b_=r[k];v[k]=e_;}break
      LP(EQ,a_==b_);LP(LT,a_<b_);LP(AND,a_&b_);LP(OR,a_|b_);LP(MAX_,a_>b_?a_:b_);LP(MIN_,a_<b_?a_:b_);
      default:for(int k=0;k<P;k++)v[k]=f2(op,p[k],r[k]);}
     uint64_t h=hs(v,P);if(look(h,br)>=0)continue;
     if(c+srcc+wc<best){if(br)testbool(v,c,op,a,d);else{testint(v,h,c,op,a,d);if(op==MOD)testbool(v,c,op,a,d);}}
     if(c<=store){int e=addv(v,op,c,br,a,d,h);if(e>=0)L[c][nL[c]++]=e;}}}}}
}
/* if-then-else over the map goal: cover the positions with two or three branches */
#define W ((MAXP+63)/64)
typedef struct{uint64_t m[W];int e;}Mk;
static Mk Fm[1500],Pm[1500];
static int noj,noc; /* switched off only for the comparison versions */
static void cover(int maxf,int maxp){if(noc)return;
 if(!samelen||P<6)return;int w=(P+63)/64,nf=0,np=0;uint64_t full[W]={0};for(int i=0;i<P;i++)full[i>>6]|=1ULL<<(i&63);
 for(int e=0;e<nE;e++){S*v=VAL(e);Mk m;memset(&m,0,sizeof m);m.e=e;int any=0;
  if(!E[e].b){if(nf>=maxf)continue;for(int i=0;i<P;i++)if(v[i]==goal[i]){m.m[i>>6]|=1ULL<<(i&63);any++;}if(any<2)continue;int d=0;for(int k=0;k<nf&&!d;k++){d=1;for(int z=0;z<w&&d;z++)d=!(m.m[z]&~Fm[k].m[z]);}if(!d)Fm[nf++]=m;}
  else{if(np>=maxp)continue;for(int i=0;i<P;i++)if(v[i]){m.m[i>>6]|=1ULL<<(i&63);any++;}if(any<2||P-any<2)continue;Pm[np++]=m;}}
 static int one[1500][2];int n1=0;
 for(int p=0;p<np;p++){int a=-1,b=-1;for(int f=0;f<nf&&(a<0||b<0);f++){int oa=1,ob=1;for(int z=0;z<w;z++){if(Pm[p].m[z]&~Fm[f].m[z])oa=0;if((full[z]&~Pm[p].m[z])&~Fm[f].m[z])ob=0;}if(oa&&a<0)a=f;if(ob&&b<0)b=f;}
  evals+=nf/4+1;
  if(a>=0&&b>=0){int x=E[Pm[p].e].c,y=E[Fm[a].e].c,u=E[Fm[b].e].c;CORE(x+y+u+2,show(Pm[p].e,t1);show(Fm[a].e,t2);show(Fm[b].e,t3);if(build_mode)snprintf(B_,STR,"(build %s %s (if %s %s %s))",srcs,lenx,t1,t2,t3);else snprintf(B_,STR,"(map %s (if %s %s %s))",srcs,t1,t2,t3));}
  else if(a>=0&&n1<250&&E[Pm[p].e].c<=3){one[n1][0]=p;one[n1++][1]=a;}}
 if(best<9999)return;
 for(int i=0;i<n1;i++)for(int k=0;k<n1;k++)if(i!=k){int p=one[i][0],q=one[k][0];uint64_t r[W];int c2=0;for(int z=0;z<w;z++){r[z]=full[z]&~Pm[p].m[z]&~Pm[q].m[z];c2+=__builtin_popcountll(Pm[q].m[z]&~Pm[p].m[z]);}if(c2<2)continue;
  if(E[Pm[p].e].c+E[Pm[q].e].c+E[Fm[one[i][1]].e].c+E[Fm[one[k][1]].e].c+5+srcc+wc>=best)continue;evals+=nf/8+1;
  for(int f=0;f<nf;f++){int ok=1;for(int z=0;z<w&&ok;z++)ok=!(r[z]&~Fm[f].m[z]);if(ok){int a=one[i][1],b=one[k][1];CORE(E[Pm[p].e].c+E[Pm[q].e].c+E[Fm[a].e].c+E[Fm[b].e].c+E[Fm[f].e].c+4,show(Pm[p].e,t1);show(Fm[a].e,t2);char u1[STR]="",u2[STR]="";show(Pm[q].e,u1);show(Fm[b].e,u2);show(Fm[f].e,t3);
    if(build_mode)snprintf(B_,STR,"(build %s %s (if %s %s (if %s %s %s)))",srcs,lenx,t1,t2,u1,u2,t3);else snprintf(B_,STR,"(map %s (if %s %s (if %s %s %s)))",srcs,t1,t2,u1,u2,t3));break;}}}
}
/* two stored expressions joined by + - or *: solve for the second one and look it up */
static void join(void){if(noj)return;if(!samelen||P<4)return;S w[MAXP];int N=nE;for(int e=0;e<N;e++){if(E[e].b||E[e].c+2+srcc+wc>=best)continue;S*v=VAL(e);evals+=3;
 for(int k=0;k<4;k++){int ok=1;for(int i=0;i<P&&ok;i++){int g=goal[i],a=v[i];if(k==0)w[i]=cl(g-a);else if(k==1)w[i]=cl(a-g);else if(k==2)w[i]=cl(g+a);else{ok=a&&g%a==0;if(ok)w[i]=g/a;}}
  if(!ok)continue;int q=look(hs(w,P),0);if(q<0)continue;S*u=VAL(q);for(int i=0;i<P&&ok;i++)ok=f2(k==0?ADD:k==3?MUL:SUB,k==2?u[i]:v[i],k==2?v[i]:u[i])==goal[i];if(!ok)continue;int c=E[e].c+E[q].c+2;static const char*O2[]={"+","-","-","*"};
  CORE(c,show(k==2?q:e,t1);show(k==2?e:q,t2);if(build_mode)snprintf(B_,STR,"(build %s %s (%s %s %s))",srcs,lenx,O2[k],t1,t2);else snprintf(B_,STR,"(map %s (%s %s %s))",srcs,O2[k],t1,t2));}}}
/* a filter made of two conditions joined by and / or */
static Mk Cm[900];static uint8_t Cn[900];
static void filt2(void){if(noj)return;if(build_mode||P<6)return;int w=(P+63)/64;uint64_t m1[W]={0},m0[W]={0},full[W]={0};
 for(int e=0;e<X;e++){if(T[e].n>Pn[e])return;for(int i=0;i<Pn[e];i++){int x=Src[e].v[i],a=0,b=0,p=Po[e]+i;for(int k=0;k<Pn[e];k++)a+=Src[e].v[k]==x;for(int k=0;k<T[e].n;k++)b+=T[e].v[k]==x;if(b>a)return;full[p>>6]|=1ULL<<(p&63);if(!b)m0[p>>6]|=1ULL<<(p&63);else if(b==a)m1[p>>6]|=1ULL<<(p&63);}for(int k=0;k<T[e].n;k++){int f=0;for(int i=0;i<Pn[e];i++)f|=Src[e].v[i]==T[e].v[k];if(!f)return;}}
 for(int md=0;md<2;md++){int n=0;for(int c=1;c<=4;c++)for(int e=0;e<nE&&n<900;e++){if(E[e].c!=c||!(E[e].b||E[e].op==MOD))continue;S*v=VAL(e);
   for(int g=0;g<(E[e].op==MOD?2:1)&&n<900;g++){Mk m;memset(&m,0,sizeof m);m.e=e;for(int i=0;i<P;i++)if((v[i]!=0)!=g)m.m[i>>6]|=1ULL<<(i&63);int ok=1;for(int z=0;z<w&&ok;z++)ok=md?!(m.m[z]&m0[z]):!(m1[z]&~m.m[z]);if(ok){Cm[n]=m;Cn[n++]=g;}}}
  for(int i=0;i<n;i++)for(int k=i+1;k<n;k++){int c=E[Cm[i].e].c+E[Cm[k].e].c+Cn[i]+Cn[k]+2;if(c+srcc+wc>=best)continue;int ok=1;uint64_t u[W];for(int z=0;z<w&&ok;z++){u[z]=md?Cm[i].m[z]|Cm[k].m[z]:Cm[i].m[z]&Cm[k].m[z];ok=!(m1[z]&~u[z])&&!(u[z]&m0[z]);}evals+=!(k&7);if(!ok)continue;
   for(int e=0;e<X&&ok;e++){int q=0;for(int a=0;a<Pn[e]&&ok;a++){int p=Po[e]+a;if(u[p>>6]>>(p&63)&1){ok=q<T[e].n&&T[e].v[q]==Src[e].v[a];q++;}}ok=ok&&q==T[e].n;}
   if(ok)CORE(c,if(Cn[i])app(t1,"(not ");show(Cm[i].e,t1);if(Cn[i])app(t1,")");if(Cn[k])app(t2,"(not ");show(Cm[k].e,t2);if(Cn[k])app(t2,")");snprintf(B_,STR,"(filter %s (%s %s %s))",srcs,md?"or":"and",t1,t2));}}}
/* interleaved pairs: output is f(x),g(x) for each x */
static void pairs(void){if(build_mode)return;for(int e=0;e<X;e++)if(T[e].n!=2*Pn[e])return;int r[2]={-1,-1};
 for(int s=0;s<2;s++){S g[MAXP];for(int i=0;i<P;i++)g[i]=T[ex_of[i]].v[2*(jj[i]-1)+s];r[s]=look(hs(g,P),0);}
 if(r[0]>=0&&r[1]>=0)CORE(2+E[r[0]].c+E[r[1]].c,show(r[0],t1);show(r[1],t2);snprintf(B_,STR,"(pairs %s %s %s)",srcs,t1,t2));}
/* ---- sources ---- */
typedef struct{char s[80];int c;Li v[NX];}So;static So SS[48];static int nS;
static int cmpS(const void*a,const void*b){return *(S*)a-*(S*)b;}
static void un(const char*op,const Li*a,Li*o,int*ok){*ok=1;o->n=0;int n=a->n;
 if(!strcmp(op,"tail")){for(int i=1;i<n;i++)o->v[o->n++]=a->v[i];}else if(!strcmp(op,"init")){for(int i=0;i+1<n;i++)o->v[o->n++]=a->v[i];}
 else if(!strcmp(op,"rev")){for(int i=n-1;i>=0;i--)o->v[o->n++]=a->v[i];}else if(!strcmp(op,"sort")){*o=*a;qsort(o->v,n,2,cmpS);}
 else if(!strcmp(op,"uniq")){for(int i=0;i<n;i++){int j=0;while(j<o->n&&o->v[j]!=a->v[i])j++;if(j==o->n)o->v[o->n++]=a->v[i];}}
 else if(!strcmp(op,"dedup")){for(int i=0;i<n;i++)if(!i||a->v[i]!=a->v[i-1])o->v[o->n++]=a->v[i];}
 else if(!strcmp(op,"runs")){for(int i=0;i<n;){int j=i;while(j<n&&a->v[j]==a->v[i])j++;o->v[o->n++]=j-i;i=j;}}
 else if(!strcmp(op,"digits")){for(int i=0;i<n;i++){int q=abs(a->v[i]);char b[8];sprintf(b,"%d",q);for(char*z=b;*z;z++){if(o->n>=ML){*ok=0;return;}o->v[o->n++]=*z-'0';}}}
 else if(!strcmp(op,"dup")||!strcmp(op,"mirror")){if(2*n>ML){*ok=0;return;}*o=*a;for(int i=0;i<n;i++)o->v[o->n++]=op[0]=='d'?a->v[i]:a->v[n-1-i];}}
static void addsrc(const char*op,int from){if(nS>=48)return;So*q=&SS[nS];int ok=1;for(int e=0;e<X&&ok;e++)un(op,&SS[from].v[e],&q->v[e],&ok);if(!ok)return;
 for(int k=0;k<nS;k++){int s=1;for(int e=0;e<X&&s;e++)s=q->v[e].n==SS[k].v[e].n&&!memcmp(q->v[e].v,SS[k].v[e].v,2*q->v[e].n);if(s)return;}
 snprintf(q->s,80,"(%s %s)",op,SS[from].s);q->c=SS[from].c+1;nS++;}
static void sources(void){static const char*U[]={"tail","init","rev","sort","uniq","dedup","runs","digits","dup","mirror"};nS=1;strcpy(SS[0].s,"in");SS[0].c=0;memcpy(SS[0].v,In,sizeof In);for(int i=0;i<10;i++)addsrc(U[i],0);int m=nS;for(int k=1;k<m;k++)for(int i=0;i<5;i++)addsrc(U[i],k);}
static void whole(void){ /* the source itself is the answer */
 for(int k=0;k<nS;k++)if(same(SS[k].v)&&SS[k].c+wc<best)offer(SS[k].c,SS[k].s);}
static void solve1(int depth,int nsrc,int cov){
 whole();
 for(int k=0;k<nsrc&&k<nS;k++){srcs=SS[k].s;srcc=SS[k].c;if(srcc+wc+1>=best||evals>budget)continue;context(SS[k].v,0,0);long sb_=budget,cap_=depth<=3?120000:depth==4?(k?350000:1500000):(k?1500000:6000000);if(evals+cap_<budget)budget=evals+cap_;grow(depth,depth>4?4:depth);budget=sb_;pairs();if(cov&&k<12){join();filt2();}if(cov&&k<6)cover(depth>3?700:300,depth>3?1200:500);}
 /* build: output length is a small scalar expression */
 static char lc[4][STR];int lcst[4],nl=0;Li keep[NX];memcpy(keep,T,sizeof T);srcs="in";srcc=0;
 {int sb=best;char sv[STR];strcpy(sv,bp);S want[NX];for(int e=0;e<X;e++)want[e]=T[e].n;context(In,0,1);len1=samelen=distinct=0;tot=-1;best=-9999;grow(3,3);best=sb;strcpy(bp,sv);uint64_t h=hs(want,X);for(int e=0;e<nE&&nl<1;e++)if(!E[e].b&&E[e].h==h){lc[nl][0]=0;show(e,lc[nl]);lcst[nl++]=E[e].c;}memcpy(T,keep,sizeof T);}
 for(int l=0;l<nl;l++){strcpy(lenx,lc[l]);srcs="in";srcc=lcst[l];if(srcc+wc+1>=best||evals>budget)continue;context(In,1,0);{long sb_=budget,cap_=depth<=3?120000:depth==4?800000:4000000;if(evals+cap_<budget)budget=evals+cap_;grow(depth,depth>4?4:depth);budget=sb_;}if(cov)join();if(cov)cover(depth>3?700:300,depth>3?1200:500);}
 build_mode=0;srcc=0;}
static void peel(int a,int b,const char*l,const char*r,int c,const Li*O,int depth,int nsrc,int cov){
 for(int e=0;e<X;e++){T[e].n=O[e].n-a-b;memcpy(T[e].v,O[e].v+a,2*T[e].n);}
 snprintf(pre,STR,"(cat (list%s) ",l);snprintf(post,STR," (list%s))",r);wc=c;solve1(depth,nsrc,cov);pre[0]=post[0]=0;wc=0;}
static int scal(int at,const Li*O,char*o){ /* cheapest scalar expression equal to element at (or -1: last) */
 S w[NX];for(int e=0;e<X;e++){if(!O[e].n)return 0;w[e]=O[e].v[at<0?O[e].n-1:at];}
 uint64_t h=hs(w,X);for(int e=0;e<nE;e++)if(!E[e].b&&E[e].h==h){strcpy(o," ");show(e,o);return E[e].c;}return 0;}
static void stage(int depth,int nsrc,int cov,const Li*O){
 memcpy(T,O,sizeof(Li)*NX);solve1(depth,nsrc,cov);
 int mn=99,a=0,b=0;for(int e=0;e<X;e++)if(O[e].n<mn)mn=O[e].n;
 while(a<mn){int s=1;for(int e=1;e<X&&s;e++)s=O[e].v[a]==O[0].v[a];if(!s)break;a++;}
 while(b<mn-a){int s=1;for(int e=1;e<X&&s;e++)s=O[e].v[O[e].n-1-b]==O[0].v[O[0].n-1-b];if(!s)break;b++;}
 if(a+b){char l[STR]="",r[STR]="",q[12];for(int i=0;i<a;i++){sprintf(q," %d",O[0].v[i]);app(l,q);}for(int i=b-1;i>=0;i--){sprintf(q," %d",O[0].v[O[0].n-1-i]);app(r,q);}
  int c=(a>0)+(b>0)+a+b;if(a==mn){int al=1;for(int e=0;e<X;e++)al&=O[e].n==a;if(al){char z[STR];snprintf(z,STR,"(list%s)",l);wc=0;pre[0]=post[0]=0;offer(c,z);return;}}
  peel(a,b,l,r,c,O,depth,nsrc,cov);}
 if(mn>0){char l[STR]="",r[STR]="";int sb=best;char sv[STR];strcpy(sv,bp);memcpy(T,O,sizeof(Li)*NX);srcs="in";srcc=0;context(In,0,1);len1=samelen=distinct=0;tot=-1;best=-9999;grow(3,3);best=sb;strcpy(bp,sv);
  int cl_=scal(0,O,l),cr=mn>1?scal(-1,O,r):0;
  if(cl_)peel(1,0,l,"",cl_+1,O,depth,nsrc,cov);if(cr)peel(0,1,"",r,cr+1,O,depth,nsrc,cov);if(cl_&&cr)peel(1,1,l,r,cl_+cr+2,O,depth,nsrc,cov);}
}

enum{K_INT=100,K_TERM,K_IN,K_LIST,K_CAT,K_IFL,K_IF,K_APP,K_UN,K_AGG,K_MAP,K_FILTER,K_SBY,K_SDESC,K_BEF,K_FROM,K_AFT,K_AFTL,K_PAIRS,K_REP,K_RNG,K_MAPIF,K_BUILD};
typedef struct{int k,v,n,c[26];}Nd;static Nd ND[60000];static int nnd;
static const char*TN[]={"x","j","n","fst","snd","lst","a1","a2","az","an","opp","cin","ones","tens","dsum","dprod","mx","mn","sum","uq","prv","nxt","cnt","sofar","cmax","cmin","csum","cprod","rank","pmax",0};
static const char*UNN[]={"tail","init","rev","sort","uniq","dedup","runs","digits","dup","mirror",0};static const char*AGN[]={"sum","prod","len","head","last","maxl","minl",0};
static const struct{const char*s;int k;}LOP[]={{"list",K_LIST},{"cat",K_CAT},{"ifl",K_IFL},{"if",K_IF},{"app",K_APP},{"map",K_MAP},{"filter",K_FILTER},{"sortby",K_SBY},{"sortdesc",K_SDESC},{"before",K_BEF},{"from",K_FROM},{"after",K_AFT},{"afterlast",K_AFTL},{"pairs",K_PAIRS},{"repeat",K_REP},{"ranges",K_RNG},{"mapif",K_MAPIF},{"build",K_BUILD}};
static int ix(const char**t,const char*s){for(int i=0;t[i];i++)if(!strcmp(t[i],s))return i;return -1;}
static int ps(const char**s,int num){while(**s==' ')++*s;char t[32];int n=0;if(nnd>59000)return -1;
 if(**s!='('){while(**s&&**s!=' '&&**s!=')'&&n<31)t[n++]=*(*s)++;t[n]=0;Nd*q=&ND[nnd];q->n=0;if(!strcmp(t,"in")){q->k=K_IN;return nnd++;}if((t[0]>='0'&&t[0]<='9')||t[0]=='-'){q->k=K_INT;q->v=atoi(t);return nnd++;}q->k=K_TERM;q->v=ix(TN,t);return q->v<0?-1:nnd++;}
 ++*s;while(**s!=' '&&**s!=')'&&**s&&n<31)t[n++]=*(*s)++;t[n]=0;int m=nnd++;Nd q={0};int k=-1;
 if(num){for(int i=1;i<NO;i++)if(!strcmp(ON[i],t))k=i;if(!strcmp(t,"if"))k=K_IF;}
 else{if((q.v=ix(UNN,t))>=0)k=K_UN;else if((q.v=ix(AGN,t))>=0)k=K_AGG;else for(unsigned i=0;i<sizeof LOP/sizeof*LOP;i++)if(!strcmp(LOP[i].s,t))k=LOP[i].k;}
 if(k<0)return -1;q.k=k;for(;;){while(**s==' ')++*s;if(**s==')'){++*s;break;}if(!**s||q.n>25)return -1;
  int cn=num||k==K_LIST||(k==K_IFL&&!q.n)||(k>=K_MAP&&q.n>0);int c=ps(s,cn);if(c<0)return -1;q.c[q.n++]=c;}
 ND[m]=q;return m;}
typedef struct{const Li*s,*i;int j;}Ev;static long work;
static int lt(const Li*l,int k){return k>=1&&k<=l->n?l->v[k-1]:0;}
static int nv(int e,const Ev*E_){const Nd*q=&ND[e];const Li*s=E_->s,*in=E_->i;int j=E_->j,n=s->n,x=lt(s,j),u=j<n?j:n;work++;
 if(q->k==K_INT)return q->v;
 if(q->k==K_TERM){long m=0;switch(q->v){case 0:return x;case 1:return j;case 2:return n;case 3:return lt(s,1);case 4:return lt(s,2);case 5:return lt(s,n);case 6:return lt(in,1);case 7:return lt(in,2);case 8:return lt(in,in->n);case 9:return in->n;
  case 10:return j>=1&&j<=n?s->v[n-j]:0;case 11:if(j<=n)for(int k=0;k<in->n;k++)m+=in->v[k]==x;return m;case 12:return abs(x)%10;case 13:return abs(x)/10%10;case 14:for(int a=abs(x);a;a/=10)m+=a%10;return m;case 15:{int a=abs(x);m=a?1:0;for(;a;a/=10)m*=a%10;return cl(m);}
  case 16:m=n?s->v[0]:0;for(int k=1;k<n;k++)if(s->v[k]>m)m=s->v[k];return m;case 17:m=n?s->v[0]:0;for(int k=1;k<n;k++)if(s->v[k]<m)m=s->v[k];return m;case 18:for(int k=0;k<n;k++)m+=s->v[k];return cl(m);
  case 19:for(int k=0;k<n;k++){int z=0;while(s->v[z]!=s->v[k])z++;m+=z==k;}return m;case 20:return lt(s,j-1);case 21:return lt(s,j+1);case 22:if(j<=n)for(int k=0;k<n;k++)m+=s->v[k]==x;return m;case 23:if(j<=n)for(int k=0;k<u;k++)m+=s->v[k]==x;return m;
  case 24:m=u?s->v[0]:0;for(int k=1;k<u;k++)if(s->v[k]>m)m=s->v[k];return m;case 25:m=u?s->v[0]:0;for(int k=1;k<u;k++)if(s->v[k]<m)m=s->v[k];return m;case 26:for(int k=0;k<u;k++)m+=s->v[k];return cl(m);case 27:m=1;for(int k=0;k<u;k++)m=cl(m*s->v[k]);return m;
  case 28:if(j<=n)for(int k=0;k<n;k++)m+=s->v[k]<x;return m;case 29:m=-30000;for(int k=0;k<j-1&&k<n;k++)if(s->v[k]>m)m=s->v[k];return m;}return 0;}
 if(q->k==K_IF)return nv(q->c[0],E_)?nv(q->c[1],E_):nv(q->c[2],E_);int a=nv(q->c[0],E_);if(q->k==NOT)return !a;if(q->k==NTH)return lt(s,a);int b=nv(q->c[1],E_);if(q->k==AND)return a&&b;if(q->k==OR)return a||b;return f2(q->k,a,b);}
static void un(const char*op,const Li*a,Li*o,int*ok);
static int lv(int e,const Li*in,Li*o){const Nd*q=&ND[e];Li s,t;work++;o->n=0;
#define PUT(z) do{if(o->n>=ML)return 0;o->v[o->n++]=z;}while(0)
 Ev g={in,in,0};
 switch(q->k){case K_IN:*o=*in;return 1;case K_LIST:for(int k=0;k<q->n;k++)PUT(nv(q->c[k],&g));return 1;case K_CAT:for(int k=0;k<q->n;k++){if(!lv(q->c[k],in,&t))return 0;for(int z=0;z<t.n;z++)PUT(t.v[z]);}return 1;
  case K_IFL:return lv(nv(q->c[0],&g)?q->c[1]:q->c[2],in,o);case K_APP:return lv(q->c[1],in,&t)&&lv(q->c[0],&t,o);}
 if(!lv(q->c[0],in,&s))return 0;int n=s.n,ok=1;
 if(q->k==K_UN){un(UNN[q->v],&s,o,&ok);return ok;}
 if(q->k==K_AGG){long m=0;switch(q->v){case 0:for(int k=0;k<n;k++)m+=s.v[k];break;case 1:m=1;for(int k=0;k<n;k++)m=cl(m*s.v[k]);break;case 2:m=n;break;case 3:if(!n)return 1;m=s.v[0];break;case 4:if(!n)return 1;m=s.v[n-1];break;default:m=n?s.v[0]:0;for(int k=1;k<n;k++)if(q->v==5?s.v[k]>m:s.v[k]<m)m=s.v[k];}PUT(cl(m));return 1;}
 Ev E_={&s,in,0};
 if(q->k==K_BUILD){int m=nv(q->c[1],&g);if(m>ML)return 0;for(int j=1;j<=m;j++){E_.j=j;PUT(nv(q->c[2],&E_));}return 1;}
 int a[ML],b[ML];for(int j=0;j<n;j++){E_.j=j+1;a[j]=nv(q->c[1],&E_);if(q->n>2)b[j]=nv(q->c[2],&E_);}
 int f=-1,l=-1;for(int j=0;j<n;j++)if(a[j]){if(f<0)f=j;l=j;}
 switch(q->k){case K_MAP:for(int j=0;j<n;j++)PUT(a[j]);break;case K_FILTER:for(int j=0;j<n;j++)if(a[j])PUT(s.v[j]);break;
  case K_SBY:case K_SDESC:{int id[ML];for(int i=0;i<n;i++){int k=i;while(k>0&&(q->k==K_SBY?a[id[k-1]]>a[i]:a[id[k-1]]<a[i])){id[k]=id[k-1];k--;}id[k]=i;}for(int i=0;i<n;i++)PUT(s.v[id[i]]);break;}
  case K_BEF:for(int j=0;j<(f<0?n:f);j++)PUT(s.v[j]);break;case K_FROM:for(int j=f<0?n:f;j<n;j++)PUT(s.v[j]);break;case K_AFT:for(int j=f<0?n:f+1;j<n;j++)PUT(s.v[j]);break;case K_AFTL:for(int j=l+1;j<n;j++)PUT(s.v[j]);break;
  case K_PAIRS:for(int j=0;j<n;j++){PUT(a[j]);PUT(b[j]);}break;case K_REP:for(int j=0;j<n;j++)for(int k=0;k<b[j];k++)PUT(a[j]);break;case K_RNG:for(int j=0;j<n;j++)for(int k=a[j];k<=b[j];k++)PUT(k);break;case K_MAPIF:for(int j=0;j<n;j++)if(a[j])PUT(b[j]);break;default:return 0;}
 return 1;}
#define MF 600
#define MB 5000
static char Fs[MF][STR/4];static int Fr[MF],Fc[MF],nF;typedef struct{Li v[NX];int c,p,f;uint64_t h;}Bn;static Bn*BN;static int nB;static int BH[1<<14];static double share=.5;static int nlight=40,nexp=0;
static void bstr(int b,char*o){if(BN[b].p<0){app(o,"in");return;}app(o,"(app ");app(o,Fs[BN[b].f]);app(o," ");bstr(BN[b].p,o);app(o,")");}
static void chain(const Li*O,long lim){if(!nF)return;long e0=evals;memset(BH,255,sizeof BH);nB=1;memcpy(BN[0].v,In,sizeof In);BN[0].c=0;BN[0].p=-1;
 int full=0;for(int c=1;c<=60&&!full;c++){int N=nB;for(int f=0;f<nF&&!full;f++){if(Fc[f]>c)continue;for(int b=0;b<N;b++){if(BN[b].c+Fc[f]!=c)continue;if(evals-e0>lim||nB>=MB)return;
   Bn*q=&BN[nB];work=0;int ok=1,eq=1;uint64_t h=7;for(int e=0;e<X;e++){if(!lv(Fr[f],&BN[b].v[e],&q->v[e])){ok=0;break;}h=(h^hs(q->v[e].v,q->v[e].n)^(q->v[e].n*0x9E3779B97F4A7C15ULL))*0xFF51AFD7ED558CCDULL;h^=h>>31;eq&=q->v[e].n==O[e].n&&!memcmp(q->v[e].v,O[e].v,2*O[e].n);}evals+=1+work/32;if(!ok)continue;
   uint32_t i=h&16383;int d=0;while(BH[i]>=0){if(BN[BH[i]].h==h){d=1;break;}i=(i+1)&16383;}if(d)continue;q->c=c;q->p=b;q->f=f;q->h=h;BH[i]=nB++;
   if(eq){char z[STR]="";bstr(nB-1,z);if(strlen(z)<STR-2){pre[0]=post[0]=0;wc=0;offer(c,z);return;}}}}}}
static void solve1(int depth,int nsrc,int cov);
/* quick look from each of the cheapest lists the chains reached */
static long total_budget_(void);static void join(void);
static void light(const Li*O){static char z[STR];memcpy(T,O,sizeof(Li)*NX);for(int b=1;b<nB&&b<=nlight&&best==9999&&evals<budget;b++){z[0]=0;bstr(b,z);if(strlen(z)>STR/2)continue;srcs=z;srcc=BN[b].c;wc=0;pre[0]=post[0]=0;context(BN[b].v,0,0);grow(2,2);}}
static void explore(const Li*O){static char z[STR];memcpy(T,O,sizeof(Li)*NX);for(int b=1;b<nB&&b<=nexp&&best==9999&&evals<total_budget_();b++){z[0]=0;bstr(b,z);if(strlen(z)>STR/2)continue;srcs=z;srcc=BN[b].c;wc=0;pre[0]=post[0]=0;context(BN[b].v,0,0);if(best<9999)break;grow(3,3);if(best==9999)join();}}
static long total_budget=400000;static long total_budget_(void){return total_budget;}static long stage_budget[4]={400000,3000000,12000000,40000000};
static void solve_task(int nst){
 static Li O[NX];memcpy(O,Tg,sizeof Tg);best=9999;bp[0]=0;evals=0;pre[0]=post[0]=0;wc=0;
 nm=0;for(int i=0;i<O[0].n;i++){int v=O[0].v[i],all=1;for(int e=1;e<X&&all;e++){int f=0;for(int k=0;k<O[e].n;k++)f|=O[e].v[k]==v;all=f;}if(all&&(v>10||v<0)&&nm<20){int d=0;for(int k=0;k<nm;k++)d|=mined[k]==v;if(!d)mined[nm++]=v;}}
 {int sm=1,sd=1,a=0,b=0,f=0;for(int e=0;e<X&&(sm||sd);e++){if(In[e].n!=O[e].n){sm=sd=0;break;}for(int i=0;i<O[e].n;i++){int p=O[e].v[i]+In[e].v[i],q=O[e].v[i]-In[e].v[i];if(!f){a=p;b=q;f=1;}sm&=a==p;sd&=b==q;}}
  if(f&&sm&&nm<40)mined[nm++]=a;if(f&&sd&&nm<40)mined[nm++]=abs(b);} /* a fixed sum or difference, e.g. 99 - x */
 sources();
 if(nF){budget=total_budget;chain(O,(long)(share*total_budget));if(best==9999)light(O);if(best==9999&&nexp)explore(O);}
 for(int s=0;s<nst&&best==9999;s++){{long l_=total_budget-evals;if(l_<=0)break;budget=evals+(stage_budget[s]<l_?stage_budget[s]:l_);}static const int D[4]={3,4,5,5},N[4]={48,24,16,48};stage(D[s],N[s],s>0,O);
  if(best==9999&&!noc&&s>0&&X>=6){ /* example-level if: split the examples by a scalar test and solve both sides */
   srcs="in";srcc=0;memcpy(T,O,sizeof O);context(In,0,1);len1=samelen=distinct=0;tot=-1;best=-9999;grow(3,3);best=9999;
   static uint32_t mk[60];static char mp[60][200];int mc[60],n=0;for(int e=0;e<nE&&n<60;e++)if(E[e].b){uint32_t m=0;S*v=VAL(e);for(int k=0;k<X;k++)m|=(uint32_t)!!v[k]<<k;int z=__builtin_popcount(m);if(z<3||X-z<3)continue;int d=0;for(int k=0;k<n;k++)d|=mk[k]==m||mk[k]==(((1u<<X)-1)&~m);if(d)continue;mk[n]=m;mc[n]=E[e].c;char t[STR]="";show(e,t);if(strlen(t)>190)continue;strcpy(mp[n++],t);}
   static Li I0[NX],O0[NX];memcpy(I0,In,sizeof In);memcpy(O0,O,sizeof O);int X0=X;int bb=9999;static char win[STR],pa[STR];long room=budget;
   for(int k=0;k<n;k++){int cc[2];int ok=1;for(int s2=0;s2<2&&ok;s2++){X=0;for(int e=0;e<X0;e++)if(((mk[k]>>e)&1)!=(unsigned)s2){In[X]=I0[e];O[X]=O0[e];X++;}best=9999;sources();{long l_=total_budget-evals;if(l_<=0){ok=0;break;}budget=evals+(stage_budget[0]<l_?stage_budget[0]:l_);}stage(3,11,0,O);ok=best<9999;cc[s2]=best;if(!s2)strcpy(pa,bp);}
    if(ok&&cc[0]+cc[1]+mc[k]+1<bb){bb=cc[0]+cc[1]+mc[k]+1;if(snprintf(win,STR,"(ifl %s %s %s)",mp[k],pa,bp)>=STR-1)bb=9999;}}
   (void)room;X=X0;memcpy(In,I0,sizeof In);memcpy(O,O0,sizeof O);sources();best=bb;strcpy(bp,bb<9999?win:"");}}
}
int main(int c,char**v){int nst=c>1?atoi(v[1]):3;if(c>2)total_budget=atol(v[2]);if(c>4)share=atof(v[4]);if(c>5)nlight=atoi(v[5]);if(c>6)nexp=atoi(v[6]);FILE*gf=c>7?fopen(v[7],"rb"):0;BN=malloc(sizeof(Bn)*(MB+1));if(c>3){FILE*f=fopen(v[3],"r");char q[STR];while(f&&fgets(q,STR,f)){int k;q[strcspn(q,"\n")]=0;int co;char kd;if(sscanf(q,"%c %d %n",&kd,&co,&k)<2||strlen(q+k)>=STR/4)continue;if(kd=='F'){if(nF<MF){const char*z=q+k;int m=ps(&z,0);if(m>=0){strcpy(Fs[nF],q+k);Fr[nF]=m;Fc[nF++]=co;}else fprintf(stderr,"bad %s\n",q);}continue;}if(nlib>=ML_)continue;libc_[nlib]=co;strcpy(lib[nlib++],q+k);}if(f)fclose(f);}A=malloc(sizeof(S)*(size_t)ARENA);static char ln[1<<16];
 while(fgets(ln,sizeof ln,stdin)){char id[64];int o=0,k;if(sscanf(ln,"%63s %d%n",id,&X,&o)<2||X>NX)continue;char*p=ln+o;int q=-1;memset(In,0,sizeof In);memset(Tg,0,sizeof Tg);
  while(*p){while(*p==' ')p++;if(*p=='|'){q++;p++;continue;}if(*p=='\n'||!*p)break;int z;if(sscanf(p,"%d%n",&z,&k)<1)break;p+=k;Li*l=q%2?&Tg[q/2]:&In[q/2];if(l->n<ML)l->v[l->n++]=z;}
  if(gf&&nF){static short row[MF];if(fread(row,2,nF,gf)!=(size_t)nF)return 3;for(int i=0;i<nF;i++)Fc[i]=row[i];}solve_task(nst);printf("%s\t%d\t%ld\t%s\n",id,best<9999?best:-1,evals,bp);fflush(stdout);}
 return 0;}
