#include "ApplianceController.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

ApplianceController::ApplianceController(OutputCallback outCb, void* outCtx)
    : outCb_(outCb),
      outCtx_(outCtx),
      cmdLen_(0),
      timerActive_(false),
      timerEndMs_(0) {
    appliances_[0] = {"Light 1", false};
    appliances_[1] = {"Light 2", false};
    appliances_[2] = {"Fan 1", false};
    appliances_[3] = {"Fan 2", false};
    cmdBuf_[0] = '\0';
}

void ApplianceController::emit(const char* msg) const {
    if (outCb_ != nullptr && msg != nullptr) {
        outCb_(msg, outCtx_);
    }
}

void ApplianceController::emitStateLine(uint8_t index) const {
    if (index >= MAX_APPLIANCES) {
        return;
    }
    char buf[48];
    snprintf(buf, sizeof(buf), "%s: %s\r\n",
             appliances_[index].name,
             appliances_[index].state ? "ON" : "OFF");
    emit(buf);
}

bool ApplianceController::setAppliance(uint8_t index, bool on, bool announce) {
    if (index >= MAX_APPLIANCES) {
        return false;
    }
    appliances_[index].state = on;
    if (announce) {
        emitStateLine(index);
    }
    return true;
}

bool ApplianceController::toggleAppliance(uint8_t index, bool announce) {
    if (index >= MAX_APPLIANCES) {
        return false;
    }
    return setAppliance(index, !appliances_[index].state, announce);
}

void ApplianceController::setAll(bool on, bool announce) {
    for (uint8_t i = 0; i < MAX_APPLIANCES; ++i) {
        appliances_[i].state = on;
    }
    if (!on) {
        timerActive_ = false;
    }
    if (announce) {
        emit(on ? "ALL APPLIANCES: ON\r\n" : "ALL APPLIANCES: OFF\r\n");
    }
}

bool ApplianceController::getState(uint8_t index) const {
    if (index >= MAX_APPLIANCES) {
        return false;
    }
    return appliances_[index].state;
}

const char* ApplianceController::getName(uint8_t index) const {
    if (index >= MAX_APPLIANCES) {
        return "Unknown";
    }
    return appliances_[index].name;
}

bool ApplianceController::anyOn() const {
    for (uint8_t i = 0; i < MAX_APPLIANCES; ++i) {
        if (appliances_[i].state) {
            return true;
        }
    }
    return false;
}

void ApplianceController::loadStateMask(uint8_t mask) {
    for (uint8_t i = 0; i < MAX_APPLIANCES; ++i) {
        appliances_[i].state = ((mask >> i) & 0x01U) != 0;
    }
}

uint8_t ApplianceController::getStateMask() const {
    uint8_t mask = 0;
    for (uint8_t i = 0; i < MAX_APPLIANCES; ++i) {
        if (appliances_[i].state) {
            mask |= static_cast<uint8_t>(1U << i);
        }
    }
    return mask;
}

void ApplianceController::setAutoOffMinutes(uint16_t minutes, uint32_t nowMs) {
    if (minutes == 0) {
        timerActive_ = false;
        emit("AUTO-OFF TIMER: CANCELLED\r\n");
        return;
    }
    // Cap at 1440 minutes (24 hours) to avoid uint32_t overflow in ms.
    if (minutes > 1440) {
        minutes = 1440;
    }
    timerActive_ = true;
    timerEndMs_ = nowMs + static_cast<uint32_t>(minutes) * 60000UL;

    char buf[48];
    snprintf(buf, sizeof(buf), "AUTO-OFF TIMER: %u MIN\r\n",
             static_cast<unsigned int>(minutes));
    emit(buf);
}

uint32_t ApplianceController::getRemainingTimerSeconds(uint32_t nowMs) const {
    if (!timerActive_) {
        return 0;
    }
    // Signed difference handles millis() 49-day wraparound safely.
    int32_t diff = static_cast<int32_t>(timerEndMs_ - nowMs);
    if (diff <= 0) {
        return 0;
    }
    return static_cast<uint32_t>(diff) / 1000UL;
}

void ApplianceController::update(uint32_t nowMs) {
    if (!timerActive_) {
        return;
    }
    int32_t remaining = static_cast<int32_t>(timerEndMs_ - nowMs);
    if (remaining <= 0) {
        timerActive_ = false;
        setAll(false, false);
        emit("AUTO-OFF TIMER EXPIRED: ALL APPLIANCES OFF\r\n");
    }
}

void ApplianceController::printStatus(uint32_t nowMs) const {
    emit("--- SMART HOME STATUS ---\r\n");
    for (uint8_t i = 0; i < MAX_APPLIANCES; ++i) {
        emitStateLine(i);
    }
    if (timerActive_) {
        char buf[48];
        snprintf(buf, sizeof(buf), "Auto-Off Timer: %lu s remaining\r\n",
                 static_cast<unsigned long>(getRemainingTimerSeconds(nowMs)));
        emit(buf);
    } else {
        emit("Auto-Off Timer: OFF\r\n");
    }
    emit("-------------------------\r\n");
}

void ApplianceController::printHelp() const {
    emit("--- BLUETOOTH COMMANDS ---\r\n");
    emit("A/a : Light 1 ON / OFF\r\n");
    emit("B/b : Light 2 ON / OFF\r\n");
    emit("C/c : Fan 1 ON / OFF\r\n");
    emit("D/d : Fan 2 ON / OFF\r\n");
    emit("1-4 : Toggle Appliance 1-4\r\n");
    emit("X/x : All ON / All OFF (or 0)\r\n");
    emit("S/? : Status | H : Help\r\n");
    emit("Text: LIGHT1 ON, FAN1 OFF, ALL OFF, TIMER <min>\r\n");
    emit("--------------------------\r\n");
}

