// FatFs with the memory it needs and no more. Its structures end in a buffer of 4 KB for disks with sectors that large. A memory
// card has sectors of 512 bytes, so the rest is never touched. Opening a file took 9 KB before, which was the lowest point of the
// whole program, and takes 1.2 KB like this. FatFs must not be asked for anything through these with other sectors: see mounts().
#pragma once
#include <diskio.h>
#include <ff.h>

#include <cstddef>
#include <cstdlib>
#include <memory>

namespace fat {
constexpr size_t kSector = 512;
struct Free { void operator()(void* p) const { free(p); } };
using Disk = std::unique_ptr<FATFS, Free>;
using File = std::unique_ptr<FIL, Free>;
static_assert(offsetof(FATFS, win) + sizeof(FATFS::win) + alignof(FATFS) >= sizeof(FATFS) && offsetof(FIL, buf) + sizeof(FIL::buf) + alignof(FIL) >= sizeof(FIL), "the buffers have to come last");
inline Disk disk() { return Disk(static_cast<FATFS*>(calloc(1, offsetof(FATFS, win) + kSector))); }
inline File file() { return File(static_cast<FIL*>(calloc(1, offsetof(FIL, buf) + kSector))); }
inline bool mounts(unsigned char drive) { WORD size = 0; return disk_ioctl(drive, GET_SECTOR_SIZE, &size) == RES_OK && size == kSector; }
}
