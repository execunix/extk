/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "exserial.h"
#include <cctype>
#include <cerrno>
#include <cstring>
#ifdef __linux__
#include <termios.h>
#endif // __linux__

// class ExSerial
//
ExSerial::ExSerial() noexcept : ExStream() {
#ifdef WIN32
    setZeroReadEof(false); // a read that times out returns 0 bytes
#endif // WIN32
}

#ifdef __linux__
static bool serialSpeed(uint32 baud, speed_t& speed) noexcept {
    switch (baud) {
    case 1200U: speed = B1200; return true;
    case 2400U: speed = B2400; return true;
    case 4800U: speed = B4800; return true;
    case 9600U: speed = B9600; return true;
    case 19200U: speed = B19200; return true;
    case 38400U: speed = B38400; return true;
    case 57600U: speed = B57600; return true;
    case 115200U: speed = B115200; return true;
    case 230400U: speed = B230400; return true;
#ifdef B460800
    case 460800U: speed = B460800; return true;
#endif
#ifdef B921600
    case 921600U: speed = B921600; return true;
#endif
#ifdef B1000000
    case 1000000U: speed = B1000000; return true;
#endif
#ifdef B1500000
    case 1500000U: speed = B1500000; return true;
#endif
#ifdef B2000000
    case 2000000U: speed = B2000000; return true;
#endif
#ifdef B3000000
    case 3000000U: speed = B3000000; return true;
#endif
#ifdef B4000000
    case 4000000U: speed = B4000000; return true;
#endif
    default:
        return false;
    }
}
#endif // __linux__

bool ExSerial::open(ExWatch* target, const char* path, const ExSerialConfig& config) {
#ifdef __linux__
    if (!ExStream::open(target, path, ReadWrite)) {
        return false;
    }
    if (!configure(config)) {
        const int32 error = getError();
        close();
        setError(error);
        return false;
    }
    (void)tcflush(getHandle(), TCIOFLUSH);
    return true;
#else // WIN32
    if (path == nullptr || path[0] == '\0') {
        setError(EINVAL);
        return false;
    }
    // COM10 and above open only by device path, which works for every port.
    char device[MAX_PATH] = "\\\\.\\";
    std::string extended;
    if (strncmp(path, "\\\\", 2U) != 0) {
        const size_t n = strlen(path);
        if (n < sizeof device - 4U) {
            memcpy(device + 4U, path, n + 1U);
            path = device;
        } else {
            extended.assign(device, 4U).append(path);
            path = extended.c_str();
        }
    }
    if (!ExStream::open(target, path, ReadWrite)) {
        return false;
    }
    COMMTIMEOUTS timeouts;
    memset(&timeouts, 0, sizeof(timeouts));
    // Wait for the first byte, then return what has arrived. A read that
    // sees nothing for about 49 days returns 0 bytes and is posted again.
    timeouts.ReadIntervalTimeout = MAXDWORD;
    timeouts.ReadTotalTimeoutMultiplier = MAXDWORD;
    timeouts.ReadTotalTimeoutConstant = MAXDWORD - 1U;
    if (!configure(config)) {
        const int32 error = getError();
        close();
        setError(error);
        return false;
    }
    if (!SetCommTimeouts(getHandle(), &timeouts)) {
        const int32 error = exErrnoFromWin32(GetLastError());
        close();
        setError(error);
        return false;
    }
    // The stream posts its first read from the watch, after this returns.
    (void)PurgeComm(getHandle(), PURGE_RXCLEAR | PURGE_TXCLEAR);
    return true;
#endif // __linux__
}

