#pragma once
#include <cstdint>
namespace dmotor_diag {
// Supervised bring-up, not sensor-qualified monitor health. No USB dependency,
// command admission, timeout window or ARM latch. Zynq owns motion/recovery.
class AutomaticBringup {
  public:
    void step(uint64_t now, bool stop, bool halt, bool nfault0) {
        // Absolute phase avoids replaying missed edges after a delayed task.
        heartbeat_ = ((now / 10000U) & 1U) != 0;
        permit_ = !stop && !halt && nfault0;
    }
    bool heartbeat() const { return heartbeat_; }
    bool permit() const { return permit_; }
  private:
    bool heartbeat_ = false;
    bool permit_ = false;
};
}
