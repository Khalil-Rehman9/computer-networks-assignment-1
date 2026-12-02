// chat_server.cpp - Assignment: multi-user chat server using select()
// Requirements R1-R11
#include <algorithm>
#include <iostream>
#include <string>
#include <vector>
#include "net.hpp"

static constexpr int MAX_CLIENTS = 60;       // R1
static constexpr size_t MAX_LINE = 1024;     // protocol limit

struct Client {
  net::Socket sock;
  std::string name;
  std::string inbuf;                          // R9: partial-line buffer
};

static std::vector<Client> g_clients;
static int g_next_id = 1;

static void broadcast(const std::string& msg, socket_t exclude = INVALID_SOCK) {
  for (auto& c : g_clients) {
    if (c.sock.get() != exclude) {
      net::send_all(c.sock.get(), msg.data(), msg.size());
    }
  }
}

static bool is_valid_name(const std::string& name) {
  if (name.empty() || name.size() > 16) return false;
  for (char ch : name) {
    if (!std::isalnum(static_cast<unsigned char>(ch)) && ch != '_') return false;
  }
  return true;
}

static bool name_in_use(const std::string& name) {
  for (auto& c : g_clients) {
    if (c.name == name) return true;
  }
  return false;
}

static void handle_line(size_t idx, const std::string& line) {
  Client& c = g_clients[idx];

  if (line.empty()) return;

  if (line[0] == '/') {
    // Commands
    if (line.substr(0, 5) == "/nick") {                      // R5
      std::string new_name = line.substr(5);
      // trim leading space
      size_t start = new_name.find_first_not_of(' ');
      if (start != std::string::npos) new_name = new_name.substr(start);
      // trim trailing whitespace
      while (!new_name.empty() && (new_name.back() == ' ' || new_name.back() == '\r'))
        new_name.pop_back();

      if (!is_valid_name(new_name)) {
        std::string err = "Error: invalid name. Use 1-16 letters, digits, or _.\n";
        net::send_all(c.sock.get(), err.data(), err.size());
      } else if (name_in_use(new_name)) {
        std::string err = "Error: that name is in use.\n";
        net::send_all(c.sock.get(), err.data(), err.size());
      } else {
        std::string old_name = c.name;
        c.name = new_name;
        std::string msg = old_name + " is now " + new_name + "\n";
        broadcast(msg);
      }
    } else if (line.substr(0, 4) == "/who") {                // R6
      std::string list = "Users:";
      for (auto& cl : g_clients) {
        list += " " + cl.name;
      }
      list += "\n";
      net::send_all(c.sock.get(), list.data(), list.size());
    } else if (line.substr(0, 5) == "/quit") {               // R7
      // Will be handled by removing client in main loop
      // Send nothing, just close
      c.sock.reset();
    } else {
      std::string err = "Error: unknown command.\n";
      net::send_all(c.sock.get(), err.data(), err.size());
    }
  } else {
    // R4: chat text to all other clients, prefixed with sender name
    std::string msg = c.name + ": " + line + "\n";
    broadcast(msg, c.sock.get());
  }
}

int main(int argc, char** argv) {
  const char* port = (argc > 1) ? argv[1] : "6000";
  try {
    net::Runtime runtime;
    net::Socket listener = net::tcp_listen(port);
    std::cout << "Chat server on port " << port << ". Press Ctrl+C to stop.\n";

    for (;;) {                                               // R2: single thread + select()
      fd_set read_set;
      FD_ZERO(&read_set);
      FD_SET(listener.get(), &read_set);
      socket_t max_fd = listener.get();

      for (auto& c : g_clients) {
        if (c.sock.valid()) {
          FD_SET(c.sock.get(), &read_set);
          if (c.sock.get() > max_fd) max_fd = c.sock.get();
        }
      }

      timeval tv{};
      tv.tv_sec = 1;
      int ready = select(static_cast<int>(max_fd) + 1, &read_set, nullptr, nullptr, &tv);
      if (ready < 0) continue;

      // Check for new connections
      if (FD_ISSET(listener.get(), &read_set)) {
        sockaddr_storage peer{};
        sock_len peer_len = sizeof peer;
        net::Socket client(accept(listener.get(),
                           reinterpret_cast<sockaddr*>(&peer), &peer_len));
        if (client.valid()) {
          if (static_cast<int>(g_clients.size()) >= MAX_CLIENTS) {
            std::string sorry = "Server is full.\n";
            net::send_all(client.get(), sorry.data(), sorry.size());
            client.reset();
          } else {
            std::string name = "user" + std::to_string(g_next_id++);  // R3
            std::string join_msg = name + " joined\n";                // R8
            broadcast(join_msg);

            // Send welcome to the new client
            std::string welcome = "Welcome " + name + "! Type /nick NAME, /who, /quit\n";
            net::send_all(client.get(), welcome.data(), welcome.size());

            std::cout << name << " connected from "
                      << net::peer_name(reinterpret_cast<sockaddr*>(&peer), peer_len) << "\n";

            Client cl;
            cl.sock = std::move(client);
            cl.name = name;
            g_clients.push_back(std::move(cl));
          }
        }
      }

      // Check existing clients for data
      for (size_t i = 0; i < g_clients.size(); ++i) {
        if (!g_clients[i].sock.valid()) continue;
        if (!FD_ISSET(g_clients[i].sock.get(), &read_set)) continue;

        char buf[1024];
        long long n = net::recv_some(g_clients[i].sock.get(), buf, sizeof buf);
        if (n <= 0) {
          // Client disconnected
          std::string leave_msg = g_clients[i].name + " left\n";     // R8
          std::cout << g_clients[i].name << " disconnected\n";
          g_clients[i].sock.reset();
          g_clients.erase(g_clients.begin() + static_cast<long>(i));
          broadcast(leave_msg);
          --i;
          continue;
        }

        // R9: append to inbuf, process complete lines
        g_clients[i].inbuf.append(buf, static_cast<size_t>(n));

        // Prevent buffer overflow
        if (g_clients[i].inbuf.size() > MAX_LINE * 4) {
          g_clients[i].inbuf.clear();
          continue;
        }

        // Process each complete line
        size_t pos;
        while ((pos = g_clients[i].inbuf.find('\n')) != std::string::npos) {
          std::string line = g_clients[i].inbuf.substr(0, pos);
          g_clients[i].inbuf.erase(0, pos + 1);
          // Remove trailing \r (telnet sends \r\n)
          if (!line.empty() && line.back() == '\r') line.pop_back();

          if (!g_clients[i].sock.valid()) break;
          handle_line(i, line);
          if (!g_clients[i].sock.valid()) break;
        }

        // If the client did /quit, remove it
        if (i < g_clients.size() && !g_clients[i].sock.valid()) {
          std::string leave_msg = g_clients[i].name + " left\n";
          std::cout << g_clients[i].name << " quit\n";
          g_clients.erase(g_clients.begin() + static_cast<long>(i));
          broadcast(leave_msg);
          --i;
        }
      }
    }
  } catch (const std::exception& e) {
    std::cerr << "Error: " << e.what() << "\n";
    return 1;
  }
}
