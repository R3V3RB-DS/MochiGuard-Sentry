// The product's name, everywhere a person can read it. Change it here only, then run tools/embed_web.py.
// It was called MoonCake up to version 12. These keep that name on purpose, or an update would lose settings or be refused:
// kSpace in settings.cpp (where everything is saved), kFirmwareStamp in firmware_file.cpp and kBefore in card.cpp.
#pragma once
#include "animal.h"
#define PRODUCT_NAME "MochiGuard"
#define PRODUCT_FILE "mochiguard"            // for file names: small letters, no spaces
#define PRODUCT_SETUP_PASSWORD "mochiguard"  // of the first hotspot: 8 letters or more
