#include "serial_byte_transport.h"

void SerialByteTransport::begin(uint32_t baudrate)
{
    Serial.begin(baudrate);
}

int SerialByteTransport::available() const
{
    return Serial.available();
}

int SerialByteTransport::read()
{
    return Serial.read();
}

size_t SerialByteTransport::write(const uint8_t *data, size_t length)
{
    return Serial.write(data, length);
}
