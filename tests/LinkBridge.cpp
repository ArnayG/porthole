#include "LinkBridge.h"
#include "link.hpp"
static board::AudioLink receiver;
static int16_t samples[board::AudioLink::tickSamples];
void reset_receiver(){receiver.reset();receiver.render(samples,false);}
int receive_write(const uint8_t *data, int length){return receiver.write(data,unsigned(length));}
void read_status(uint8_t *data){receiver.status(data);}
unsigned play_tick(){return receiver.render(samples,true);}
