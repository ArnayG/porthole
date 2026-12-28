#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
// No BLE mocks here. Give the Apple transfer logic the actual device queue.
void reset_receiver(void);
int receive_write(const uint8_t *data, int length);
void read_status(uint8_t *data);
unsigned play_tick(void);
#ifdef __cplusplus
}
#endif
