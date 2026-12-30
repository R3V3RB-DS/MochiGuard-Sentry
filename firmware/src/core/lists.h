// Devices the person has allowed, saved or blocked, plus the set of devices already met on the WiFi.
#pragma once
#include "types.h"

namespace mc {

enum class ListKind : uint8_t { None, Allow, Block, Save };

struct ListEntry {
  Mac mac;
  ListKind kind = ListKind::None;
  char name[20] = {0};
  uint8_t flags = 0;
};
enum ListFlag : uint8_t {
  ByName = 1,  // also match another device with this name, for ones that change address
  Warn = 2,    // say so when it returns
};

class DeviceLists {
 public:
  static constexpr int kMax = 64;
  ListKind find(const Mac& m) const;
  // Returns false when the list is full.
  bool set(const Mac& m, ListKind kind, const char* name, uint8_t flags = 0);
  // The entry for this device. Pass a name only where a matching name is good enough.
  const ListEntry* match(const Mac& m, const char* name) const;
  bool remove(const Mac& m);
  int size() const { return n_; }
  const ListEntry& at(int i) const { return e_[i]; }
  void clear() { n_ = 0; }
  // Raw storage for saving to flash.
  const void* blob() const { return e_; }
  size_t blobSize() const { return size_t(n_) * sizeof(ListEntry); }
  bool load(const void* data, size_t len);
 private:
  ListEntry e_[kMax];
  int n_ = 0;
};

template <int N>
class MacSet {
 public:
  bool has(const Mac& m) const {
    for (int i = 0; i < n_; i++) if (m_[i] == m) return true;
    return false;
  }
  bool add(const Mac& m) {
    if (has(m)) return false;
    if (n_ < N) { m_[n_++] = m; return true; }
    m_[next_] = m; next_ = (next_ + 1) % N;  // full: replace the oldest
    return true;
  }
  int size() const { return n_; }
  const Mac& at(int i) const { return m_[i]; }
  void clear() { n_ = next_ = 0; }
  const void* blob() const { return m_; }
  size_t blobSize() const { return size_t(n_) * sizeof(Mac); }
  void load(const void* d, size_t len) {
    n_ = int(len / sizeof(Mac)); if (n_ > N) n_ = N;
    memcpy(static_cast<void*>(m_), d, size_t(n_) * sizeof(Mac)); next_ = 0;
  }
 private:
  Mac m_[N];
  int n_ = 0, next_ = 0;
};

}  // namespace mc
