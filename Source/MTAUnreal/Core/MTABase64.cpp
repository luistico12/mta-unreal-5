#include "MTABase64.h"

namespace mta
{
namespace
{
constexpr char Alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

int DecodeChar(char C)
{
    if (C >= 'A' && C <= 'Z') return C - 'A';
    if (C >= 'a' && C <= 'z') return C - 'a' + 26;
    if (C >= '0' && C <= '9') return C - '0' + 52;
    if (C == '+') return 62;
    if (C == '/') return 63;
    return -1;
}
}

std::string Base64Encode(const std::vector<uint8_t>& Bytes)
{
    std::string Out;
    Out.reserve(((Bytes.size() + 2) / 3) * 4);
    size_t I = 0;
    while (I + 3 <= Bytes.size())
    {
        const uint32_t N = (uint32_t(Bytes[I]) << 16) | (uint32_t(Bytes[I + 1]) << 8) | uint32_t(Bytes[I + 2]);
        Out.push_back(Alphabet[(N >> 18) & 63]);
        Out.push_back(Alphabet[(N >> 12) & 63]);
        Out.push_back(Alphabet[(N >> 6) & 63]);
        Out.push_back(Alphabet[N & 63]);
        I += 3;
    }
    const size_t Remaining = Bytes.size() - I;
    if (Remaining == 1)
    {
        const uint32_t N = uint32_t(Bytes[I]) << 16;
        Out.push_back(Alphabet[(N >> 18) & 63]);
        Out.push_back(Alphabet[(N >> 12) & 63]);
        Out.push_back('=');
        Out.push_back('=');
    }
    else if (Remaining == 2)
    {
        const uint32_t N = (uint32_t(Bytes[I]) << 16) | (uint32_t(Bytes[I + 1]) << 8);
        Out.push_back(Alphabet[(N >> 18) & 63]);
        Out.push_back(Alphabet[(N >> 12) & 63]);
        Out.push_back(Alphabet[(N >> 6) & 63]);
        Out.push_back('=');
    }
    return Out;
}

bool Base64Decode(const std::string& Text, std::vector<uint8_t>& OutBytes)
{
    OutBytes.clear();
    if (Text.size() % 4 != 0)
    {
        return false;
    }
    OutBytes.reserve((Text.size() / 4) * 3);
    for (size_t I = 0; I < Text.size(); I += 4)
    {
        const char C0 = Text[I];
        const char C1 = Text[I + 1];
        const char C2 = Text[I + 2];
        const char C3 = Text[I + 3];
        const int V0 = DecodeChar(C0);
        const int V1 = DecodeChar(C1);
        if (V0 < 0 || V1 < 0)
        {
            return false;
        }
        const bool bPad2 = C2 == '=';
        const bool bPad3 = C3 == '=';
        if (bPad2 && !bPad3)
        {
            return false;
        }
        if ((bPad2 || bPad3) && I + 4 != Text.size())
        {
            return false;
        }
        const int V2 = bPad2 ? 0 : DecodeChar(C2);
        const int V3 = bPad3 ? 0 : DecodeChar(C3);
        if (V2 < 0 || V3 < 0)
        {
            return false;
        }
        const uint32_t N = (uint32_t(V0) << 18) | (uint32_t(V1) << 12) | (uint32_t(V2) << 6) | uint32_t(V3);
        OutBytes.push_back(uint8_t((N >> 16) & 0xFF));
        if (!bPad2)
        {
            OutBytes.push_back(uint8_t((N >> 8) & 0xFF));
        }
        if (!bPad3)
        {
            OutBytes.push_back(uint8_t(N & 0xFF));
        }
    }
    return true;
}
}
