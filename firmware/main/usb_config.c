// Use the component's UAC2 speaker layout with the board's USB power budget.
// LCDwiki quotes 198 mA for the display and 401 mA for the display,
// speaker and battery charging together. The component declares 100 mA.
#include "tusb.h"
#include "uac_descriptors.h"

enum { config_length = TUD_CONFIG_DESC_LEN + TUD_AUDIO_DEVICE_DESC_LEN };
static const uint8_t speaker_config[] = {
    TUD_CONFIG_DESCRIPTOR(1, ITF_NUM_TOTAL, 0, config_length, 0, 500),
    TUD_AUDIO_DESCRIPTOR(ITF_NUM_AUDIO_CONTROL, 4, 0x01, 0x82, 0x81)
};
_Static_assert(sizeof speaker_config == config_length, "UAC2 descriptor length");
_Static_assert(CFG_TUD_AUDIO == 1 && SPEAK_CHANNEL_NUM == 2 && MIC_CHANNEL_NUM == 0,
               "Expected stereo speaker without a mic interface");

// ESP-IDF links this callback in place of the component's power declaration.
// The stock device, strings, class handlers and endpoint numbers stay intact.
uint8_t const *__wrap_tud_descriptor_configuration_cb(uint8_t index) {
    return index == 0 ? speaker_config : NULL;
}
