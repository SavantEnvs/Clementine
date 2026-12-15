// SOAP response / fault body from a UPnP renderer on the LAN -> UpnpSoap::Parse.
// The first byte picks the HTTP status the body arrived with (200 vs. 500 fault vs. other).
#include <cstddef>
#include <cstdint>

#include <QByteArray>
#include <QString>

#include "upnp/upnpsoap.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  if (size < 1) return -1;
  static const int kStatus[] = {200, 500, 404, 0};
  const int status = kStatus[data[0] % 4];
  const QByteArray body(reinterpret_cast<const char*>(data + 1),
                        qsizetype(size - 1));
  UpnpSoap::Parse(status, body,
                  status == 0 ? QStringLiteral("Connection refused") : QString());
  return 0;
}
