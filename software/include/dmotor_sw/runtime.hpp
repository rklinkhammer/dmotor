#pragma once
#include "dmotor_sw/protocol.hpp"
#include "dmotor_sw/recovery_model.hpp"
#include "dmotor/batch_host.hpp"
namespace dmotor_sw {
struct Platform : Device {
    virtual void halt(bool asserted) = 0;
    virtual uint64_t now_us() const = 0;
    virtual void sleep_us(uint32_t duration) = 0;
};
enum class TimeoutInjection { none, target, watchdog };
constexpr uint32_t powered_pulse_limit_us = 30000000;
struct RuntimePolicy {
    bool commissioning = false;
    // Internal coordinator integration; existing commissioning profiles stay PL-only.
    bool recovery_required = false;
    // Zero preserves continuous inhibited commissioning. Nonzero bounds one
    // direct-duty pulse per rearm; refreshed commands cannot extend it.
    uint32_t direct_pulse_us = 0;
    uint32_t direct_mask = 0;
    uint32_t duty_limit_q16 = 3277;
    uint32_t duty_floor_q16 = 0;
    uint32_t target_period_us = 10000;
    uint32_t refresh_period_us = 20000;
    uint32_t authorization_us = 100000;
    uint32_t target_timeout_us = 100000;
    uint32_t client_lease_us = 500000;
    uint32_t readiness_us = 500000;
    uint32_t monitor_wait_us = 1500000;
    uint32_t transition_us = 20000;
};
class Runtime {
  public:
    Runtime(Platform& platform, RuntimePolicy policy = {});
    ~Runtime();
    void prepare(const std::array<MotorConfiguration, 4>& configs, uint32_t mask);
    // Serialized coordinator-only API; never expose completion directly to clients.
    void hold_for_recovery();
    uint64_t recovery_generation() const {
        return recovery_generation_;
    }
    bool recovery_held() const {
        return recovery_required_ && recovery_held_;
    }
    // Coordinator must first validate challenged ARM and fresh local cleanup proof.
    recovery::Cleanup attest_cleanup(uint64_t generation);
    void complete_recovery(uint64_t generation);
    void enable(uint32_t mask);
    void velocity(uint32_t mask, const std::array<int32_t, 4>& targets);
    void duty(int32_t value_q16);
    void stop(uint32_t mask);
    void disable(uint32_t mask);
    void halt();
    void heartbeat();
    void inject_timeout(TimeoutInjection injection);
    void tick();
    ControllerStatus status();
    TelemetrySnapshot capture();
    uint64_t now_us() const {
        return io_.now_us();
    }
    uint32_t session() const {
        return session_;
    }
    uint32_t applied_sequence() const {
        return applied_;
    }

  private:
    void wait_status(uint32_t mask, uint32_t expected);
    void write(uint32_t offset, uint32_t value);
    void refresh(uint32_t mask);
    Platform& io_;
    Protocol protocol_;
    RuntimePolicy policy_;
    std::array<MotorConfiguration, 4> configs_{};
    std::array<int32_t, 4> targets_{};
    std::array<uint32_t, 4> refresh_sequence_{};
    uint32_t session_ = 0, sequence_ = 0, configured_ = 0, enabled_ = 0, tracking_ = 0,
             stopped_ = 0, applied_ = 0;
    uint64_t lease_ = 0, next_refresh_ = 0, next_target_ = 0, ready_deadline_ = 0;
    std::array<uint64_t, 4> stop_deadline_{};
    TimeoutInjection injection_ = TimeoutInjection::none;
    uint64_t injection_deadline_ = 0;
    uint64_t pulse_started_ = 0;
    bool pulse_active_ = false;
    bool prepared_ = false, halted_ = true;
    bool recovery_required_ = false, recovery_held_ = true;
    uint64_t recovery_generation_ = 0;
    uint32_t cleanup_request_ = 0;
};
} // namespace dmotor_sw
