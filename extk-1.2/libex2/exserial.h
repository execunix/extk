/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __exserial_h__
#define __exserial_h__

#include "exstream.h"

struct ExSerialConfig {
    uint32 baud = 115200U;
    uint8 dataBits = 8U;    // 5 to 8
    char parity = 'N';      // 'N', 'E' or 'O'
    uint8 stopBits = 1U;    // 1 or 2
    bool hardwareFlow = false; // RTS/CTS
};

// Raw serial port used through the ExStream interface. Bytes pass unchanged;
// no line editing or echo. On Windows, path is a port name such as "COM3"
// and the port uses overlapped I/O: a read waits for the first byte, then
// returns what has arrived.
class ExSerial : public ExStream {
public:
    ExSerial() noexcept;
    bool open(ExWatch* watch, const char* path, const ExSerialConfig& config = ExSerialConfig());
    bool configure(const ExSerialConfig& config);
};

// Usage: one receiver and one framer serve ExSerial, ExDatagram and ExSocket
// (exsocket.h) through the ExStream interface.
//
//     // Packets of 0x02, a length byte, the payload and 0x03.
//     struct Device {
//         ExLife life;
//         ExWeakLife lifetime() const { return life.weak(); }
//         uint32 onFrame(ExStream* stream, ExIoPacket* packet) {
//             uint8 head[2];
//             size_t skip = 0;
//             while (stream->peek(head, 1U, skip) == 1U && head[0] != 0x02U) {
//                 ++skip;                         // resync on the start mark
//             }
//             packet->skip = skip;
//             if (stream->peek(head, 2U, skip) == 2U) {
//                 packet->length = head[1] + 3U;  // 0 until the header is in
//             }
//             return Ex_Continue;
//         }
//         uint32 onIo(ExStream* stream, ExIoEvent* event) {
//             if (event->type == ExIoEvent::Readable) {
//                 handle(stream->readAll());      // one whole packet
//                 stream->write("\x02\x00\x03", 3U);
//             } else if (event->type == ExIoEvent::Failed) {
//                 // event->error holds the errno value; the stream is closed.
//             }
//             return Ex_Continue;
//         }
//         void handle(const std::string& packet);
//     };
//
//     Device device;
//     ExSerial serial;
//     if (serial.open(watch, "/dev/ttyUSB0")) {
//         serial.linkFramer(&device, &Device::onFrame);
//         serial.link(&device, &Device::onIo);
//     }
//
//     ExDatagram udp;                             // the same callbacks work
//     if (udp.open(watch, ExSockAddr::anyIPv4(5000))) {
//         udp.setPeer(ExSockAddr::parse("192.168.0.10", 5000));
//         udp.linkFramer(&device, &Device::onFrame);
//         udp.link(&device, &Device::onIo);
//     }
//
//     ExSocket tcp;                               // writes wait for Opened
//     if (tcp.connect(watch, ExSockAddr::parse("192.168.0.10", 5000))) {
//         tcp.linkFramer(&device, &Device::onFrame);
//         tcp.link(&device, &Device::onIo);
//     }

#endif//__exserial_h__
