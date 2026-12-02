// thread_server.cpp - multi-threaded frame server (one thread per client)
#include <algorithm>
#include <cctype>
#include <iostream>
#include <mutex>
#include <thread>
#include "net.hpp"

static std::mutex g_log_mutex;

static void serve_client(net::Socket client, std::string who) {
  std::string msg;
  while (net::recv_msg(client.get(), msg)) {
    {
      std::lock_guard<std::mutex> lock(g_log_mutex);
      std::cout << who << " Got " << msg.size() << " bytes\n";
    }
    std::transform(msg.begin(), msg.end(), msg.begin(),
                   [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    if (!net::send_msg(client.get(), msg)) break;
  }
  std::lock_guard<std::mutex> lock(g_log_mutex);
  std::cout << who << " disconnected\n";
}

int main(int argc, char** argv) {
  const char* port = (argc > 1) ? argv[1] : "5001";
  try {
    net::Runtime runtime;
    net::Socket listener = net::tcp_listen(port);
    std::cout << "Frame server on port " << port << "\n";
    for (;;) {
      sockaddr_storage peer{};
      sock_len peer_len = sizeof peer;
      net::Socket client(accept(listener.get(),
                         reinterpret_cast<sockaddr*>(&peer), &peer_len));
      if (!client.valid()) continue;
      std::string who = net::peer_name(reinterpret_cast<sockaddr*>(&peer), peer_len);
      {
        std::lock_guard<std::mutex> lock(g_log_mutex);
        std::cout << who << " connected\n";
      }
      std::thread(serve_client, std::move(client), who).detach();
    }
  } catch (const std::exception& e) {
    std::cerr << "Error: " << e.what() << "\n";
    return 1;
  }
}
