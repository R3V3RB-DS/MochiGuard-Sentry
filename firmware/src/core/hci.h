// Talks to the Bluetooth chip in its own language (HCI). MochiGuard only listens,
// so it skips the usual Bluetooth software, which needs more memory than the
// ESP32 has left once WiFi is running.
#pragma once
#include "types.h"

namespace mc {

struct HciCommand { uint8_t bytes[40]; uint8_t len; };

HciCommand hciReset();
HciCommand hciEventMask();
HciCommand hciInquiryWithNames();                       // ask for names along with inquiry answers
HciCommand hciScanParams(bool active, uint16_t interval, uint16_t window);  // in 0.625 ms steps
HciCommand hciScanEnable(bool on);
HciCommand hciInquiry(uint8_t length);                  // in 1.28 s steps
HciCommand hciAskName(const Mac& m);

// For playing with other Sentries: a short message that everybody may hear and nobody can answer or connect to.
HciCommand hciOwnAddress(const uint8_t random[6]);
HciCommand hciShoutParams(uint16_t interval);            // in 0.625 ms steps
HciCommand hciShoutData(const uint8_t* payload, uint8_t len);  // up to 27 bytes
HciCommand hciShoutEnable(bool on);

struct HciSink {
  virtual ~HciSink() = default;
  virtual void onDone(uint16_t opcode, uint8_t status) = 0;  // the chip took a command
  // priv: the address is made up rather than given by the maker.
  virtual void onAdvert(const Mac& m, bool priv, int8_t rssi, const uint8_t* data, size_t len) = 0;
  // A classic Bluetooth device answered. name is null if it did not say. cls is its class of device.
  virtual void onFound(const Mac& m, uint32_t cls, int8_t rssi, const uint8_t* name, size_t len) = 0;
  virtual void onName(const Mac& m, bool ok, const uint8_t* name, size_t len) = 0;
  virtual void onInquiryEnd() = 0;
};
// Reads one message from the chip. Anything malformed is ignored.
void parseHci(const uint8_t* p, size_t n, HciSink& out);

}  // namespace mc
