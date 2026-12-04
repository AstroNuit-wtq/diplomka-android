#include "robot_control_client.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstring>
#include <fcntl.h>
#include <netdb.h>
#include <sys/socket.h>
#include <unistd.h>

namespace diplomka::robot {

RobotControlClient::~RobotControlClient() { disconnect(); }

bool RobotControlClient::connect(const std::string& host, uint16_t port, const std::string& tokenHex, std::string& error) {
    // Switching to another robot is an explicit handover: stop the previous robot first.
    if (socketFd_ >= 0) send(Mode::Stop, 0, 0, true);
    disconnect();

    // Trim whitespace that Android soft-keyboard / paste often leaves on the fields.
    auto trim = [](std::string s) {
        const auto notSpace = [](unsigned char c) { return !std::isspace(c); };
        s.erase(s.begin(), std::find_if(s.begin(), s.end(), notSpace));
        s.erase(std::find_if(s.rbegin(), s.rend(), notSpace).base(), s.end());
        return s;
    };
    const std::string hostClean = trim(host);
    const std::string tokenClean = trim(tokenHex);

    if (hostClean.empty() || port == 0) {
        error = "Укажи IP или имя Raspberry Pi и UDP-порт (по умолчанию 28767)";
        return false;
    }
    if (!parsePairingKey(tokenClean, key_)) {
        error = "Ключ сопряжения должен содержать ровно 32 hex-символа (0-9, a-f)";
        return false;
    }

    addrinfo hints{};
    hints.ai_family = AF_INET;          // IPv4 UDP matches the Pi server
    hints.ai_socktype = SOCK_DGRAM;
    hints.ai_protocol = IPPROTO_UDP;
    addrinfo* result = nullptr;
    const std::string service = std::to_string(port);
    const int lookup = ::getaddrinfo(hostClean.c_str(), service.c_str(), &hints, &result);
    if (lookup != 0 || !result) {
        error = std::string("Не удалось разрешить адрес «") + hostClean + "»: " +
                (lookup != 0 ? ::gai_strerror(lookup) : "пустой ответ DNS");
        if (result) ::freeaddrinfo(result);
        return false;
    }

    socketFd_ = ::socket(result->ai_family, result->ai_socktype, result->ai_protocol);
    if (socketFd_ < 0 || result->ai_addrlen > sizeof(address_)) {
        error = "Не удалось создать UDP-сокет (проверь разрешение INTERNET)";
        if (socketFd_ >= 0) ::close(socketFd_);
        socketFd_ = -1;
        ::freeaddrinfo(result);
        return false;
    }
    std::memcpy(&address_, result->ai_addr, result->ai_addrlen);
    addressLength_ = static_cast<unsigned int>(result->ai_addrlen);
    ::freeaddrinfo(result);

    // Non-blocking so the UI thread never stalls on send/recv.
    const int flags = ::fcntl(socketFd_, F_GETFL, 0);
    if (flags >= 0) ::fcntl(socketFd_, F_SETFL, flags | O_NONBLOCK);

    // Optional: connect() the datagram socket so the kernel associates the peer
    // and later recv() only returns packets from the robot. Harmless if it fails.
    ::connect(socketFd_, reinterpret_cast<const sockaddr*>(&address_), static_cast<socklen_t>(addressLength_));

    sequence_ = 0;
    lastSent_ = {};
    lastAckAt_ = {};
    lastAckSequence_ = 0;
    // Immediate STOP both tests the path and puts the robot in a known state.
    send(Mode::Stop, 0, 0, true);
    return true;
}

void RobotControlClient::disconnect() {
    if (socketFd_ >= 0) {
        // An explicitly armed autonomous run is Pi-local; closing the phone UI
        // must not silently cancel it. Manual motion always gets a final STOP.
        if (lastMode_ != Mode::Autonomous) send(Mode::Stop, 0, 0, true);
        ::close(socketFd_);
        socketFd_ = -1;
    }
    addressLength_ = 0;
    sequence_ = 0;
    key_.fill(0);
    lastMode_ = Mode::Stop;
    lastAckAt_ = {};
    lastAckSequence_ = 0;
}

bool RobotControlClient::hasRecentAcknowledgement() const {
    return socketFd_ >= 0 && lastAckAt_ != std::chrono::steady_clock::time_point{} &&
        std::chrono::steady_clock::now() - lastAckAt_ <= std::chrono::milliseconds(1500);
}

void RobotControlClient::pollAcknowledgements() {
    if (socketFd_ < 0) return;
    std::array<uint8_t, 64> buffer{};
    for (;;) {
        const ssize_t count = ::recv(socketFd_, buffer.data(), buffer.size(), 0);
        if (count <= 0) break;
        Acknowledgement ack;
        if (!decodeAcknowledgement(key_, buffer.data(), static_cast<size_t>(count), ack)) continue;
        const uint32_t delta = ack.sequence - lastAckSequence_;
        if (lastAckAt_ == std::chrono::steady_clock::time_point{} ||
            (delta != 0 && delta < 0x80000000u)) {
            lastAckSequence_ = ack.sequence;
            lastAckAt_ = std::chrono::steady_clock::now();
        }
    }
}

bool RobotControlClient::send(Mode mode, int left, int right, bool immediate) {
    if (socketFd_ < 0) return false;
    pollAcknowledgements();
    const auto now = std::chrono::steady_clock::now();
    if (!immediate && lastSent_ != std::chrono::steady_clock::time_point{} &&
        now - lastSent_ < std::chrono::milliseconds(100)) return true;
    Command command;
    command.mode = mode;
    command.left = static_cast<int16_t>(std::clamp(left, -1000, 1000));
    command.right = static_cast<int16_t>(std::clamp(right, -1000, 1000));
    command.sequence = ++sequence_;
    const auto packet = encodeCommand(key_, command);
    lastMode_ = mode;
    const ssize_t sent = ::sendto(socketFd_, packet.data(), packet.size(), 0,
        reinterpret_cast<const sockaddr*>(&address_), static_cast<socklen_t>(addressLength_));
    lastSent_ = now;
    pollAcknowledgements();
    return sent == static_cast<ssize_t>(packet.size());
}

} // namespace diplomka::robot
