#pragma once
#include <stdint.h>

enum Phase : uint8_t { FOCUS, BREAK, LONG_BREAK };
enum Run : uint8_t { READY, RUNNING, PAUSED };

struct FocusSession {
  uint32_t startedMs;  // millis() when the session was first started
  uint8_t minutes;
};

// The timer rules. Has no hardware in it: every call is given the current millis().
class Pomodoro {
public:
  static const uint8_t SET = 4;  // focus sessions before a long break

  uint8_t minutes[3] = {25, 5, 15};  // indexed by Phase

  Phase phase() const { return _phase; }
  Run run() const { return _run; }
  uint8_t done() const { return _done; }
  uint32_t total() const { return _run == READY ? minutes[_phase] * 60000UL : _total; }
  uint32_t left(uint32_t now) const;
  // When the current phase was first started. Pauses do not change it.
  uint32_t started() const { return _startedMs; }

  void start(uint32_t now);
  void pause(uint32_t now);
  // Restarts the current phase. If it is already waiting to start, goes back to session 1.
  void reset();
  // Moves to the next phase. A skipped focus session does not count.
  void skip(uint32_t now);
  // Starts a new set if nothing is in progress.
  void newDay();
  // Call often. Returns true and fills `finished` when a focus session completes.
  bool tick(uint32_t now, FocusSession& finished);

private:
  void enter(Phase next, bool running, uint32_t now);

  Phase _phase = FOCUS;
  Run _run = READY;
  uint8_t _done = 0;
  uint32_t _total = 0, _left = 0, _endsAt = 0, _startedMs = 0;
};
