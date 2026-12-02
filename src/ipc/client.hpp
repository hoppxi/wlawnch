#pragma once

#include <cstdint>

namespace Wlawnch::IPC {

class Client {
public:
  Client();
  ~Client();

  bool connect();
  bool send_kill();
  bool is_running();

private:
  int socket_fd = -1;
  bool connected = false;

  bool send_command(uint8_t cmd);
};

} // namespace Wlawnch::IPC
