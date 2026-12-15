// What a LAN device sends during UPnP discovery: an SSDP M-SEARCH response
// (UDP) -> UpnpSsdpResponse::Parse, and the device description XML fetched
// from its LOCATION -> UpnpDevice::ParseDescription, then its GetProtocolInfo
// Sink -> SetProtocolInfo. The first byte picks the parser.
#include <cstddef>
#include <cstdint>

#include <QByteArray>
#include <QHostAddress>
#include <QString>
#include <QUrl>

#include "upnp/upnpdevice.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  if (size < 1) return -1;
  const uint8_t which = data[0] % 3;
  const QByteArray in(reinterpret_cast<const char*>(data + 1), int(size - 1));
  if (which == 0) {
    UpnpSsdpResponse response;
    response.Parse(in);
  } else if (which == 1) {
    UpnpDevice device;
    device.ParseDescription(in, QUrl(QStringLiteral("http://192.168.1.20:1400/xml/device_description.xml")),
                            QHostAddress(QStringLiteral("192.168.1.20")));
    device.DeviceMimeType(QStringLiteral("audio/mpeg"));
  } else {
    UpnpDevice device;
    device.SetProtocolInfo(QString::fromUtf8(in));
    device.DeviceMimeType(QStringLiteral("audio/flac"));
  }
  return 0;
}
