#pragma once
#include "ccfile.h"
#include "sha.h"
#include <cstring>

// The German 6.05 pack has an unsigned English name overlay. Applying it
// as a second set of gameplay rules also stalls scenario initialization.
// Identify only that file, leaving custom language rules and saves intact.
inline bool Use_Language_Rules(CCFileClass & file)
{
    if (!file.Is_Available()) return false;
    if (file.Size() != 13061 || !file.Open(FileClass::READ)) return true;
    unsigned char data[13061];
    int size = file.Read(data, sizeof(data));
    file.Close();
    if (size != sizeof(data)) return true;
    SHAEngine hash;
    hash.Hash(data, size);
    unsigned char digest[20];
    hash.Result(digest);
    static constexpr unsigned char overlay[] = {
        0x9c,0x64,0xa8,0x58,0x55,0x8d,0x13,0x37,0xd5,0x39,
        0xe9,0x89,0x23,0x0c,0xe2,0xea,0x4d,0x09,0xcb,0xda
    };
    return std::memcmp(digest, overlay, sizeof(overlay)) != 0;
}
