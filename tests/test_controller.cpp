#include <cassert>
#include <cstring>
#include <iostream>
#include <string>

#include "../smart_home_bluetooth/ApplianceController.h"

namespace {

struct CaptureLog {
    std::string text;
};

void captureCallback(const char* msg, void* ctx) {
    auto* log = static_cast<CaptureLog*>(ctx);
    log->text += msg;
}

void feedString(ApplianceController& ctrl, const char* s, uint32_t nowMs) {
    for (size_t i = 0; s[i] != '\0'; ++i) {
        ctrl.processByte(s[i], nowMs);
    }
}

void testSingleCharAndToggle() {
    CaptureLog log;
    ApplianceController ctrl(captureCallback, &log);

    assert(!ctrl.anyOn());
    assert(ctrl.getStateMask() == 0);

    // Immediate digit toggle without newline
    ctrl.processByte('1', 100);
    assert(ctrl.getState(0) == true);
    assert(ctrl.anyOn());
    assert(log.text.find("Light 1: ON") != std::string::npos);

    // Toggle off
    ctrl.processByte('1', 200);
    assert(ctrl.getState(0) == false);
    assert(!ctrl.anyOn());

    // Single-char newline-terminated commands A/a, C/c
    log.text.clear();
    feedString(ctrl, "A\nC\n", 300);
    assert(ctrl.getState(0) == true);
    assert(ctrl.getState(2) == true);
    assert(ctrl.getStateMask() == 0b0101);

    feedString(ctrl, "a\nc\n", 400);
    assert(ctrl.getState(0) == false);
    assert(ctrl.getState(2) == false);
    assert(ctrl.getStateMask() == 0);
}

void testTextCommands() {
    CaptureLog log;
    ApplianceController ctrl(captureCallback, &log);

    feedString(ctrl, "light1 on\r\n", 1000);
    feedString(ctrl, "FAN2 ON\n", 1000);
    assert(ctrl.getState(0) == true);
    assert(ctrl.getState(1) == false);
    assert(ctrl.getState(2) == false);
    assert(ctrl.getState(3) == true);

    feedString(ctrl, "fan2 toggle\n", 1100);
    assert(ctrl.getState(3) == false);

    feedString(ctrl, "ALL ON\n", 1200);
    assert(ctrl.getStateMask() == 0x0F);

    ctrl.processByte('0', 1300); // Immediate all off
    assert(ctrl.getStateMask() == 0x00);
    assert(!ctrl.anyOn());
}

void testAutoOffTimerAndPersistence() {
    CaptureLog log;
    ApplianceController ctrl(captureCallback, &log);

    // Restore state mask (Light 2 + Fan 1 ON)
    ctrl.loadStateMask(0b0110);
    assert(ctrl.getState(0) == false);
    assert(ctrl.getState(1) == true);
    assert(ctrl.getState(2) == true);
    assert(ctrl.getState(3) == false);

    // Set 2-minute auto-off timer at t = 1000 ms
    feedString(ctrl, "TIMER 2\n", 1000);
    assert(ctrl.getRemainingTimerSeconds(1000) == 120);

    // At 61,000 ms (60s elapsed), still on
    ctrl.update(61000);
    assert(ctrl.anyOn());
    assert(ctrl.getRemainingTimerSeconds(61000) == 60);

    // At 121,000 ms (120s elapsed), timer expires and turns all OFF
    log.text.clear();
    ctrl.update(121000);
    assert(!ctrl.anyOn());
    assert(ctrl.getStateMask() == 0);
    assert(log.text.find("AUTO-OFF TIMER EXPIRED") != std::string::npos);
}

void testUnknownCommand() {
    CaptureLog log;
    ApplianceController ctrl(captureCallback, &log);

    feedString(ctrl, "FOOBAR\n", 500);
    assert(log.text.find("ERR: UNKNOWN COMMAND") != std::string::npos);
}

} // namespace

int main() {
    testSingleCharAndToggle();
    testTextCommands();
    testAutoOffTimerAndPersistence();
    testUnknownCommand();
    std::cout << "All ApplianceController tests passed!\n";
    return 0;
}
