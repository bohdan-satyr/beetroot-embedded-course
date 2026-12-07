#pragma once
#include <stddef.h>
#include "DateTime.h"
#include "EnvData.h"

// Формує рядок виду: 15:33:59 Sat 14.02.2026 | T=23.4 C | H=45 % | P=1013 hPa
void formatStatus(char* buf, size_t size, const DateTime& dt, const EnvData& env);