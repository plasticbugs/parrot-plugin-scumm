// usbmidi_dev.h -- the cart's USB port as a MIDI device, "Parrot Cart MIDI":
// with a computer on the port (its USB-C, the computer the host), the
// engine's MIDI goes to it, a synth there (Munt, say) playing it.
//
// usbmidi_start() makes the port a device; if the computer configures it
// within a second or so (usbmidi_mounted()), MIDI goes out; if not (a hub
// on the port, or nothing), usbmidi_stop() and the port can be a host.
// usbmidi_host_seen(): a host has answered (its frames, or a request),
// whether or not it has taken the device yet -- macOS asks "Allow
// accessory to connect?" the first time, and configures it once allowed.
//
// usbmidi_write() queues a whole MIDI message (a SysEx with its F0 and F7)
// with the time it was meant for (midiq.h); usbmidi_task() runs the USB
// stack and sends each message usbmidi_lead() after its time: call it every
// millisecond, from one place only (cart.cpp: the tick's interrupt once the
// game runs, never the engine too). A full queue drops the message,
// counted.
#pragma once
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void usbmidi_start(void);
bool usbmidi_mounted(void);
bool usbmidi_host_seen(void);
void usbmidi_stop(void);
void usbmidi_task(uint32_t now_us);
bool usbmidi_write(uint32_t due_us, const uint8_t *msg, uint32_t n);
bool usbmidi_write_sysex(uint32_t due_us, const uint8_t *body, uint32_t n);   // F0 and F7 added
void usbmidi_lead(uint32_t us);     // 0 (as started): each message as soon as it's queued
uint32_t usbmidi_dropped(void);
uint32_t usbmidi_late_max(void);    // the most a message went out after its time and the lead, in microseconds

#ifdef __cplusplus
}
#endif
