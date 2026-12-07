#pragma once
#include "host_state.h"
struct srmodel_list_t {};
// esp-sr's model loader is a binary-only Espressif library; not part of this target.
inline srmodel_list_t* srmodel_load(uint8_t*) { static srmodel_list_t models; return &models; }
inline void esp_srmodel_deinit(srmodel_list_t*) {}
