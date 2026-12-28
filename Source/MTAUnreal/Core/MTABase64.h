#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace mta
{
std::string Base64Encode(const std::vector<uint8_t>& Bytes);
bool Base64Decode(const std::string& Text, std::vector<uint8_t>& OutBytes);
}
