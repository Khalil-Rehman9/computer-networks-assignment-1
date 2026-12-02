// chat_client.cpp - Assignment: multi-user chat client
// R10: shows incoming text while user types (two threads)
// R11: uses net.hpp only, no #ifdef
#include <iostream>
#include <string>
#include <thread>
#include <atomic>
#include "net.hpp"

static std::atomic<bool> g_running{true};

static void receive_thread(socket_t s) {
  char buf[1024];
  while (g_running) {
    long long n = net::recv_some(s, buf, sizeof buf);
    if (n <= 0) {
      g_running = false;
      std::cout << "\nDisconnected from server.\n";
      break;
    }
    // R10: print incoming text immediately
    std::cout.write(buf, n);
    std::cout.flush();
  }
}

int main(int argc, char** argv) {
  const char* host = (argc > 1) ? argv[1] : "127.0.0.1";
  const char* port = (argc > 2) ? argv[2] : "6000";
  try {
    net::Runtime runtime;
    net::Socket s = net::tcp_connect(host, port);
    std::cout << "Connected to " << host << ":" << port << "\n";
    std::cout << "Commands: /nick NAME, /who, /quit\n";

    // R10: second thread receives data from server
    std::thread reader(receive_thread, s.get());

    // Main thread: read keyboard, send to server
    std::string line;
    while (g_running && std::getline(std::cin, line)) {
      line += "\n";
      if (!net::send_all(s.get(), line.data(), line.size())) {
        g_running = false;
        break;
      }
      // Check for /quit locally
      if (line.substr(0, 5) == "/quit") {
        g_running = false;
        break;
      }
    }

    g_running = false;
    s.reset();
    if (reader.joinable()) reader.join();

  } catch (const std::exception& e) {
    std::cerr << "Error: " << e.what() << "\n";
    return 1;
  }
  return 0;
}
