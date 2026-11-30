#include "castle/generators/registries/damge_type.hpp"
#include "castle/generators/registries/dimension.hpp"
#include "castle/generators/registries/timeline.hpp"
#include "castle/generators/registries/worldClock.hpp"
#include "castle/io/reader.hpp"
#include "castle/server/server.hpp"
#include "nlohmann/json_fwd.hpp"
#include <arpa/inet.h>
#include <cerrno>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <netinet/in.h>
#include <nlohmann/json.hpp>
#include <sys/socket.h>
#include <unistd.h>
#include <vector>

using nlohmann::json;
#define PROXCY false

#include <castle/nbt.hpp>

// void disconect(std::string username, int client) {
//   const std::string json = R"({"text":"hello )" + username + R"(, login
//   is not implemented yet!"})";
//
//   std::vector<uint8_t> response;
//
//   writeString(json, response);
//
//   sendPacket(client, 0x00, response);
// }
//
//

void printHex(const std::vector<uint8_t>& data) {
  for (uint8_t byte : data) {
    std::cout << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(byte) << ' ';
  }

  std::cout << std::dec << '\n';
}
int main() {

  // castle::generators::registries::generateOverworld();
  castle::generators::registries::generateOverworld(true);
  castle::generators::registries::generateTimelines(true);
  castle::generators::registries::generateWorldClock(true);
  castle::generators::registries::generateDamgeType(true);
  std::vector<uint8_t> data;

  printHex(data);

  auto nbt = castle::nbt::io::read("./generated/1.21.11/reports/blocks.json");

  int serverSocket = socket(AF_INET, SOCK_STREAM, 0);

  if (serverSocket < 0) {
    std::cerr << "Could not create socket\n";
    return 1;
  }

  int reuse = 1;

  setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));

  sockaddr_in address{};

  uint16_t port = 25565;

  address.sin_family = AF_INET;
  address.sin_addr.s_addr = INADDR_ANY;
  address.sin_port = htons(port);

  if (bind(serverSocket, reinterpret_cast<sockaddr*>(&address), sizeof(address)) < 0) {
    if (errno == EADDRINUSE) {
      port = 25566;
      address.sin_port = htons(port);

      if (bind(serverSocket, reinterpret_cast<sockaddr*>(&address), sizeof(address)) < 0) {
        std::cerr << "failed to bind to port " << port << ": " << std::strerror(errno) << '\n';
        return 1;
      }
    } else {

      std::cerr << "bind failed: " << std::strerror(errno) << '\n';
      return 1;
    }
  }

  if (listen(serverSocket, 16) < 0) {
    std::cerr << "Listen failed\n";
    return 1;
  }
  std::cout << "Minecraft server listening on port " << port << "\n";

  // int32_t id = 1;

  castle::server::Server server(serverSocket);
  server.initWorld();

  server.run();

  close(serverSocket);
}
