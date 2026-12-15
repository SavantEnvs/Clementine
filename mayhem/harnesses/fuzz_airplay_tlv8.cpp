// HomeKit/AirPlay pairing TLV8 message from a LAN receiver -> airplay::tlv8.
#include <cstddef>
#include <cstdint>

#include <QByteArray>

#include "airplay/airplaytlv8.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  const QByteArray in(reinterpret_cast<const char*>(data), qsizetype(size));
  const airplay::tlv8::Items items = airplay::tlv8::Read(in);
  airplay::tlv8::Get(items, airplay::tlv8::kError);
  airplay::tlv8::Get(items, airplay::tlv8::kPublicKey);
  airplay::tlv8::Get(items, airplay::tlv8::kEncryptedData);
  const QByteArray out = airplay::tlv8::Write(items);
  airplay::tlv8::Read(out);
  return 0;
}
