// Binary property list from a LAN AirPlay receiver -> airplay::bplist::Read,
// then re-encode what was decoded with bplist::Write.
#include <cstddef>
#include <cstdint>

#include <QByteArray>
#include <QVariant>

#include "airplay/airplayplist.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  const QByteArray in(reinterpret_cast<const char*>(data), qsizetype(size));
  QVariant root;
  if (!airplay::bplist::Read(in, &root)) return 0;
  const QByteArray out = airplay::bplist::Write(root);
  QVariant again;
  airplay::bplist::Read(out, &again);
  return 0;
}
