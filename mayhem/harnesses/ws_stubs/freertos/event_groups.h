#pragma once
// Single-threaded event group: a wait returns whatever bits are already set (the harness
// delivers the server's frames synchronously before the protocol waits).
#include "FreeRTOS.h"
struct HostEventGroup { EventBits_t bits = 0; };
typedef HostEventGroup* EventGroupHandle_t;
inline EventGroupHandle_t xEventGroupCreate() { return new HostEventGroup(); }
inline void vEventGroupDelete(EventGroupHandle_t g) { delete g; }
inline EventBits_t xEventGroupSetBits(EventGroupHandle_t g, EventBits_t b) { return g->bits |= b; }
inline EventBits_t xEventGroupClearBits(EventGroupHandle_t g, EventBits_t b) { EventBits_t o = g->bits; g->bits &= ~b; return o; }
inline EventBits_t xEventGroupWaitBits(EventGroupHandle_t g, EventBits_t b, BaseType_t clear, BaseType_t, TickType_t) {
    EventBits_t o = g->bits;
    if (clear && (o & b)) g->bits &= ~b;
    return o;
}