bool ApplianceController::handleSingleChar(char c, uint32_t nowMs) {
    switch (c) {
        case 'A': setAppliance(0, true); return true;
        case 'a': setAppliance(0, false); return true;
        case 'B': setAppliance(1, true); return true;
        case 'b': setAppliance(1, false); return true;
        case 'C': setAppliance(2, true); return true;
        case 'c': setAppliance(2, false); return true;
        case 'D': setAppliance(3, true); return true;
        case 'd': setAppliance(3, false); return true;
        case '1': toggleAppliance(0); return true;
        case '2': toggleAppliance(1); return true;
        case '3': toggleAppliance(2); return true;
        case '4': toggleAppliance(3); return true;
        case 'X': setAll(true); return true;
        case 'x':
        case '0': setAll(false); return true;
        case 'S':
        case 's':
        case '?': printStatus(nowMs); return true;
        case 'H':
        case 'h': printHelp(); return true;
        default: return false;
    }
}

void ApplianceController::processByte(char c, uint32_t nowMs) {
    if (c == '\r' || c == '\n') {
        if (cmdLen_ > 0) {
            cmdBuf_[cmdLen_] = '\0';
            processCommand(cmdBuf_, nowMs);
            cmdLen_ = 0;
        }
        return;
    }

    // If buffer is empty and a single-char shortcut arrives (not part of a word
    // like 'L' in LIGHT1 or 'F' in FAN1 or 'T' in TIMER), execute immediately
    // only if it's a digit or symbol, OR buffer letters until newline.
    //Wait: mobile apps like "Arduino Bluetooth Controller" send 'A','a','B','b'
    //without newline! Let's handle single-char commands on newline OR if they
    //are digits/symbols ('0'-'4', '?'), AND also support immediate single-char
    //when no newline is sent? Wait: if someone types "ALL OFF\n", 'A' is the
    //first character! If 'A' executed immediately, "ALL OFF" would break.
    //Solution: Buffer characters; if a single-char non-word-prefix arrives
    //('0'-'4', '?'), execute immediately. If a single-char command is sent with
    //newline (e.g. "A\n"), processCommand handles it.
    if (cmdLen_ == 0 && (c == '0' || c == '1' || c == '2' || c == '3' || c == '4' || c == '?')) {
        handleSingleChar(c, nowMs);
        return;
    }

    if (cmdLen_ < CMD_BUF_SIZE - 1) {
        cmdBuf_[cmdLen_++] = c;
        cmdBuf_[cmdLen_] = '\0';
    } else {
        // Buffer overflow protection: reset buffer
        cmdLen_ = 0;
        cmdBuf_[0] = '\0';
        emit("ERR: COMMAND TOO LONG\r\n");
    }
}

void ApplianceController::processCommand(const char* cmd, uint32_t nowMs) {
    if (cmd == nullptr) {
        return;
    }

    // Trim leading/trailing whitespace and normalize to uppercase
    char norm[CMD_BUF_SIZE];
    uint8_t j = 0;
    size_t len = strlen(cmd);
    size_t start = 0;
    while (start < len && isspace(static_cast<unsigned char>(cmd[start]))) {
        ++start;
    }
    while (len > start && isspace(static_cast<unsigned char>(cmd[len - 1]))) {
        --len;
    }
    if (start == len) {
        return;
    }

    // Single-character command (case-sensitive for A/a, B/b, C/c, D/d, X/x)
    if (len - start == 1) {
        if (handleSingleChar(cmd[start], nowMs)) {
            return;
        }
    }

    for (size_t i = start; i < len && j < CMD_BUF_SIZE - 1; ++i) {
        norm[j++] = static_cast<char>(toupper(static_cast<unsigned char>(cmd[i])));
    }
    norm[j] = '\0';

    if (strcmp(norm, "STATUS") == 0) {
        printStatus(nowMs);
    } else if (strcmp(norm, "HELP") == 0) {
        printHelp();
    } else if (strcmp(norm, "ALL ON") == 0) {
        setAll(true);
    } else if (strcmp(norm, "ALL OFF") == 0) {
        setAll(false);
    } else if (strncmp(norm, "TIMER ", 6) == 0) {
        long mins = strtol(norm + 6, nullptr, 10);
        if (mins < 0) {
            emit("ERR: INVALID TIMER\r\n");
        } else {
            setAutoOffMinutes(static_cast<uint16_t>(mins), nowMs);
        }
    } else {
        struct Target {
            const char* prefix;
            uint8_t index;
        };
        static const Target targets[] = {
            {"LIGHT1 ", 0}, {"BULB1 ", 0},
            {"LIGHT2 ", 1}, {"BULB2 ", 1},
            {"FAN1 ", 2},
            {"FAN2 ", 3}
        };

        for (size_t t = 0; t < sizeof(targets) / sizeof(targets[0]); ++t) {
            size_t plen = strlen(targets[t].prefix);
            if (strncmp(norm, targets[t].prefix, plen) == 0) {
                const char* action = norm + plen;
                if (strcmp(action, "ON") == 0) {
                    setAppliance(targets[t].index, true);
                    return;
                } else if (strcmp(action, "OFF") == 0) {
                    setAppliance(targets[t].index, false);
                    return;
                } else if (strcmp(action, "TOGGLE") == 0) {
                    toggleAppliance(targets[t].index);
                    return;
                }
            }
        }
        emit("ERR: UNKNOWN COMMAND (SEND H FOR HELP)\r\n");
    }
}
