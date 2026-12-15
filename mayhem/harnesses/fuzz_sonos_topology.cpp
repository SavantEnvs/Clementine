// ZoneGroupState XML returned by a Sonos speaker on the LAN -> SonosZoneGroup::ParseState.
#include <cstddef>
#include <cstdint>

#include <QString>

#include "upnp/sonostopology.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  const QString xml =
      QString::fromUtf8(reinterpret_cast<const char*>(data), qsizetype(size));
  const QList<SonosZoneGroup> groups = SonosZoneGroup::ParseState(xml);
  for (const SonosZoneGroup& g : groups) g.Name();
  return 0;
}
