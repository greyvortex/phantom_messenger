#include <atomic>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
using socket_t = SOCKET;
constexpr socket_t invalid_socket = INVALID_SOCKET;
using socket_length_t = int;
#else
#include <arpa/inet.h>
#include <cerrno>
#include <netdb.h>
#include <sys/socket.h>
#include <unistd.h>
using socket_t = int;
constexpr socket_t invalid_socket = -1;
using socket_length_t = socklen_t;
#endif

namespace {

void close_socket(socket_t socket) {
#ifdef _WIN32
    closesocket(socket);
#else
    close(socket);
#endif
}

class SocketRuntime {
public:
    SocketRuntime() {
#ifdef _WIN32
        WSADATA data{};
        if (WSAStartup(MAKEWORD(2, 2), &data) != 0) {
            throw std::runtime_error("unable to initialize Winsock");
        }
#endif
    }

    ~SocketRuntime() {
#ifdef _WIN32
        WSACleanup();
#endif
    }
};

void send_all(socket_t socket, const std::vector<std::uint8_t>& data) {
    std::size_t sent = 0;
    while (sent < data.size()) {
        const auto count = send(socket, reinterpret_cast<const char*>(data.data() + sent),
                                 static_cast<int>(data.size() - sent), 0);
        if (count <= 0) {
            throw std::runtime_error("socket send failed");
        }
        sent += static_cast<std::size_t>(count);
    }
}

void send_all(socket_t socket, const std::string& data) {
    send_all(socket, std::vector<std::uint8_t>(data.begin(), data.end()));
}

std::string receive_http_headers(socket_t socket) {
    std::string response;
    char buffer[512];
    while (response.find("\r\n\r\n") == std::string::npos) {
        const auto count = recv(socket, buffer, sizeof(buffer), 0);
        if (count <= 0) {
            throw std::runtime_error("WebSocket handshake failed");
        }
        response.append(buffer, static_cast<std::size_t>(count));
        if (response.size() > 16 * 1024) {
            throw std::runtime_error("WebSocket handshake response is too large");
        }
    }
    if (response.rfind("HTTP/1.1 101", 0) != 0) {
        throw std::runtime_error("server did not accept the WebSocket handshake");
    }
    return response;
}

std::string base64(const std::vector<std::uint8_t>& input) {
    static constexpr char alphabet[] =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string output;
    for (std::size_t i = 0; i < input.size(); i += 3) {
        const std::uint32_t value = (static_cast<std::uint32_t>(input[i]) << 16) |
            (i + 1 < input.size() ? static_cast<std::uint32_t>(input[i + 1]) << 8 : 0) |
            (i + 2 < input.size() ? static_cast<std::uint32_t>(input[i + 2]) : 0);
        output.push_back(alphabet[(value >> 18) & 63]);
        output.push_back(alphabet[(value >> 12) & 63]);
        output.push_back(i + 1 < input.size() ? alphabet[(value >> 6) & 63] : '=');
        output.push_back(i + 2 < input.size() ? alphabet[value & 63] : '=');
    }
    return output;
}

std::string websocket_key() {
    std::random_device random;
    std::vector<std::uint8_t> bytes(16);
    for (auto& byte : bytes) {
        byte = static_cast<std::uint8_t>(random());
    }
    return base64(bytes);
}

class WebSocketClient {
public:
    WebSocketClient(const std::string& host, const std::string& port, const std::string& name)
        : host_(host), port_(port), name_(name) {}

    ~WebSocketClient() {
        disconnect();
    }

    void connect() {
        addrinfo hints{};
        hints.ai_family = AF_UNSPEC;
        hints.ai_socktype = SOCK_STREAM;
        addrinfo* addresses = nullptr;
        if (getaddrinfo(host_.c_str(), port_.c_str(), &hints, &addresses) != 0) {
            throw std::runtime_error("unable to resolve server address");
        }
        for (addrinfo* address = addresses; address != nullptr; address = address->ai_next) {
            socket_ = socket(address->ai_family, address->ai_socktype, address->ai_protocol);
            if (socket_ != invalid_socket &&
                ::connect(socket_, address->ai_addr, static_cast<socket_length_t>(address->ai_addrlen)) == 0) {
                break;
            }
            if (socket_ != invalid_socket) {
                close_socket(socket_);
                socket_ = invalid_socket;
            }
        }
        freeaddrinfo(addresses);
        if (socket_ == invalid_socket) {
            throw std::runtime_error("unable to connect to " + host_ + ":" + port_);
        }

        const std::string key = websocket_key();
        const std::string request = "GET /ws/" + name_ +
            " HTTP/1.1\r\nHost: " + host_ + ":" + port_ +
            "\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Key: " +
            key + "\r\nSec-WebSocket-Version: 13\r\n\r\n";
        send_all(socket_, request);
        receive_http_headers(socket_);
        connected_ = true;
    }

