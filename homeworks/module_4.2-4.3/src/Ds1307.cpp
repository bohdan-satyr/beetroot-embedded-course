#include "Ds1307.h"

bool Ds1307::readRegs(uint8_t reg, uint8_t* buf, uint8_t len) {
    _wire.beginTransmission(_addr);
    _wire.write(reg);
    if (_wire.endTransmission(false) != 0) {
        return false;
    }
    if (_wire.requestFrom(_addr, len) != len) {
        return false;
    }
    for (uint8_t i = 0; i < len; i++) {
        buf[i] = _wire.read();
    }        
    return true;
}

bool Ds1307::writeRegs(uint8_t reg, const uint8_t* buf, uint8_t len) {
    _wire.beginTransmission(_addr);
    _wire.write(reg);
    for (uint8_t i = 0; i < len; i++) {
        _wire.write(buf[i]);
    }
    return _wire.endTransmission() == 0;
}

bool Ds1307::isRunning() {
    uint8_t sec;
    if (!readRegs(0x00, &sec, 1)) {
        return false;
    }
    return !(sec & 0x80);
}

bool Ds1307::begin() {
    uint8_t sec;
    if (!readRegs(0x00, &sec, 1)) {
        return false;
    }   
    if (sec & 0x80) {
        sec &= 0x7F;
        writeRegs(0x00, &sec, 1);
    }
    return true;
}

bool Ds1307::read(DateTime& out) {
    uint8_t r[7];
    if (!readRegs(0x00, r, 7)) return false;

    out.second  = bcd2dec(r[0] & 0x7F);
    out.minute  = bcd2dec(r[1] & 0x7F);
    out.hour    = (r[2] & 0x40) ? bcd2dec(r[2] & 0x1F) : bcd2dec(r[2] & 0x3F);
    out.day     = bcd2dec(r[4] & 0x3F);
    out.month   = bcd2dec(r[5] & 0x1F);
    out.year    = 2000 + bcd2dec(r[6]);
    out.weekday = DateTime::calcWeekday(out.year, out.month, out.day);
    return true;
}

bool Ds1307::write(const DateTime& dt) {
    uint8_t r[7] = {
        dec2bcd(dt.second) & 0x7F,
        dec2bcd(dt.minute),
        dec2bcd(dt.hour),
        dt.weekday,
        dec2bcd(dt.day),
        dec2bcd(dt.month),
        dec2bcd(dt.year - 2000)
    };
    return writeRegs(0x00, r, 7);
}