// midistamp.h -- ScummVM's MPU-401 driver (16 channels, a 10 ms timer from
// the timer manager) that knows when each message was meant to go out.
//
// The timer manager (backends/timer/default) runs only when the engine
// calls the OSystem. When it's late, it calls the timer once for each
// period it missed, all at once, so the music's tempo is kept but its notes
// bunch up. Here the timer's callback goes through onTimer(), which counts
// the periods as the manager does: a message the timer sends is stamped
// with the time its period was due. Any other (from the scripts, iMUSE's
// commands) is stamped with the time it's made, or, while the timer is
// behind, with the first period still to run: the engine's stretch began
// before that, and the periods' messages that follow keep their times.
// midiq.h then sends each one a fixed lead after its stamp.
//
// Shared by the cart (cart.cpp) and the Mac test (test/scumm_host.cpp),
// which give nowUs() their clocks.
#pragma once
#include "audio/mpu401.h"
#include "common/system.h"
#include "common/timer.h"

class StampedMpu401 : public MidiDriver_MPU401 {
public:
	// when the message being sent now was meant for, in nowUs()'s microseconds
	uint32 stamp() {
		if (_inTimer) return _due;
		const uint32 now = nowUs();
		return _proc && (int32)(_due - now) < 0 ? _due : now;
	}

	// as MidiDriver_MPU401's (one callback at a time), through onTimer()
	void setTimerCallback(void *param, Common::TimerManager::TimerProc proc) override {
		if (_proc && proc) return;
		Common::TimerManager *tm = g_system->getTimerManager();
		if (_proc) tm->removeTimerProc(&StampedMpu401::onTimer);
		_proc = proc;
		_param = param;
		if (proc) {
			// the manager's first: its getMillis() now, plus the period
			_due = (uint32)g_system->getMillis() * 1000u + getBaseTempo();
			tm->installTimerProc(&StampedMpu401::onTimer, getBaseTempo(), this, "MPU401");
		}
	}
	void close() override {
		setTimerCallback(nullptr, nullptr);
		MidiDriver_MPU401::close();
	}

protected:
	virtual uint32 nowUs() = 0;

private:
	static void onTimer(void *p) {
		StampedMpu401 *d = static_cast<StampedMpu401 *>(p);
		d->_inTimer = true;
		d->_proc(d->_param);
		d->_inTimer = false;
		d->_due += d->getBaseTempo();
	}
	Common::TimerManager::TimerProc _proc = nullptr;
	void *_param = nullptr;
	uint32 _due = 0;
	bool _inTimer = false;
};
