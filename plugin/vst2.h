/* Minimal VST 2.x ABI declarations. No Steinberg SDK required. */
#ifndef RN_VST2_H
#define RN_VST2_H
#include <stdint.h>
typedef struct Effect Effect;
typedef intptr_t (*Host)(Effect *, int32_t, int32_t, intptr_t, void *, float);
struct Effect {
 int32_t magic;
 intptr_t (*dispatch)(Effect *, int32_t, int32_t, intptr_t, void *, float);
 void (*process)(Effect *, float **, float **, int32_t);
 void (*set)(Effect *, int32_t, float);
 float (*get)(Effect *, int32_t);
 int32_t programs, parameters, inputs, outputs, flags;
 intptr_t reserved1, reserved2;
 int32_t delay, quality1, quality2;
 float ratio;
 void *object, *user;
 int32_t id, version;
 void (*replacing)(Effect *, float **, float **, int32_t);
 void (*double_replacing)(Effect *, double **, double **, int32_t);
 char future[56];
};
#endif
