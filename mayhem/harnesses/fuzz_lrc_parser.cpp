// Synced-lyrics (LRC) text as returned by lyrics web services -> LrcParser.
#include <cstddef>
#include <cstdint>

#include <QString>

#include "songinfo/lrcparser.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  const QString text =
      QString::fromUtf8(reinterpret_cast<const char*>(data), qsizetype(size));
  LrcParser::IsLrc(text);
  QList<LrcParser::Line> lines = LrcParser::Parse(text);
  qint64 sum = 0;
  for (const LrcParser::Line& l : lines) sum += l.time_msec + l.text.size();
  (void)sum;
  LrcParser::ToPlainText(text);
  return 0;
}
