// select_server.cpp - Tutorial 9: single-threaded server using select()
#include <algorithm>
#include <cctype>
#include <iostream>
#include <vector>
#include "net.hpp"

int main(int argc, char** argv) {
  const char* port = (argc > 1) ? argv[1] : "5000";
  try {
    net::Runtime runtime;
    net::Socket listener = net::tcp_listen(port);
    std::cout << "Select server on port " << port << "\n";

    std::vector<net::Socket> clients;

    for (;;) {
      fd_set read_set;
      FD_ZERO(&read_set);
      FD_SET(listener.get(), &read_set);
      socket_t max_fd = listener.get();

      for (auto& c : clients) {
        FD_SET(c.get(), &read_set);
        if (c.get() > max_fd) max_fd = c.get();
      }

      int ready = select(static_cast<int>(max_fd) + 1, &read_set, nullptr, nullptr, nullptr);
      if (ready <= 0) continue;

      // New connection?
      if (FD_ISSET(listener.get(), &read_set)) {
        sockaddr_storage peer{};
        sock_len peer_len = sizeof peer;
        net::Socket client(accept(listener.get(),
                           reinterpret_cast<sockaddr*>(&peer), &peer_len));
        if (client.valid()) {
          std::cout << "Client " << net::peer_name(reinterpret_cast<sockaddr*>(&peer), peer_len)
                    << " connected (total: " << clients.size() + 1 << ")\n";
          clients.push_back(std::move(client));
        }
      }

      // Data from existing clients?
      for (size_t i = 0; i < clients.size(); ) {
        if (!FD_ISSET(clients[i].get(), &read_set)) { ++i; continue; }

        char buf[1024];
        long long n = net::recv_some(clients[i].get(), buf, sizeof buf);
        if (n <= 0) {
          std::cout << "Client disconnected (total: " << clients.size() - 1 << ")\n";
          clients.erase(clients.begin() + static_cast<long>(i));
          continue;
        }
        // Echo back
        if (!net::send_all(clients[i].get(), buf, static_cast<size_t>(n))) {
          clients.erase(clients.begin() + static_cast<long>(i));
          continue;
        }
        ++i;
      }
    }
  } catch (const std::exception& e) {
    std::cerr << "Error: " << e.what() << "\n";
    return 1;
  }
}
