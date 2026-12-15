// A podcast feed or OPML document fetched from a URL the user subscribes to ->
// PodcastParser::Load, which reads RSS, Atom or OPML with QXmlStreamReader, as
// PodcastUrlLoader does on the downloaded reply.
#include <cstddef>
#include <cstdint>

#include <QBuffer>
#include <QByteArray>
#include <QUrl>

#include "internet/podcasts/podcastparser.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  QByteArray bytes(reinterpret_cast<const char*>(data), int(size));
  QBuffer buffer(&bytes);
  buffer.open(QIODevice::ReadOnly);
  static const PodcastParser parser;
  parser.TryMagic(bytes);
  parser.Load(&buffer, QUrl(QStringLiteral("http://x/feed.xml")));
  return 0;
}
