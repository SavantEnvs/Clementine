// Responses from plex.tv and a Plex Media Server, which the client fetches
// over the network and does not control -> the PlexParser entry points the
// Plex service runs on them: ParseResources (plex.tv /api/v2/resources),
// ParseMusicSections (/library/sections), ParseTracks (/library/sections/<key>/
// all), ParseConnections (the stored connection list), and
// PlexEventStreamParser::Feed on the server's text/event-stream body, split in
// two chunks at a point the first byte picks so partial-line reassembly runs.
#include <cstddef>
#include <cstdint>

#include <QByteArray>
#include <QJsonDocument>
#include <QString>

#include "internet/plex/plexparser.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  if (size == 0) return -1;
  const QByteArray body(reinterpret_cast<const char*>(data) + 1, int(size - 1));

  const QJsonDocument doc = QJsonDocument::fromJson(body);
  PlexParser::ParseResources(doc);
  PlexParser::ParseMusicSections(doc);
  PlexParser::ParseTracks(doc, QStringLiteral("abc123"), QStringLiteral("3"));
  PlexParser::ParseConnections(body);

  const int split = body.isEmpty() ? 0 : int(data[0]) % (body.size() + 1);
  PlexEventStreamParser events;
  events.Feed(body.left(split));
  events.Feed(body.mid(split));
  return 0;
}
