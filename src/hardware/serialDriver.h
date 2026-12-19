#ifndef SERIAL_DRIVER_H
#define SERIAL_DRIVER_H

#ifdef _WIN32
#include <windows.h>
#endif
#include "stringImproved.h"

//A serial port, with one interface for UNIX and Windows, and some tricks to help identify the port.
class SerialPort
{
private:
#ifdef _WIN32
    HANDLE handle;
#endif
#if defined(__gnu_linux__) || (defined(__APPLE__) && defined(__MACH__))
    int handle;
#endif

public:
    enum EParity
    {
        NoParity,
        OddParity,
        EvenParity,
        MarkParity
    };
    enum EStopBits
    {
        OneStopBit,
        OneAndAHalfStopBit,
        TwoStopbits
    };

    SerialPort(string name);
    ~SerialPort();

    bool isOpen();

    void configure(int baudrate, int databits, EParity parity, EStopBits stopbits);

    void send(void* data, int data_size);

    void clearRTS();
    void sendBreak();

    static std::vector<string> getAvailablePorts();
    static string getPseudoDriverName(string port);
    static std::vector<string> portsByPseudoDriverName(string driver_name);
};

#endif//SERIAL_DRIVER_H
