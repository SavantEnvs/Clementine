// A GENA NOTIFY body any LAN host can POST to the event callback ->
// UpnpSubscription::ParsePropertySet, which also expands a LastChange
// variable through ParseLastChange; the raw input is fed to ParseLastChange
// too, as the LastChange document it can carry.
#include <cstddef>
#include <cstdint>

#include <QByteArray>
#include <QString>

#include "upnp/upnpsubscription.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  const QByteArray body(reinterpret_cast<const char*>(data), int(size));
  UpnpSubscription::ParsePropertySet(body);
  UpnpSubscription::ParseLastChange(QString::fromUtf8(body));
  return 0;
}
