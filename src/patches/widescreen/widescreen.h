#ifndef PUNISHER_WIDESCREEN_H
#define PUNISHER_WIDESCREEN_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* ON is the game's own 16:9; 21_9 (64:27) and 32_9 are ultrawide (issue #3). */
enum { PUNISHER_WIDESCREEN_OFF = 0, PUNISHER_WIDESCREEN_ON = 1, PUNISHER_WIDESCREEN_21_9 = 2,
       PUNISHER_WIDESCREEN_32_9 = 3, PUNISHER_WIDESCREEN_MODES = 4, PUNISHER_WIDESCREEN_INVALID = -1 };
/* Parse PUNISHER_WIDESCREEN: unset/""/"0" off, "1" or "16:9", "21:9", "32:9";
 * anything else invalid. */
int punisher_widescreen_mode(const char *value);
/* Write the mode's projection value when the float holds the game's 4:3
 * result or a value of this hook for the current size (OFF puts 4:3 back).
 * Returns 1 when it wrote. */
int punisher_widescreen_apply(uint8_t *guest_base, int mode);
/* Environment-selected apply; -1 for an invalid setting. Cheap when off. */
int punisher_widescreen_tick(uint8_t *guest_base);
/* Live change (F1 / Recomp Options): a mode, overriding PUNISHER_WIDESCREEN
 * from now on. get returns the mode in force (0 = 4:3). */
void punisher_widescreen_set(int mode);
int punisher_widescreen_get(void);
/* RECOMP_DISPLAY_ASPECT for a mode: "16:9", "64:27", "32:9"; "" for 4:3. */
const char *punisher_widescreen_display_aspect(int mode);
#ifdef __cplusplus
}
#endif
#endif
