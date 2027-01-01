/**
 * @author  phi@freimann.eu + gemini
 * @date    2027_01_01
 * @license GPL (www.gnu.org/licenses/gpl-3.0.de.html)
 * Encapsulates DCF77 reception and DS3231 RTC (Real Time Clock via RTClib)
 * using three states:
 * STATE_UNREADY, STATE_RTC_FRESH, STATE_RTC_EXPIRED.
 */

#ifndef MY_DCF_RTC_H
#define MY_DCF_RTC_H

#include <Arduino.h>
#include <TimeLib.h>
#include <Wire.h>
#include <RTClib.h>

#include <DCF77.h>
#include <My_Debug.h> // for DEBUG_METHOD define

/**
 * DCF_MAX_VALID_SECS defines how many seconds after a valid DCF sync
 * the clock stays in STATE_RTC_FRESH before switching to STATE_RTC_EXPIRED
 * (keeping the time displayed while enabling DCF blink indication).
 */
#ifdef DEBUG_METHOD
	#define DCF_MAX_VALID_SECS (4UL * 60UL * 60UL)         // 4 hours
#else
	#define DCF_MAX_VALID_SECS (28UL * 24UL * 60UL * 60UL) // 4 weeks
#endif

/**
 * Interval in milliseconds to sync the RTC time into Arduino TimeLib.
 * Important because getHour() and getMinute() read from Arduino TimeLib.
 */
#define SAVE_RTC_TO_ARDUINO_TIME_EVERY_X_MS 300000UL // five minutes

#define MIN_YEAR 2027

class MyDCFRTC {
public:

	enum State {
		STATE_UNREADY,     // No valid time: shift registers off, DCF blinks via transistor
		STATE_RTC_FRESH,   // Recently synced via DCF: time on, TIME_VISIBLE_PIN HIGH (no blinking)
		STATE_RTC_EXPIRED  // Last DCF sync older than DCF_MAX_VALID_SECS: time on + DCF blinking
	};

	// Constructor with pin connected to the DCF77 signal
	MyDCFRTC(int dcfPin);


	/**
	 * periodically update the states and the clocks:
	 *  > get dcf time
	 *  > if dcf time valid: set to RTC
	 *  > copy RTC to internal arduino time
	 *  > re-evaluate the state (UNREADY, RTC_FRESH, RTC_EXPIRED)
	 */
	void update();


	// True when a time should be displayed (STATE_RTC_FRESH or STATE_RTC_EXPIRED)
	bool hasValidTime();


	// True only in STATE_RTC_FRESH ("ES IST" steadily on, no DCF blinking)
	// if RTC is not fresh (false) the LED should blink whenever they get a signal,
	// so I can readjust the place for a better DCF-Signal.
	bool isRtcFresh();


	// Returns 1..12
	int getHour();


	// Returns 0..59
	int getMinute();


private:
	DCF77 *       _dcf       ; // Pointer to DCF77 object
	RTC_DS3231    _rtc       ; // DS3231 RTC object
	bool          _rtcPresent; // True if DS3231 initialized successfully: The chip is present and reacts to rtc.begin()
	State         _state     ; // Current state (see State enum)

	/**
	 * Unix timestamp until which the last received DCF time is considered fresh.
	 * 0 means no DCF signal has been received yet.
	 */
	uint64_t      _dcfTimeValidUntil;

	/**
	 * millis() timestamp at which the next RTC-to-Arduino time sync is due.
	 * Every "some" milliseconds the RTC time is stored in the Arduino.
	 * The following variable says, when it has been saved the last time
	 * [in arduino.mills()].
	 * see: SAVE_RTC_TO_ARDUINO_TIME_EVERY_X_MS
	 * 0 means: arduino time is not valid!
	 */
	unsigned long _arduinoTimeValidUntil;


	/**
	 * Return current Unix time from the RTC (if initialized and valid),
	 * otherwise fall back to internal Arduino Time (TimeLib: now()).
	 */
	uint64_t currentUnixTimeFromRTC();


	/**
	 * Update _state based on the current Unix timestamp.
	 */
	void setState(uint64_t nowUnix);


	/**
	 * Check, if RTC has correct time and if it is due to push
	 * the RTC Time to the interanlArduino time.
	 * If so, get from RTC (DS3231) and push to internal Adruino time.
	 * This is important, because "getMinute()" and "getHour()" get their
	 * time from the arduino.
	 */
	void pushRTC_2_internalArduinoTime();


	/**
	 * Handle a newly received valid DCF timestamp:
	 * - Update Arduino TimeLib time
	 * - Update DS3231 RTC time
	 * - Refresh _dcfTimeValidUntil and _arduinoTimeValidUntil
	 * - Recalculate state
	 */
	void handleCorrectDCFSignalAndSetState(time_t correctDCFTime);

}; // end class MyDCFRTC

#endif
