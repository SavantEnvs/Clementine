// Bytes a Chromecast on the LAN sends over the Cast channel's TLS socket ->
// CastChannel::Decode, which frames them (4-byte length prefix) and parses
// each CastMessage protobuf, as CastChannel's socket handler does.
#include <cstddef>
#include <cstdint>

#include <QByteArray>
#include <QList>

#include "chromecast/castchannel.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  QByteArray buffer(reinterpret_cast<const char*>(data), int(size));
  QList<CastChannel::Message> messages;
  CastChannel::Decode(&buffer, &messages);
  return 0;
}
