#include "mcp23017_ce_wire_io.h"
#include "remote_i2c_owner.h"
// Write a register only while the current Remote task owns the shared I2C bus.
bool Mcp23017CeWireIo::writeReg(uint8_t addr,uint8_t reg,uint8_t value){
    if(!flytec_rtos::remoteI2cAllowed())return false;
    wire_.beginTransmission(addr);
    if(wire_.write(reg)!=1||wire_.write(value)!=1)return false;
    return wire_.endTransmission()==0;
}
// Read one register with repeated-start semantics while the Remote task owns I2C.
bool Mcp23017CeWireIo::readReg(uint8_t addr,uint8_t reg,uint8_t&value){
    if(!flytec_rtos::remoteI2cAllowed())return false;
    wire_.beginTransmission(addr);
    if(wire_.write(reg)!=1||wire_.endTransmission(false)!=0)return false;
    if(wire_.requestFrom((int)addr,1)!=1)return false;
    const int raw=wire_.read();if(raw<0)return false;
    value=(uint8_t)raw;return true;
}
