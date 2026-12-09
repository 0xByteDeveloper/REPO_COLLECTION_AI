// vmd — report.h
// Tarama raporunun insan-okur (konsol) ve makine-okur (JSON) çıktısı.
#pragma once

#include "types.h"
#include <string>

namespace vmd {

std::string format_console(const ScanReport& r);
std::string format_json(const ScanReport& r);

} // namespace vmd
