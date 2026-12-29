#include "pomodoro.h"

uint32_t Pomodoro::left(uint32_t now) const {
  if (_run == READY) return total();
  if (_run == PAUSED) return _left;
  int32_t l = (int32_t)(_endsAt - now);
  return l > 0 ? l : 0;
}

void Pomodoro::enter(Phase next, bool running, uint32_t now) {
  _phase = next;
  _run = READY;
  if (running) start(now);
}

void Pomodoro::start(uint32_t now) {
  if (_run == RUNNING) return;
  if (_run == READY) {
    _total = _left = minutes[_phase] * 60000UL;
    _startedMs = now;
  }
  _endsAt = now + _left;
  _run = RUNNING;
}

void Pomodoro::pause(uint32_t now) {
  if (_run != RUNNING) return;
  _left = left(now);
  _run = PAUSED;
}

void Pomodoro::reset() {
  if (_run == READY) {
    _phase = FOCUS;
    _done = 0;
  }
  _run = READY;
}

void Pomodoro::skip(uint32_t now) {
  bool running = _run == RUNNING;
  if (_phase == LONG_BREAK) _done = 0;
  enter(_phase == FOCUS ? BREAK : FOCUS, running, now);
}

void Pomodoro::newDay() {
  if (_run == READY) {
    _phase = FOCUS;
    _done = 0;
  }
}

bool Pomodoro::tick(uint32_t now, FocusSession& finished) {
  if (_run != RUNNING || left(now) > 0) return false;
  // The next phase counts from when this one ended, so a slow loop loses no time.
  uint32_t ended = _endsAt;
  if (_phase == FOCUS) {
    finished.startedMs = _startedMs;
    finished.minutes = _total / 60000UL;
    _done++;
    enter(_done >= SET ? LONG_BREAK : BREAK, true, ended);
    return true;
  }
  if (_phase == LONG_BREAK) {
    // Stop here, so an empty desk does not keep recording focus time.
    _done = 0;
    enter(FOCUS, false, ended);
  } else {
    enter(FOCUS, true, ended);
  }
  return false;
}
