#pragma once
/* RC1 56-slot to RC2 50-slot mapping. 255 means removed or invalid. */
static const unsigned char rc2_legacy_map[56] = {
    0,1,2,3,4,255,5,6,7,255,8,9,10,11,255,12,13,14,15,16,17,18,20,21,22,23,255,24,255,25,26,27,28,29,255,30,31,255,34,35,36,37,38,39,42,43,44,45,46,47,255,255,255,255,48,49
};
static inline unsigned rc2_legacy_slot(unsigned slot, unsigned cube_count) {
    if (slot < 56u) return rc2_legacy_map[slot];
    if (slot < 80u && slot-56u < cube_count) return 50u+slot-56u;
    return 255u;
}
