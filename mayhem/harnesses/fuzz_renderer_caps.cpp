// RendererCapabilities protobuf a remote renderer sends over the network remote ->
// RendererCaps::FromProto (the bounds added by the remote-streaming security review), then the
// format lookups and StreamPlanner::Plan for a fixed set of source songs against the decoded caps,
// as RemoteEngine does when a renderer asks to play a track.
#include <cstddef>
#include <cstdint>

#include <QString>
#include <QUrl>

#include "core/song.h"
#include "networkremote/streaming/streamplanner.h"
#include "remotecontrolmessages.pb.h"

namespace {
Song MakeSong(Song::FileType type, const QUrl& url) {
  Song song;
  song.set_filetype(type);
  song.set_url(url);
  return song;
}
}  // namespace

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  cpb::remote::RendererCapabilities pb;
  if (!pb.ParseFromArray(data, int(size))) return 0;
  const RendererCaps caps = RendererCaps::FromProto(pb);
  caps.Accepts(QStringLiteral("audio/flac"));
  caps.Accepts(QStringLiteral("audio/mp4; codecs=\"mp4a.40.2\""));
  caps.Find(QStringLiteral("audio/ogg; codecs=opus"));
  caps.mime_types();

  const Song songs[] = {
      MakeSong(Song::Type_Flac, QUrl::fromLocalFile(QStringLiteral("/music/a.flac"))),
      MakeSong(Song::Type_Mpeg, QUrl::fromLocalFile(QStringLiteral("/music/a.mp3"))),
      MakeSong(Song::Type_OggOpus, QUrl::fromLocalFile(QStringLiteral("/music/a.opus"))),
      MakeSong(Song::Type_Stream, QUrl(QStringLiteral("http://radio.example/live"))),
  };
  StreamSettings settings;
  for (const Song& song : songs) {
    StreamPlanner::Plan(MediaPlaybackRequest(song.url()), song, caps, settings);
  }
  settings.transcode_lossless = true;
  settings.force_encode = true;
  StreamPlanner::Plan(MediaPlaybackRequest(songs[0].url()), songs[0], caps, settings);
  return 0;
}
