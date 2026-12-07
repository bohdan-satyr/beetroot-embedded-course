#include "Report.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

void formatStatus(char* buf, size_t size, const DateTime& dt, const EnvData& env)
{
    int n = snprintf(buf, size, "%02u:%02u:%02u %s %02u.%02u.%04u", dt.hour, dt.minute, dt.second, dt.weekdayName(), dt.day, dt.month, dt.year);
    if (n < 0 || (size_t)n >= size) {
        return;
    }

    if (env.valid) {
        const int t10 = (int)lroundf(env.temperature * 10.0f);
        n += snprintf(buf + n, size - n, " | T=%s%d.%d C", t10 < 0 ? "-" : "", abs(t10) / 10, abs(t10) % 10);
        if (env.hasHumidity) {
            n += snprintf(buf + n, size - n, " | H=%d %%", (int)lroundf(env.humidity));
        }
        else {
            n += snprintf(buf + n, size - n, " | H=--");
        }
        snprintf(buf + n, size - n, " | P=%d hPa", (int)lroundf(env.pressure));
    }
    else {
        snprintf(buf + n, size - n, " | T=-- | H=-- | P=--");
    }
}