/*
 *  Project:    moba-lib-msghandling
 *
 *  Copyright (C) 2019 Stefan Paproth <pappi-@gmx.de>
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU Affero General Public License as
 *  published by the Free Software Foundation, either version 3 of the
 *  License, or (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 *  GNU Affero General Public License for more details.
 *
 *  You should have received a copy of the GNU Affero General Public License
 *  along with this program. If not, see <https://www.gnu.org/licenses/agpl.txt>.
 *
 */

#include <string>
#include <memory>

#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>

#include <array>
#include <cerrno>
#include <cstring>
#include <format>

#include "clientmessages.h"
#include "endpoint.h"
#include "shared.h"

namespace {
    // Protects against huge allocations if the header is corrupt
    constexpr std::uint32_t MAX_MSG_SIZE = 16 * 1024 * 1024;

    struct RawData {
        std::uint32_t groupId;
        std::uint32_t messageId;
        std::string   data;
    };

    // Reads exactly size bytes. Even with MSG_WAITALL recv may return less, e.g. if interrupted by a signal
    void receiveAll(const int sd, void *buffer, const std::size_t size, const std::string &what) {
        auto *pos = static_cast<char *>(buffer);
        std::size_t received = 0;

        while(received < size) {
            if(
                const auto rev = recv(sd, pos + received, size - received, MSG_WAITALL);
                rev > 0
            ) {
                received += static_cast<std::size_t>(rev);
            } else if(rev == 0) {
                throw SocketException{std::format("receive {} failed: connection closed after {} of {} bytes", what, received, size)};
            } else if(errno != EINTR) {
                throw SocketException{std::format("receive {} failed: {}", what, std::strerror(errno))};
            }
        }
    }

    RawData receiveRawData(const int sd) {
        std::array<std::uint32_t, 3> header{};
        receiveAll(sd, header.data(), sizeof(header), "header");

        const auto size = ntohl(header[2]);
        if(size > MAX_MSG_SIZE) {
            throw SocketException{std::format("message size of {} bytes exceeds the limit of {} bytes", size, MAX_MSG_SIZE)};
        }

        RawData raw{.groupId = ntohl(header[0]), .messageId = ntohl(header[1]), .data = std::string(size, '\0')};
        receiveAll(sd, raw.data.data(), size, "body");
        return raw;
    }
}

Endpoint::Endpoint(
    const SocketPtr &socket, const std::string &name, const std::string &description, const moba::Version &version, const MessageGroups &groups
) : socket{socket}, name{name}, description{description}, version{version}, groups{groups} {
}

Endpoint::Endpoint(
    const SocketPtr &socket, const std::string &name, const std::string &description, const moba::Version &version
) : socket{socket}, name{name}, description{description}, version{version} {
}

long Endpoint::connect() {
    socket->init();
    return registerApp();
}

long Endpoint::getAppId() const {
    return appId;
}

long Endpoint::registerApp() {
    sendMsg(ClientStart{AppData{name, description, version, groups}});

    const auto msg = receiveMsg(MSG_HANDLER_TIME_OUT_SEC);

    // NOLINTNEXTLINE(clang-analyzer-core.)
    if(msg.groupId != Message::CLIENT || msg.messageId != ClientMessage::CLIENT_CONNECTED) {
        throw SocketException{"received <" + std::to_string(msg.groupId) + "/" + std::to_string(msg.messageId) +"> instead of <CLIENT/CLIENT_CONNECTED>"};
    }

    if(!msg.data.is_number()) {
        throw SocketException{"msg data is not an int"};
    }

    return appId = msg.data.get<int>();
}

RawMessage Endpoint::receiveMsg(const time_t timeoutSec) const {
    fd_set  read_sock;

    const int sd = socket->getSocket();

    FD_ZERO(&read_sock);
    FD_SET(sd, &read_sock);

    timeval timeout{
        .tv_sec = timeoutSec,
        .tv_usec = MSG_HANDLER_TIME_OUT_USEC
    };

    if(select(sd + 1, &read_sock, nullptr, nullptr, &timeout) == -1) {
        throw SocketException{"select-error occurred!"};
    }

    if(!FD_ISSET(sd, &read_sock)) {
        return RawMessage{};
    }
    return waitForNewMsg();
}

RawMessage Endpoint::waitForNewMsg() const {
    const auto [groupId, messageId, data] = receiveRawData(socket->getSocket());
    return RawMessage{groupId, messageId, nlohmann::json::parse(data)};
}

std::string Endpoint::waitForNewMsgAsString() {
    std::scoped_lock l{m};
    const auto [groupId, messageId, data] = receiveRawData(socket->getSocket());
    return std::format("{{\"groupId\":{}, \"messageId\":{}, \"data\":{}}}", groupId, messageId, data);
}

void Endpoint::sendMsg(const std::uint32_t grpId, const std::uint32_t msgId, const nlohmann::json &data) {
    sendMsg(grpId, msgId, data.dump());
}

void Endpoint::sendMsg(const std::uint32_t grpId, const std::uint32_t msgId, const std::string &data) {
    std::scoped_lock l{m};

    if(!socket) {
        throw std::runtime_error{"Socket not connected, cannot send message"};
    }

    const auto bufferSize = data.length();

    const std::uint32_t d[] = {
        htonl(grpId),
        htonl(msgId),
        htonl(bufferSize)
    };

    if(send(socket->getSocket(), d, sizeof(d), MSG_NOSIGNAL) < static_cast<ssize_t>(sizeof(d))) {
        throw SocketException{"sending header failed"};
    }

    if(send(socket->getSocket(), data.c_str(), bufferSize, MSG_NOSIGNAL) < static_cast<ssize_t>(bufferSize)) {
        throw SocketException{"sending body failed"};
    }
}
