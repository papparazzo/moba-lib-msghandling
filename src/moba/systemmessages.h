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

#include <moba-common/exception.h>

#include <utility>

#include "message.h"

struct SystemMessage: Message {
    enum MessageName {
        SYSTEM_SET_AUTOMATIC_MODE       = 1,
        SYSTEM_READY_FOR_AUTOMATIC_MODE = 2,
        SYSTEM_TRIGGER_EMERGENCY_STOP   = 3,
        SYSTEM_RELEASE_EMERGENCY_STOP   = 4,
        SYSTEM_SET_STANDBY_MODE         = 5,
        SYSTEM_TOGGLE_STANDBY_MODE      = 6,
        SYSTEM_GET_HARDWARE_STATE       = 7,
        SYSTEM_HARDWARE_STATE_CHANGED   = 8,
        SYSTEM_HARDWARE_SHUTDOWN        = 9,
        SYSTEM_HARDWARE_RESET           = 10
    };

    static constexpr std::uint32_t GROUP_ID = SYSTEM;
};

struct SystemSetAutomaticMode final: SystemMessage {
    static constexpr std::uint32_t MESSAGE_ID = SYSTEM_SET_AUTOMATIC_MODE;

    explicit SystemSetAutomaticMode(const nlohmann::json &d) {
        automaticActive = d.get<bool>();
    }

    explicit SystemSetAutomaticMode(const bool automaticActive) : automaticActive{automaticActive} {
    }

    [[nodiscard]] nlohmann::json getJsonDocument() const override {
        return automaticActive;
    }

    bool automaticActive;
};

struct SystemReadyForAutomaticMode final: SystemMessage {
    static constexpr std::uint32_t MESSAGE_ID = SYSTEM_READY_FOR_AUTOMATIC_MODE;

    explicit SystemReadyForAutomaticMode(const bool readyForAutomaticMode) : readyForAutomaticMode{readyForAutomaticMode} {
    }

    [[nodiscard]] nlohmann::json getJsonDocument() const override {
        return readyForAutomaticMode;
    }

    bool readyForAutomaticMode;
};

struct SystemTriggerEmergencyStop final: SystemMessage {
    static constexpr std::uint32_t MESSAGE_ID = SYSTEM_TRIGGER_EMERGENCY_STOP;

    enum class EmergencyTriggerReason {
        CENTRAL_STATION,
        EXTERN,
        CONNECTION_LOST,
        RECONNECTED,
        SOFTWARE_MANUAL,
        SELF_ACTING_BY_EXTERN_SWITCHING,
        SOFTWARE_ERROR,
    };

    explicit SystemTriggerEmergencyStop(
        const EmergencyTriggerReason emergencyTriggerReason = EmergencyTriggerReason::SOFTWARE_MANUAL,
        std::string message = ""
    ) : emergencyTriggerReason{emergencyTriggerReason}, message {std::move(message)}{
    }

    [[nodiscard]] nlohmann::json getJsonDocument() const override {
        nlohmann::json d;
        d["reason"] = getEmergencyTriggerReasonAsString();
        d["message"] = message;
        return d;
    }

private:
    [[nodiscard]]
    std::string getEmergencyTriggerReasonAsString() const {
        switch(emergencyTriggerReason) {
            case EmergencyTriggerReason::CENTRAL_STATION:
                return "CENTRAL_STATION";

            case EmergencyTriggerReason::SOFTWARE_ERROR:
                return "SOFTWARE_ERROR";

            case EmergencyTriggerReason::SOFTWARE_MANUAL:
                return "SOFTWARE_MANUAL";

            case EmergencyTriggerReason::SELF_ACTING_BY_EXTERN_SWITCHING:
                return "SELF_ACTING_BY_EXTERN_SWITCHING";

            case EmergencyTriggerReason::EXTERN:
                return "EXTERN";

            case EmergencyTriggerReason::CONNECTION_LOST:
                return "CONNECTION_LOST";

            case EmergencyTriggerReason::RECONNECTED:
                return "RECONNECTED";

            default:
                throw moba::UnsupportedOperationException{"EmergencyTriggerReason: invalid value given"};
        }
    }

    EmergencyTriggerReason emergencyTriggerReason;
    std::string message;
};

struct SystemReleaseEmergencyStop final: SystemMessage {
    static constexpr std::uint32_t MESSAGE_ID = SYSTEM_RELEASE_EMERGENCY_STOP;
};

struct SystemSetStandbyMode final: SystemMessage {
    static constexpr std::uint32_t MESSAGE_ID = SYSTEM_SET_STANDBY_MODE;

    explicit SystemSetStandbyMode(const bool standbyActive) : standbyActive{standbyActive} {
    }

    [[nodiscard]] nlohmann::json getJsonDocument() const override {
        return standbyActive;
    }
    bool standbyActive;
};

struct SystemToggleStandbyMode final: SystemMessage {
    static constexpr std::uint32_t MESSAGE_ID = SYSTEM_TOGGLE_STANDBY_MODE;
};

struct SystemGetHardwareState final: SystemMessage {
    static constexpr std::uint32_t MESSAGE_ID = SYSTEM_GET_HARDWARE_STATE;

    SystemGetHardwareState() = default;
};

struct SystemHardwareStateChanged final: SystemMessage {
    static constexpr std::uint32_t MESSAGE_ID = SYSTEM_HARDWARE_STATE_CHANGED;

    enum class HardwareState {
        INCIDENT,
        NO_CONNECTION,
        STANDBY,
        MANUAL,
        READY,
        AUTOMATIC,
        SHUTDOWN
    };

    explicit SystemHardwareStateChanged(const nlohmann::json &d) {
        if(const auto status = d.get<std::string>(); status == "INCIDENT") {
            hardwareState = HardwareState::INCIDENT;
        } else if(status == "NO_CONNECTION") {
            hardwareState = HardwareState::NO_CONNECTION;
        } else if(status == "STANDBY") {
            hardwareState = HardwareState::STANDBY;
        } else if(status == "MANUAL") {
            hardwareState = HardwareState::MANUAL;
        } else if(status == "READY") {
            hardwareState = HardwareState::READY;
        } else if(status == "AUTOMATIC") {
            hardwareState = HardwareState::AUTOMATIC;
        } else if(status == "SHUTDOWN") {
            hardwareState = HardwareState::SHUTDOWN;
        } else {
            throw moba::UnsupportedOperationException{"HardwareState: invalid value <" + status + "> given"};
        }
    }

    HardwareState hardwareState;
};

struct SystemHardwareShutdown final: SystemMessage {
    static constexpr std::uint32_t MESSAGE_ID = SYSTEM_HARDWARE_SHUTDOWN;
};

struct SystemHardwareReset final: SystemMessage {
    static constexpr std::uint32_t MESSAGE_ID = SYSTEM_HARDWARE_RESET;
};
