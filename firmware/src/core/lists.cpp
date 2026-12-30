#include "lists.h"

namespace mc {

ListKind DeviceLists::find(const Mac& m) const {
  for (int i = 0; i < n_; i++) if (e_[i].mac == m) return e_[i].kind;
  return ListKind::None;
}

const ListEntry* DeviceLists::match(const Mac& m, const char* name) const {
  for (int i = 0; i < n_; i++) if (e_[i].mac == m) return &e_[i];
  if (name && *name)
    for (int i = 0; i < n_; i++) if ((e_[i].flags & ByName) && !strncmp(e_[i].name, name, sizeof(e_[i].name) - 1)) return &e_[i];
  return nullptr;
}

bool DeviceLists::set(const Mac& m, ListKind kind, const char* name, uint8_t flags) {
  if (kind == ListKind::None) { remove(m); return true; }
  int i = 0;
  while (i < n_ && e_[i].mac != m) i++;
  if (i == n_) {
    if (n_ == kMax) return false;
    n_++;
    e_[i] = ListEntry();
    e_[i].mac = m;
  }
  e_[i].kind = kind;
  e_[i].flags = flags;
  if (name && *name) cleanText(e_[i].name, sizeof(e_[i].name), reinterpret_cast<const uint8_t*>(name), strlen(name));
  return true;
}

bool DeviceLists::remove(const Mac& m) {
  for (int i = 0; i < n_; i++) if (e_[i].mac == m) {
    for (int j = i + 1; j < n_; j++) e_[j - 1] = e_[j];
    n_--;
    return true;
  }
  return false;
}

bool DeviceLists::load(const void* data, size_t len) {
  if (len % sizeof(ListEntry) || len / sizeof(ListEntry) > size_t(kMax)) return false;
  memcpy(static_cast<void*>(e_), data, len);
  n_ = int(len / sizeof(ListEntry));
  for (int i = 0; i < n_; i++) e_[i].name[sizeof(e_[i].name) - 1] = 0;
  return true;
}

}  // namespace mc
