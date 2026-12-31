#pragma once
#include "SPI.h"
uint8_t sdcard_init(uint8_t,SPIClass*,int);uint8_t sdcard_uninit(uint8_t);uint8_t sdcard_unmount(uint8_t);
