/* RNNoise mono VST2 adapter. See LICENSE and docs/EQUALIZER_APO.md. */
#include "vst2.h"
#include "rnnoise.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>
#ifdef _WIN32
#include <windows.h>
#define EXPORT __declspec(dllexport)
#else
#define EXPORT __attribute__((visibility("default")))
#endif
extern const unsigned char rn_model[];
extern const unsigned int rn_model_len;
enum { FRAME = 480 };
typedef struct {
 Effect e;
 RNNModel *model;
 DenoiseState *state;
 float in[FRAME], out[FRAME];
 int pos;
 int active;
 float rate;
#ifdef _WIN32
 HWND panel;
#endif
} Plugin;
static void process(Effect *e, float **in, float **out, int32_t n) {
 Plugin *p = (Plugin *)e->object;
 int32_t i;
 if (!in || !out || !in[0] || !out[0] || n <= 0) return;
 if (!p->active || p->rate != 48000.f || !p->state) {
   if (in[0] != out[0]) memmove(out[0], in[0], (size_t)n * sizeof(float));
   return;
 }
 for (i=0;i<n;i++) {
   float x = in[0][i];
   /* Non-finite input would poison recurrent state indefinitely. */
   if (!isfinite(x)) x = 0.f;
   if (x > 1.f) x = 1.f;
   if (x < -1.f) x = -1.f;
   p->in[p->pos] = x * 32768.f;
   out[0][i] = p->out[p->pos];
   if (++p->pos == FRAME) {
     int j;
     rnnoise_process_frame(p->state, p->out, p->in);
     for (j=0;j<FRAME;j++) {
       float y = p->out[j] / 32768.f;
       p->out[j] = isfinite(y) ? y : 0.f;
     }
     p->pos = 0;
   }
 }
}
static void set_param(Effect *e, int32_t i, float v) { (void)e;(void)i;(void)v; }
static float get_param(Effect *e, int32_t i) { (void)e;(void)i;return 0; }
static intptr_t dispatch(Effect *e, int32_t op, int32_t index, intptr_t value, void *ptr, float opt) {
 Plugin *p = (Plugin *)e->object;
 (void)index;
 switch(op) {
 case 0: return 1;
 case 1:
#ifdef _WIN32
   if (p->panel) DestroyWindow(p->panel);
#endif
   rnnoise_destroy(p->state); rnnoise_model_free(p->model); free(p); return 1;
 case 10: p->rate = opt; e->delay = opt == 48000.f ? 1440 : 0; return 1;
 case 11: return 1;
 case 12:
   p->active = 0; p->pos = 0; memset(p->in,0,sizeof(p->in)); memset(p->out,0,sizeof(p->out));
   if (value && p->state && rnnoise_init(p->state,p->model) == 0) p->active = 1;
   return 1;
 case 13: { static short rect[4] = {0,0,70,360}; if (ptr) *(void **)ptr = rect; return 1; }
 case 14:
#ifdef _WIN32
   if (ptr && !p->panel) p->panel = CreateWindowExA(0,"STATIC", "RNNoise active at 48 kHz. Other rates: bypass.", WS_CHILD|WS_VISIBLE|SS_CENTER, 0, 20, 360, 40, (HWND)ptr, NULL, NULL, NULL);
#endif
   return 1;
 case 15:
#ifdef _WIN32
   if (p->panel) { DestroyWindow(p->panel); p->panel = NULL; }
#endif
   return 1;
 case 19: return 1;
 case 35: return 8;
 case 45: if (ptr) strcpy((char*)ptr,"RNNoise APO"); return 1;
 case 47: if (ptr) strcpy((char*)ptr,"RNNoise"); return 1;
 case 48: if (ptr) strcpy((char*)ptr,"RNNoise APO"); return 1;
 case 49: return 1000;
 case 58: return 2400;
 case 71: case 72: return 1;
 default: return 0;
 }
}
EXPORT Effect *VSTPluginMain(Host host) {
 Plugin *p;
 if (!host || !host(NULL,1,0,0,NULL,0)) return NULL;
 p = (Plugin *)calloc(1,sizeof(*p)); if (!p) return NULL;
 p->model = rnnoise_model_from_buffer(rn_model,(int)rn_model_len);
 if (!p->model) { free(p); return NULL; }
 p->state = rnnoise_create(p->model);
 if (!p->state) { rnnoise_model_free(p->model); free(p); return NULL; }
 p->rate = 48000.f;
 p->e.magic = 0x56737450; p->e.dispatch = dispatch; p->e.process = process;
 p->e.set = set_param; p->e.get = get_param; p->e.programs = 1;
 p->e.inputs = 1; p->e.outputs = 1; p->e.flags = 1 | (1<<4);
 p->e.delay = 1440; p->e.ratio = 1.f; p->e.object = p;
 p->e.id = 0x524e4170; p->e.version = 1000; p->e.replacing = process;
 return &p->e;
}
