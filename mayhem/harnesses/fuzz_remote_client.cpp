// Bytes any host on the network sends to the network remote's TCP port, before
// and after authenticating -> RemoteClient::IncomingData (4-byte length
// framing, pre-auth size limit) and ParseMessage (Message protobuf, auth code
// check, download permission), reached through the readyRead slot of a real
// QTcpSocket as NetworkRemote::AcceptConnection sets it up. The socket pair is
// the one upstream's tests/networkremote_test.cpp builds: a localhost
// QTcpServer and RemoteClient(nullptr, socket, nullptr).
//
// The first input byte picks the settings RemoteClient reads in its
// constructor (bit 0: use_auth_code with code 1234, bit 1: allow_downloads);
// they are written for every input, into an INI file under a scratch
// QSettings path, so each input's result depends only on that input. The
// listening QTcpServer is kept across inputs; it holds no per-input state.
#include <cstddef>
#include <cstdint>
#include <cstdlib>

#include <QAbstractSocket>
#include <QByteArray>
#include <QCoreApplication>
#include <QDir>
#include <QHostAddress>
#include <QSettings>
#include <QTcpServer>
#include <QTcpSocket>

#include "networkremote/networkremote.h"
#include "networkremote/remoteclient.h"

static QTcpServer* g_server = nullptr;

extern "C" int LLVMFuzzerInitialize(int* argc, char*** argv) {
  static int qargc = 1;
  static char arg0[] = "fuzz_remote_client";
  static char* qargv[] = {arg0, nullptr};
  new QCoreApplication(qargc, qargv);
  QCoreApplication::setOrganizationName(QStringLiteral("MayhemFuzz"));
  QCoreApplication::setApplicationName(QStringLiteral("fuzz_remote_client"));
  const char* tmp = getenv("TMPDIR");
  const QString dir =
      QDir(QString::fromLocal8Bit(tmp && *tmp ? tmp : "/tmp"))
          .filePath(QStringLiteral("fuzz_remote_client_settings"));
  QSettings::setDefaultFormat(QSettings::IniFormat);
  QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, dir);
  g_server = new QTcpServer;
  if (!g_server->listen(QHostAddress::LocalHost)) abort();
  return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  if (size == 0) return -1;
  {
    QSettings s;
    s.beginGroup(NetworkRemote::kSettingsGroup);
    s.setValue("use_auth_code", bool(data[0] & 1));
    s.setValue("auth_code", 1234);
    s.setValue("allow_downloads", bool(data[0] & 2));
    s.endGroup();
  }

  QTcpSocket remote;
  remote.connectToHost(QHostAddress::LocalHost, g_server->serverPort());
  if (!remote.waitForConnected(-1) || !g_server->waitForNewConnection(-1))
    abort();
  QTcpSocket* socket = g_server->nextPendingConnection();
  if (!socket) abort();

  RemoteClient* client = new RemoteClient(nullptr, socket, nullptr);
  remote.write(reinterpret_cast<const char*>(data) + 1, qint64(size - 1));
  // Closing our end after the bytes makes the client side see EOF once it has
  // read them all, or the client closes first; either ends the pump.
  remote.disconnectFromHost();
  while (socket->state() == QAbstractSocket::ConnectedState) {
    QCoreApplication::processEvents(QEventLoop::AllEvents);
  }
  delete client;  // owns and closes socket
  remote.abort();
  QCoreApplication::processEvents(QEventLoop::AllEvents);
  return 0;
}
