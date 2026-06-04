#include "Arduino.h"
#include "Wire.h"
class Compass
{
public:

    struct Vector3
    {
        float x;
        float y;
        float z;
    };

    Compass(TwoWire& wire = Wire)
    {
        _wire = &wire;
    }

    bool begin()
    {
        writeRegister(0x0B, 0x01);

        writeRegister(
            0x09,
            0b00011101
        );

        delay(20);

        return true;
    }

    Vector3 readRaw()
    {
        Vector3 v;

        _wire->beginTransmission(ADDRESS);
        _wire->write(0x00);
        _wire->endTransmission(false);

        _wire->requestFrom(
            ADDRESS,
            (uint8_t)6
        );

        int16_t x =
            _wire->read() |
            (_wire->read() << 8);

        int16_t y =
            _wire->read() |
            (_wire->read() << 8);

        int16_t z =
            _wire->read() |
            (_wire->read() << 8);

        v.x = x;
        v.y = y;
        v.z = z;

        return v;
    }

    Vector3 readCalibrated()
    {
        Vector3 v = readRaw();

        v.x -= offsetX;
        v.y -= offsetY;
        v.z -= offsetZ;

        Vector3 out;

        out.x =
            softIron[0][0] * v.x +
            softIron[0][1] * v.y +
            softIron[0][2] * v.z;

        out.y =
            softIron[1][0] * v.x +
            softIron[1][1] * v.y +
            softIron[1][2] * v.z;

        out.z =
            softIron[2][0] * v.x +
            softIron[2][1] * v.y +
            softIron[2][2] * v.z;

        return out;
    }

    float getHeading()
    {
        Vector3 m = readCalibrated();

        float heading =
            atan2(m.y, m.x);

        heading +=
            declination * DEG_TO_RAD;

        normalizeHeading(heading);

        return heading * RAD_TO_DEG;
    }

    float getTiltCompensatedHeading(
        float pitchDeg,
        float rollDeg)
    {
        Vector3 m =
            readCalibrated();

        float pitch =
            pitchDeg * DEG_TO_RAD;

        float roll =
            rollDeg * DEG_TO_RAD;

        float Xh =
            m.x * cos(pitch) +
            m.z * sin(pitch);

        float Yh =
            m.x * sin(roll) * sin(pitch) +
            m.y * cos(roll) -
            m.z * sin(roll) * cos(pitch);

        float heading =
            atan2(Yh, Xh);

        heading +=
            declination * DEG_TO_RAD;

        normalizeHeading(heading);

        return heading * RAD_TO_DEG;
    }

    void setDeclination(float degrees)
    {
        declination = degrees;
    }

    void setHardIronOffsets(
        float x,
        float y,
        float z)
    {
        offsetX = x;
        offsetY = y;
        offsetZ = z;
    }

    void setSoftIronMatrix(
        float m00, float m01, float m02,
        float m10, float m11, float m12,
        float m20, float m21, float m22)
    {
        softIron[0][0] = m00;
        softIron[0][1] = m01;
        softIron[0][2] = m02;

        softIron[1][0] = m10;
        softIron[1][1] = m11;
        softIron[1][2] = m12;

        softIron[2][0] = m20;
        softIron[2][1] = m21;
        softIron[2][2] = m22;
    }

    void autoCalibrate(
        uint32_t durationMs = 30000)
    {
        int16_t minX = 32767;
        int16_t minY = 32767;
        int16_t minZ = 32767;

        int16_t maxX = -32768;
        int16_t maxY = -32768;
        int16_t maxZ = -32768;

        uint32_t start =
            millis();

        while (
            millis() - start <
            durationMs)
        {
            Vector3 v =
                readRaw();

            minX = min(minX, (int16_t)v.x);
            minY = min(minY, (int16_t)v.y);
            minZ = min(minZ, (int16_t)v.z);

            maxX = max(maxX, (int16_t)v.x);
            maxY = max(maxY, (int16_t)v.y);
            maxZ = max(maxZ, (int16_t)v.z);

            delay(20);
        }

        offsetX =
            (maxX + minX) / 2.0f;

        offsetY =
            (maxY + minY) / 2.0f;

        offsetZ =
            (maxZ + minZ) / 2.0f;
    }

private:

    static constexpr uint8_t ADDRESS =
        0x0D;

    TwoWire* _wire;

    float offsetX = 0;
    float offsetY = 0;
    float offsetZ = 0;

    float declination = 0;

    float softIron[3][3] =
    {
        {1,0,0},
        {0,1,0},
        {0,0,1}
    };

    void normalizeHeading(
        float& heading)
    {
        while (heading < 0)
            heading +=
                2 * PI;

        while (heading >=
               2 * PI)
            heading -=
                2 * PI;
    }

    void writeRegister(
        uint8_t reg,
        uint8_t value)
    {
        _wire->beginTransmission(
            ADDRESS);

        _wire->write(reg);
        _wire->write(value);

        _wire->endTransmission();
    }

    uint8_t readRegister(
        uint8_t reg)
    {
        _wire->beginTransmission(
            ADDRESS);

        _wire->write(reg);

        _wire->endTransmission(
            false);

        _wire->requestFrom(
            ADDRESS,
            (uint8_t)1);

        if (_wire->available())
            return _wire->read();

        return 0;
    }
};