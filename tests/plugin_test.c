#include "vst2.h"
#include "rnnoise.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
extern Effect *VSTPluginMain(Host);
extern const unsigned char rn_model[];
extern const unsigned int rn_model_len;
static intptr_t host(Effect *e,int32_t op,int32_t i,intptr_t v,void *p,float f) { (void)e;(void)i;(void)v;(void)p;(void)f; return op==1 ? 2400 : 0; }
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x); exit(1); } } while(0)
#define N 4800
int main(void) {
 float x[N], a[N], b[N], reference[N], fi[480], fo[480]; int i,j,off;
 Effect *e=VSTPluginMain(host); RNNModel *m=rnnoise_model_from_buffer(rn_model,(int)rn_model_len); DenoiseState *s=rnnoise_create(m);
 CHECK(e && s && e->magic == 0x56737450 && e->inputs == 1 && e->outputs == 1 && e->delay == 1440);
 e->user=(void*)0x1234; e->dispatch(e,0,0,0,0,0); e->dispatch(e,10,0,0,0,48000); e->dispatch(e,12,0,1,0,0);
 for (i=0;i<N;i++) x[i]=0.2f*sinf(i*0.075f)+0.03f*cosf(i*0.231f);
 { float *in[]={x},*out[]={a}; e->replacing(e,in,out,N); }
 memset(reference,0,sizeof(reference));
 for(i=0;i<N/480-1;i++) { for(j=0;j<480;j++) fi[j]=x[i*480+j]*32768.f; rnnoise_process_frame(s,fo,fi); for(j=0;j<480;j++) reference[(i+1)*480+j]=fo[j]/32768.f; }
 for(i=0;i<N;i++) CHECK(isfinite(a[i]) && fabsf(a[i]-reference[i])<1e-6f);
 e->dispatch(e,12,0,0,0,0); e->dispatch(e,12,0,1,0,0);
 for(off=0;off<N;) { int count=(off*17+37)%613+1; if(count>N-off)count=N-off; float *in[]={x+off},*out[]={b+off}; e->replacing(e,in,out,count); off+=count; }
 for(i=0;i<N;i++) CHECK(a[i]==b[i]);
 e->dispatch(e,10,0,0,0,44100); CHECK(e->delay==0); {float *in[]={x},*out[]={b}; e->replacing(e,in,out,N);} CHECK(!memcmp(x,b,sizeof(x)));
 e->dispatch(e,10,0,0,0,48000); e->dispatch(e,12,0,1,0,0); x[0]=NAN; x[1]=INFINITY; {float *in[]={x},*out[]={b}; e->replacing(e,in,out,N);} for(i=0;i<N;i++) CHECK(isfinite(b[i]));
 e->dispatch(e,1,0,0,0,0); rnnoise_destroy(s); rnnoise_model_free(m); puts("plugin tests passed"); return 0;
}