bool ExSerial::configure(const ExSerialConfig& config) {
#ifdef __linux__
    if (!isOpen()) {
        setError(EBADF);
        return false;
    }
    speed_t speed;
    if (!serialSpeed(config.baud, speed)) {
        setError(EINVAL);
        return false;
    }
    termios tio;
    if (tcgetattr(getHandle(), &tio) != 0) {
        setError(errno);
        return false;
    }
    cfmakeraw(&tio);
    tio.c_cflag |= CLOCAL | CREAD;
    tio.c_cflag &= ~CSIZE;
    switch (config.dataBits) {
    case 5U: tio.c_cflag |= CS5; break;
    case 6U: tio.c_cflag |= CS6; break;
    case 7U: tio.c_cflag |= CS7; break;
    case 8U: tio.c_cflag |= CS8; break;
    default:
        setError(EINVAL);
        return false;
    }
    switch (std::toupper(static_cast<unsigned char>(config.parity))) {
    case 'N': tio.c_cflag &= ~(PARENB | PARODD); break;
    case 'E': tio.c_cflag = (tio.c_cflag | PARENB) & ~PARODD; break;
    case 'O': tio.c_cflag |= PARENB | PARODD; break;
    default:
        setError(EINVAL);
        return false;
    }
    switch (config.stopBits) {
    case 1U: tio.c_cflag &= ~CSTOPB; break;
    case 2U: tio.c_cflag |= CSTOPB; break;
    default:
        setError(EINVAL);
        return false;
    }
    if (config.hardwareFlow) {
        tio.c_cflag |= CRTSCTS;
    } else {
        tio.c_cflag &= ~CRTSCTS;
    }
    // With VMIN 0 a nonblocking tty read returns 0 instead of EAGAIN, which
    // would look like EOF.
    tio.c_cc[VMIN] = 1;
    tio.c_cc[VTIME] = 0;
    if (cfsetispeed(&tio, speed) != 0 || cfsetospeed(&tio, speed) != 0 ||
        tcsetattr(getHandle(), TCSANOW, &tio) != 0) {
        setError(errno);
        return false;
    }
    return true;
#else // WIN32
    if (!isOpen()) {
        setError(EBADF);
        return false;
    }
    DCB dcb;
    memset(&dcb, 0, sizeof(dcb));
    dcb.DCBlength = sizeof(dcb);
    if (!GetCommState(getHandle(), &dcb)) {
        setError(exErrnoFromWin32(GetLastError()));
        return false;
    }
    if (config.baud == 0U || config.dataBits < 5U || config.dataBits > 8U) {
        setError(EINVAL);
        return false;
    }
    dcb.BaudRate = config.baud;
    dcb.ByteSize = config.dataBits;
    switch (std::toupper(static_cast<unsigned char>(config.parity))) {
    case 'N': dcb.Parity = NOPARITY; break;
    case 'E': dcb.Parity = EVENPARITY; break;
    case 'O': dcb.Parity = ODDPARITY; break;
    default:
        setError(EINVAL);
        return false;
    }
    switch (config.stopBits) {
    case 1U: dcb.StopBits = ONESTOPBIT; break;
    case 2U: dcb.StopBits = TWOSTOPBITS; break;
    default:
        setError(EINVAL);
        return false;
    }
    dcb.fBinary = TRUE;
    dcb.fParity = (dcb.Parity != NOPARITY) ? TRUE : FALSE;
    dcb.fOutxCtsFlow = config.hardwareFlow ? TRUE : FALSE;
    dcb.fOutxDsrFlow = FALSE;
    dcb.fDtrControl = DTR_CONTROL_ENABLE;
    dcb.fDsrSensitivity = FALSE;
    dcb.fRtsControl = config.hardwareFlow ? RTS_CONTROL_HANDSHAKE : RTS_CONTROL_ENABLE;
    dcb.fOutX = FALSE;
    dcb.fInX = FALSE;
    dcb.fErrorChar = FALSE;
    dcb.fNull = FALSE;
    dcb.fAbortOnError = FALSE; // an error must not stall later reads and writes
    if (!SetCommState(getHandle(), &dcb)) {
        setError(exErrnoFromWin32(GetLastError()));
        return false;
    }
    return true;
#endif // __linux__
}
