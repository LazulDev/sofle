#include <stddef.h>
#include <stdint.h>

/*
 * ZMK maps the battery voltage to a percentage with a straight line from 3450 to 4200 mV. A LiPo
 * cell instead spends most of its charge between 3700 and 3900 mV, so interpolate over a typical
 * single-cell discharge table: https://hobbygraderc.com/lipo-voltage-chart/
 *
 * CMakeLists.txt links this in place of ZMK's lithium_ion_mv_to_pct() with --wrap. If a ZMK update
 * renames that function, the linker silently goes back to using ZMK's own estimate.
 */
static const struct {
    int16_t mv;
    uint8_t pct;
} curve[] = {
    {4200, 100}, {4150, 95}, {4110, 90}, {4080, 85}, {4020, 80}, {3980, 75}, {3950, 70},
    {3910, 65},  {3870, 60}, {3850, 55}, {3840, 50}, {3820, 45}, {3800, 40}, {3790, 35},
    {3770, 30},  {3750, 25}, {3730, 20}, {3710, 15}, {3690, 10}, {3610, 5},  {3270, 0},
};

uint8_t __wrap_lithium_ion_mv_to_pct(int16_t bat_mv) {
    if (bat_mv >= curve[0].mv) {
        return curve[0].pct;
    }

    for (size_t i = 1; i < sizeof(curve) / sizeof(curve[0]); i++) {
        if (bat_mv >= curve[i].mv) {
            int span_mv = curve[i - 1].mv - curve[i].mv;
            int span_pct = curve[i - 1].pct - curve[i].pct;

            return curve[i].pct + (bat_mv - curve[i].mv) * span_pct / span_mv;
        }
    }

    return 0;
}
