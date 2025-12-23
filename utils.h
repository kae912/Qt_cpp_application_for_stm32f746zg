#ifndef UTILS_H
#define UTILS_H

#include <cstdint>
#include <vector>
#include <QByteArray>

class Utils {
public:
    static uint16_t calculateCRC16(const QByteArray &data) {
        uint16_t crc = 0xFFFF;
        for (char byte : data) {
            crc ^= static_cast<uint8_t>(byte);
            for (int j = 0; j < 8; j++) {
                if ((crc & 0x0001) != 0)
                    crc = (crc >> 1) ^ 0xA001;
                else
                    crc >>= 1;
            }
        }
        return crc;
    }
};

#endif
