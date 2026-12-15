// DMAP tagged items (AirPlay metadata) -> airplay::dmap.
#include <cstddef>
#include <cstdint>

#include <QByteArray>

#include "airplay/airplaydmap.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  const QByteArray in(reinterpret_cast<const char*>(data), qsizetype(size));
  const airplay::dmap::Items items = airplay::dmap::Read(in);
  airplay::dmap::Get(items, "minm");
  airplay::dmap::Get(items, "mlit");
  const QByteArray out = airplay::dmap::Write(items);
  airplay::dmap::Read(out);
  return 0;
}
