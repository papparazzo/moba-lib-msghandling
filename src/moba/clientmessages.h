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

#pragma once

#include <moba-common/version.h>
#include "message.h"
#include "shared.h"
#include "enumerrorid.h"

struct ClientMessage: Message {
    enum MessageName {
        CLIENT_PING         = 1,
        CLIENT_ECHO_REQ     = 2,
        CLIENT_ECHO_RES     = 3,
        CLIENT_ERROR        = 4,
        CLIENT_START        = 5,
        CLIENT_CONNECTED    = 6,
        CLIENT_SHUTDOWN     = 7,
        CLIENT_RESET        = 8,
        CLIENT_SELF_TESTING = 9,
        CLIENT_CLOSING      = 10
    };

    static constexpr std::uint32_t GROUP_ID = CLIENT;
};

struct ClientVoid final: ClientMessage {
    static constexpr std::uint32_t MESSAGE_ID = CLIENT_PING;
};

struct ClientEchoReq final: ClientMessage {
    static constexpr std::uint32_t MESSAGE_ID = CLIENT_ECHO_REQ;

    explicit ClientEchoReq(std::string payload): payload{std::move(payload)} {
    }

    [[nodiscard]]
    nlohmann::json getJsonDocument() const override {
        return payload;
    }

    std::string payload;
};

struct ClientEchoRes final: ClientMessage {
    static constexpr std::uint32_t MESSAGE_ID = CLIENT_ECHO_RES;

    explicit ClientEchoRes(const nlohmann::json &d) {
        payload = d.get<std::string>();
    }

    std::string payload;
};

struct ClientError final: ClientMessage {
    static constexpr std::uint32_t MESSAGE_ID = CLIENT_ERROR;
   
    ClientError(const ErrorId errorId, std::string additionalMsg):
    errorId{errorId}, additionalMsg{std::move(additionalMsg)}
    {
    }

    explicit ClientError(const nlohmann::json &d) {
        const auto s = d["errorId"].get<std::string>();
        errorId = stringToErrorIdEnum(s);
        additionalMsg = d["additionalMsg"].get<std::string>();
    }

    [[nodiscard]]
    nlohmann::json getJsonDocument() const override {
        return {
            {"errorId", errorIdEnumToString(errorId)},
            {"additionalMsg", additionalMsg},
        };
    }
    
    ErrorId errorId;
    std::string additionalMsg;
};

struct ClientStart final: ClientMessage {
    static constexpr std::uint32_t MESSAGE_ID = CLIENT_START;

    explicit ClientStart(AppData appData): appData{std::move(appData)} {
    }

    [[nodiscard]]
    nlohmann::json getJsonDocument() const override {
        nlohmann::json d;

        d["name"] = appData.name;
        d["description"] = appData.description;
        d["version"] = appData.version.toString();
        d["msgGroups"] = appData.groups;
        return d;
    }

    AppData appData;
};

struct ClientConnected final: ClientMessage {
    static constexpr std::uint32_t MESSAGE_ID = CLIENT_CONNECTED;

    explicit ClientConnected(const nlohmann::json &d) {
        appId = d.get<int>();
    }

    long appId;
};

struct ClientShutdown final: ClientMessage {
    static constexpr std::uint32_t MESSAGE_ID = CLIENT_SHUTDOWN;

    explicit ClientShutdown(const nlohmann::json &) {
    }
};

struct ClientReset final: ClientMessage {
    static constexpr std::uint32_t MESSAGE_ID = CLIENT_RESET;

    explicit ClientReset(const nlohmann::json &d) {
        hardware = d.get<bool>();
    }
    bool hardware{false};
};

struct ClientSelfTesting final: ClientMessage {
    static constexpr std::uint32_t MESSAGE_ID = CLIENT_SELF_TESTING;
};

struct ClientClosing final: ClientMessage {
    static constexpr std::uint32_t MESSAGE_ID = CLIENT_CLOSING;
};