#include <assert.h>
#include "ihslib/measure.h"

int main(void) {
    IHS_Measure m = {0};
    assert(IHS_Quantile(&m, 95) == 0);
    for (unsigned i = 0; i < 100; ++i)
        IHS_Sample(&m, i < 50 ? 0 : i < 95 ? 8 : i < 99 ? 100 : 214);
    assert(IHS_Quantile(&m, 50) == 0);
    assert(IHS_Quantile(&m, 95) == 9);
    assert(IHS_Quantile(&m, 99) == 111);
    assert(m.peak == 214);
    IHS_Sample(&m, UINT64_MAX);
    assert(IHS_Quantile(&m, 100) == UINT32_MAX);
    return 0;
}
