#ifndef CPU_H
#define CPU_H

struct cpu
{
    u8 Registers[16];
    u16 IndexRegister;
    u16 ProgramCounter;
};

#endif // CPU_H
