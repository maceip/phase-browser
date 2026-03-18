#include "tor_control_util.h"

#include "base/files/file_util.h"
#include "build/build_config.h"

#include <cstdio>
#include <cstring>

#if BUILDFLAG(IS_WIN)
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

namespace tor {

namespace {

#if BUILDFLAG(IS_WIN)
using SocketFd = SOCKET;
constexpr SocketFd kInvalidSocket = INVALID_SOCKET;
void CloseSocket(SocketFd fd) { closesocket(fd); }
#else
using SocketFd = int;
constexpr SocketFd kInvalidSocket = -1;
void CloseSocket(SocketFd fd) { close(fd); }
#endif

}  // namespace

std::string SendControlCommand(uint16_t port,
                               const base::FilePath& cookie_path,
                               const std::string& command) {
  SocketFd fd = socket(AF_INET, SOCK_STREAM, 0);
  if (fd == kInvalidSocket) return {};

  struct sockaddr_in addr = {};
  addr.sin_family = AF_INET;
  addr.sin_port = htons(port);
  inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);

  if (connect(fd, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)) != 0) {
    CloseSocket(fd);
    return {};
  }

  std::string cookie;
  if (!base::ReadFileToString(cookie_path, &cookie)) {
    CloseSocket(fd);
    return {};
  }

  std::string cookie_hex;
  for (unsigned char c : cookie) {
    char buf[3];
    snprintf(buf, sizeof(buf), "%02X", c);
    cookie_hex += buf;
  }

  std::string auth_cmd = "AUTHENTICATE " + cookie_hex + "\r\n";
  send(fd, auth_cmd.c_str(), auth_cmd.size(), 0);

  char buf[512];
  int n = recv(fd, buf, sizeof(buf) - 1, 0);
  if (n <= 0) { CloseSocket(fd); return {}; }
  buf[n] = '\0';
  if (std::string(buf).find("250") == std::string::npos) {
    CloseSocket(fd);
    return {};
  }

  std::string full_cmd = command + "\r\n";
  send(fd, full_cmd.c_str(), full_cmd.size(), 0);

  std::string response;
  while (true) {
    n = recv(fd, buf, sizeof(buf) - 1, 0);
    if (n <= 0) break;
    buf[n] = '\0';
    response += buf;
    if (response.find("\r\n250 ") != std::string::npos ||
        response.find("250 OK") != std::string::npos ||
        (response.size() > 3 && response[0] == '5')) {
      break;
    }
  }

  CloseSocket(fd);
  return response;
}

}  // namespace tor
