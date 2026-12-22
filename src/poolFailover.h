#pragma once

#include <stdint.h>

// Decides which pool to mine on. Pure logic, no Arduino types, so it can be
// unit-tested on a PC (see test/host). Times are millis() values; differences
// are taken unsigned, so the 49-day wrap is harmless.
class PoolFailover {
public:
    static const uint8_t  MAX_FAILURES   = 3;                 // before switching
    static const uint32_t RETRY_MS       = 5000;              // while a switch may help
    static const uint32_t PROBE_MIN_MS   = 10UL * 60 * 1000;  // look for the main pool
    static const uint32_t PROBE_MAX_MS   = 160UL * 60 * 1000;

    void setBackupAvailable(bool available) { hasBackup_ = available; }
    bool onBackup() const { return onBackup_; }

    // A connection attempt failed, or the pool went silent. Returns true when
    // the caller must now use the other pool.
    bool onFailure(uint32_t now) {
        if (!hasBackup_) return false;
        if (++failures_ < MAX_FAILURES) return false;
        failures_ = 0;
        if (switchesWithoutJob_ < 2) switchesWithoutJob_++;
        if (!onBackup_) {
            // Reachable but still broken right after we came back: look less
            // often, so a half-dead main pool cannot keep interrupting mining.
            if (returned_ && now - returnedAt_ < PROBE_MIN_MS)
                probeEvery_ = probeEvery_ >= PROBE_MAX_MS / 2 ? PROBE_MAX_MS : probeEvery_ * 2;
            else
                probeEvery_ = PROBE_MIN_MS;
            returned_ = false;
        }
        onBackup_ = !onBackup_;
        lastProbe_ = now;
        return true;
    }

    // The pool sent a mining job, so it really works.
    void onJob() { failures_ = 0; switchesWithoutJob_ = 0; }

    // False once both pools failed in turn: use the slow, random retry delay.
    bool retryQuickly() const { return hasBackup_ && switchesWithoutJob_ < 2; }

    bool shouldProbeMain(uint32_t now) const {
        return onBackup_ && now - lastProbe_ >= probeEvery_;
    }
    // Result of probing the main pool. Returns true when the caller must go
    // back to it.
    bool onProbe(bool reachable, uint32_t now) {
        lastProbe_ = now;
        if (!reachable) return false;
        onBackup_ = false;
        failures_ = 0;
        returned_ = true;
        returnedAt_ = now;
        return true;
    }

private:
    bool     hasBackup_ = false;
    volatile bool onBackup_ = false;   // read by the web and display tasks
    bool     returned_ = false;
    uint8_t  failures_ = 0;
    uint8_t  switchesWithoutJob_ = 0;
    uint32_t lastProbe_ = 0;
    uint32_t returnedAt_ = 0;
    uint32_t probeEvery_ = PROBE_MIN_MS;
};
