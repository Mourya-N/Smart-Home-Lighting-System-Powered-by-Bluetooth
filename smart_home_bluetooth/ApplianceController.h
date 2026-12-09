#ifndef APPLIANCE_CONTROLLER_H
#define APPLIANCE_CONTROLLER_H

#include <stdint.h>
#include <stddef.h>

/**
 * @brief Pure C++ controller for Bluetooth-enabled smart home appliances.
 *
 * Designed to be hardware-agnostic so it can run on Arduino (AVR/ARM)
 * and also be unit-tested on a host machine with g++/clang++.
 */
class ApplianceController {
public:
    static const uint8_t MAX_APPLIANCES = 4;

    struct Appliance {
        const char* name;
        bool state;
    };

    /**
     * @brief Callback type for writing a formatted message back to Bluetooth/Serial.
     */
    typedef void (*OutputCallback)(const char* msg, void* ctx);

    ApplianceController(OutputCallback outCb = nullptr, void* outCtx = nullptr);

    /**
     * @brief Set appliance ON or OFF by index (0..MAX_APPLIANCES-1).
     * @return true if index is valid.
     */
    bool setAppliance(uint8_t index, bool on, bool announce = true);

    /**
     * @brief Toggle appliance state by index (0..MAX_APPLIANCES-1).
     * @return true if index is valid.
     */
    bool toggleAppliance(uint8_t index, bool announce = true);

    /**
     * @brief Turn all appliances ON or OFF.
     */
    void setAll(bool on, bool announce = true);

    /**
     * @brief Get current logical state (true = ON, false = OFF).
     */
    bool getState(uint8_t index) const;

    /**
     * @brief Get appliance name by index.
     */
    const char* getName(uint8_t index) const;

    /**
     * @brief Returns true if at least one appliance is currently ON.
     */
    bool anyOn() const;

    /**
     * @brief Restore states from a 4-bit bitmask (e.g., loaded from EEPROM).
     */
    void loadStateMask(uint8_t mask);

    /**
     * @brief Export current states as a 4-bit bitmask (for saving to EEPROM).
     */
    uint8_t getStateMask() const;

    /**
     * @brief Process a single incoming byte from Bluetooth/Serial.
     * Supports both single-character shortcuts and newline-terminated text commands.
     */
    void processByte(char c, uint32_t nowMs);

    /**
     * @brief Process a complete null-terminated text command.
     */
    void processCommand(const char* cmd, uint32_t nowMs);

    /**
     * @brief Periodic update for auto-off power-saving timer.
     * Call this in Arduino loop() with millis().
     */
    void update(uint32_t nowMs);

    /**
     * @brief Set auto-off timer in minutes (0 disables the timer).
     */
    void setAutoOffMinutes(uint16_t minutes, uint32_t nowMs);

    /**
     * @brief Remaining auto-off time in seconds (0 if inactive).
     */
    uint32_t getRemainingTimerSeconds(uint32_t nowMs) const;

    /**
     * @brief Send current status report via output callback.
     */
    void printStatus(uint32_t nowMs) const;

    /**
     * @brief Send command help menu via output callback.
     */
    void printHelp() const;

private:
    static const uint8_t CMD_BUF_SIZE = 48;

    Appliance appliances_[MAX_APPLIANCES];
    OutputCallback outCb_;
    void* outCtx_;

    char cmdBuf_[CMD_BUF_SIZE];
    uint8_t cmdLen_;

    bool timerActive_;
    uint32_t timerEndMs_;

    void emit(const char* msg) const;
    void emitStateLine(uint8_t index) const;
    bool handleSingleChar(char c, uint32_t nowMs);
};

#endif // APPLIANCE_CONTROLLER_H
