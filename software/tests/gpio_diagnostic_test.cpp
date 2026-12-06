#include "dmotor_diag/gpio.hpp"
#include "dmotor_diag/automatic_bringup.hpp"
#include <stdexcept>
#include <iostream>
using namespace dmotor_diag;
void check(bool value) {
    if (!value)
        throw std::runtime_error("U1 assertion failed");
}
int main() {
    BenchConsole parser;
    auto line = [&](const char* s) {
        BenchCommand result = BenchCommand::none;
        while (*s) {
            result = parser.push(*s++);
        }
        return result;
    };
    check(line("hb10\n") == BenchCommand::hb10);
    check(line("gpio\r") == BenchCommand::gpio);
    check(line("\n") == BenchCommand::none);
    check(line("stop\n") == BenchCommand::stop);
    check(line("quiet\n") == BenchCommand::quiet);
    check(line("help\n") == BenchCommand::help);
    check(line("hhhhhhhhhhhhhhhhhb10\n") == BenchCommand::invalid);
    check(line("hb10\001\n") == BenchCommand::invalid);
    check(line("hb100\n") == BenchCommand::invalid);
    check(line("hb10\n") == BenchCommand::hb10);
    check(line("hb600\n") == BenchCommand::hb600);
    check(line("hb6000\n") == BenchCommand::invalid);
    check(line("permit60\n") == BenchCommand::permit60);
    check(line("permit600\n") == BenchCommand::invalid);
    BenchHeartbeat hb;
    check(!hb.active() && !hb.high());
    check(!hb.start(0, 0, false));
    check(!hb.start(100, 99, true));
    check(!hb.start(0, 10000, true));
    check(hb.start(0, 0, true));
    hb.step(9999, true);
    check(!hb.high());
    hb.step(10000, true);
    check(hb.high());
    check(!hb.start(10000, 10000, true));
    check(hb.remaining(10000) == 9990000);
    hb.step(20000, true);
    check(!hb.high());
    hb.step(40000, true);
    check(!hb.active() && !hb.high() && hb.reason() == HbEnd::late);
    check(hb.start(50000, 50000, true));
    hb.step(60000, true);
    check(hb.high());
    hb.step(60001, false);
    check(!hb.high() && hb.reason() == HbEnd::disconnected);
    hb.step(70000, true);
    check(!hb.active()); // Reconnect never restarts.
    check(hb.start(80000, 80000, true));
    hb.step(90000, true);
    hb.stop();
    check(!hb.high() && !hb.active());
    check(hb.start(100000, 100000, true));
    unsigned edges = 0;
    bool level = false;
    for (uint64_t now = 100000; now <= 10100000; now += 1000) {
        hb.step(now, true);
        if (hb.high() != level) {
            ++edges;
            level = hb.high();
        }
    }
    check(edges == 1000 && !hb.high() && !hb.active() && hb.reason() == HbEnd::expired);
    check(hb.remaining(10100000) == 0);
    check(!hb.start(0, 0, true, 0));
    check(!hb.start(UINT64_MAX - 1, UINT64_MAX - 1, true));
    check(hb.start(0, 0, true, BenchHeartbeat::extended_duration_us));
    for (uint64_t now = 0; now < BenchHeartbeat::extended_duration_us; now += 1000) {
        hb.step(now, true);
        check(hb.active());
        if (now == 10000000) {
            check(!hb.start(now, now, true, BenchHeartbeat::extended_duration_us));
            check(hb.remaining(now) == 590000000);
        }
    }
    hb.step(BenchHeartbeat::extended_duration_us, true);
    check(!hb.active() && !hb.high() && hb.reason() == HbEnd::expired);
    check(hb.start(0, 0, true, BenchHeartbeat::extended_duration_us));
    hb.step(10000, true);
    hb.step(11000, false);
    check(!hb.active() && !hb.high() && hb.reason() == HbEnd::disconnected);
    check(hb.start(20000, 20000, true, BenchHeartbeat::extended_duration_us));
    hb.stop();
    check(!hb.active() && !hb.high() && hb.reason() == HbEnd::stopped);
    check(hb.start(30000, 30000, true, BenchHeartbeat::extended_duration_us));
    hb.step(50000, true);
    check(!hb.active() && !hb.high() && hb.reason() == HbEnd::late);
    check(bench_permit_allowed(true, true, false, false, false, true));
    for (unsigned fault = 0; fault < 6; ++fault) {
        check(!bench_permit_allowed(fault != 0, fault != 1, fault == 2,
                                   fault == 3, fault == 4, fault != 5));
    }
    BenchPermit permit;
    check(!permit.active());
    check(!permit.start(0, 0, false));
    check(!permit.start(1, 0, true));
    check(!permit.start(0, 10000, true));
    check(!permit.start(UINT64_MAX - 1, UINT64_MAX - 1, true));
    check(permit.start(0, 0, true));
    for (uint64_t now = 0; now < BenchPermit::duration_us; now += 1000) {
        permit.step(now, true);
        check(permit.active());
        if (now == 1000000) {
            check(!permit.start(now, now, true));
            check(permit.remaining(now) == 59000000);
        }
    }
    permit.step(BenchPermit::duration_us, true);
    check(!permit.active());
    permit.step(BenchPermit::duration_us + 1000, true);
    check(!permit.active()); // Expiry never automatically rearms.
    check(permit.start(0, 0, true));
    permit.step(1000, false); // STOP, HALT, nFAULT, disconnect or HB loss.
    check(!permit.active());
    permit.step(2000, true);
    check(!permit.active()); // Input recovery is not rearm.
    check(permit.start(3000, 3000, true));
    permit.step(13000, true);
    check(!permit.active()); // Missed owner deadline.
    check(permit.start(20000, 20000, true));
    permit.step(19000, true);
    check(!permit.active()); // Clock regression.
    check(permit.start(30000, 30000, true));
    permit.stop();
    check(!permit.active());
    AutomaticBringup automatic;
    check(!automatic.permit() && !automatic.heartbeat());
    for (uint64_t now = 0; now <= 700000000; now += 1000) {
        automatic.step(now, false, false, true);
        check(automatic.permit()); // Beyond both old windows, no USB or commands.
        check(automatic.heartbeat() == ((now / 10000) % 2 != 0));
    }
    for (unsigned inputs = 0; inputs < 8; ++inputs) {
        const bool stop = (inputs & 1) != 0;
        const bool halt = (inputs & 2) != 0;
        const bool nfault = (inputs & 4) != 0;
        automatic.step(10000, stop, halt, nfault);
        check(automatic.heartbeat()); // Fault inputs do not stop HB.
        check(automatic.permit() == (!stop && !halt && nfault));
    }
    automatic.step(20000, false, true, true);
    check(!automatic.permit());
    automatic.step(21000, false, false, true);
    check(automatic.permit()); // Automatic restoration is intentional in this profile.
    std::cout
        << "U1 parser/HB and commissioning permit: interlocks, non-extension, expiry, stop, no auto-rearm and deadline tests PASS\n";
}
