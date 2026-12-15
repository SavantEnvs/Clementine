// The request head a client sends to the network remote's media HTTP server (any host on the LAN
// can connect): HttpRequest::Parse, then the path through MediaPath::Parse and the Range header
// through ByteRange::Parse, as MediaHttpServer::Dispatch / DirectResponder do.
#include <cstddef>
#include <cstdint>

#include <QByteArray>

#include "networkremote/streaming/mediahttpserver.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  const QByteArray head(reinterpret_cast<const char*>(data), qsizetype(size));
  HttpRequest request;
  if (!HttpRequest::Parse(head, &request)) return 0;
  MediaPath path;
  MediaPath::Parse(request.path, &path);
  const QByteArray range = request.headers.value("range");
  // Sizes a served file can have: empty, small, and larger than 4 GiB.
  static const qint64 kSizes[] = {0, 1, 1000, 5000000000LL};
  for (qint64 file_size : kSizes) {
    qint64 first = 0, last = 0;
    ByteRange::Parse(range, file_size, &first, &last);
  }
  return 0;
}
