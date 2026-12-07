#pragma once
#define _APPLICATION_H_
#include "host_state.h"
#include "model_path.h"
class AudioService {
public:
    void SetModelsList(srmodel_list_t*) {}
};
class Application {
public:
    static Application& GetInstance() { static Application app; return app; }
    AudioService& GetAudioService() { return audio_; }
private:
    AudioService audio_;
};