    void send_text(const std::string& message) {
        std::vector<std::uint8_t> frame;
        frame.push_back(0x81);
        const std::size_t size = message.size();
        if (size < 126) {
            frame.push_back(static_cast<std::uint8_t>(0x80 | size));
        } else if (size <= 0xffff) {
            frame.push_back(0x80 | 126);
            frame.push_back(static_cast<std::uint8_t>(size >> 8));
            frame.push_back(static_cast<std::uint8_t>(size));
        } else {
            frame.push_back(0x80 | 127);
            for (int shift = 56; shift >= 0; shift -= 8) {
                frame.push_back(static_cast<std::uint8_t>(size >> shift));
            }
        }
        std::random_device random;
        const std::uint32_t mask = random();
        std::uint8_t mask_bytes[4];
        for (int shift = 24; shift >= 0; shift -= 8) {
            mask_bytes[(24 - shift) / 8] = static_cast<std::uint8_t>(mask >> shift);
            frame.push_back(mask_bytes[(24 - shift) / 8]);
        }
        for (std::size_t i = 0; i < message.size(); ++i) {
            frame.push_back(static_cast<std::uint8_t>(message[i]) ^ mask_bytes[i % 4]);
        }
        send_all(socket_, frame);
    }

    bool receive_text(std::string& message) {
        std::uint8_t header[2];
        if (!receive_exact(header, sizeof(header))) {
            return false;
        }
        const std::uint8_t opcode = header[0] & 0x0f;
        std::uint64_t length = header[1] & 0x7f;
        if (length == 126) {
            std::uint8_t extended[2];
            if (!receive_exact(extended, sizeof(extended))) return false;
            length = (static_cast<std::uint64_t>(extended[0]) << 8) | extended[1];
        } else if (length == 127) {
            std::uint8_t extended[8];
            if (!receive_exact(extended, sizeof(extended))) return false;
            length = 0;
            for (auto byte : extended) length = (length << 8) | byte;
        }
        if (length > 16 * 1024 * 1024) {
            throw std::runtime_error("received WebSocket message is too large");
        }
        const bool masked = (header[1] & 0x80) != 0;
        std::uint8_t mask[4]{};
        if (masked && !receive_exact(mask, sizeof(mask))) return false;
        std::vector<std::uint8_t> payload(length);
        if (length > 0 && !receive_exact(payload.data(), payload.size())) return false;
        if (masked) {
            for (std::size_t i = 0; i < payload.size(); ++i) payload[i] ^= mask[i % 4];
        }
        if (opcode == 0x8) return false;
        if (opcode != 0x1) return true;
        message.assign(payload.begin(), payload.end());
        return true;
    }

    void disconnect() {
        if (socket_ != invalid_socket) {
            close_socket(socket_);
            socket_ = invalid_socket;
        }
        connected_ = false;
    }

    bool connected() const { return connected_; }

private:
    bool receive_exact(void* target, std::size_t size) {
        auto* bytes = static_cast<std::uint8_t*>(target);
        std::size_t received = 0;
        while (received < size) {
            const auto count = recv(socket_, reinterpret_cast<char*>(bytes + received),
                                    static_cast<int>(size - received), 0);
            if (count <= 0) return false;
            received += static_cast<std::size_t>(count);
        }
        return true;
    }

    std::string host_;
    std::string port_;
    std::string name_;
    socket_t socket_{invalid_socket};
    std::atomic<bool> connected_{false};
};

struct Options {
    std::string host{"127.0.0.1"};
    std::string port{"8000"};
    std::string name{"anonymous"};
};

Options parse_options(int argc, char* argv[]) {
    Options options;
    for (int i = 1; i < argc; ++i) {
        const std::string argument(argv[i]);
        auto value = [&](const std::string& flag) {
            if (argument == flag && i + 1 < argc) return std::string(argv[++i]);
            return std::string{};
        };
        const auto host = value("--host");
        const auto port = value("--port");
        const auto name = value("--name");
        if (!host.empty()) options.host = host;
        else if (!port.empty()) options.port = port;
        else if (!name.empty()) options.name = name;
        else if (argument == "--help") {
            std::cout << "Usage: phantom-cli [--host HOST] [--port PORT] [--name NAME]\n";
            std::exit(0);
        } else {
            throw std::runtime_error("unknown argument: " + argument);
        }
    }
    return options;
}

} // namespace

int main(int argc, char* argv[]) {
    try {
        const Options options = parse_options(argc, argv);
        SocketRuntime runtime;
        WebSocketClient client(options.host, options.port, options.name);
        client.connect();
        std::cout << "Connected as " << options.name << ". Type messages, or /quit to exit.\n";

        std::thread receiver([&client] {
            std::string message;
            while (client.connected() && client.receive_text(message)) {
                if (!message.empty()) std::cout << "\n" << message << "\n> " << std::flush;
            }
        });

        std::string input;
        while (client.connected() && std::getline(std::cin, input)) {
            if (input == "/quit") break;
            if (!input.empty()) client.send_text(input);
        }
        client.disconnect();
        if (receiver.joinable()) receiver.join();
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << "\n";
        return 1;
    }
    return 0;
}
