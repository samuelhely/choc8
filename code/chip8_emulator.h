#include "stdint.h"

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;

typedef int8_t s8;
typedef int16_t s16;
typedef int32_t s32;

typedef uint32_t b32;

typedef float f32;
typedef double f64;

#define internal static
#define global static
#define persistent static

#define Assert(Expression) if(!(Expression)) {*(int*)0 = 0;}

#define Kilobytes(Value)((Value) * 1024)
#define Megabytes(Value)(Kilobytes(Value) * 1024)

#define ArrayCount(Array)(sizeof(Array)/sizeof(((Array)[0])))

#define DISPLAY_WIDTH 64
#define DISPLAY_HEIGHT 32

#define MENU_TOP_HEIGHT 40

#define SCREEN_WIDTH DISPLAY_WIDTH*10
#define SCREEN_HEIGHT DISPLAY_HEIGHT*10

#define STACK_SIZE 16
#define KEYPAD_SIZE 16

#define PC_START_ADDRESS 0x200
#define FONT_ADDRESS 0x50

typedef struct {
    u16 Stack[STACK_SIZE];
    u8 StackPointer;
    u8 DelayTimer;
    u8 SoundTimer;
    u8 Keypad[KEYPAD_SIZE];
    u8 Display[DISPLAY_WIDTH*DISPLAY_HEIGHT];
    
    // CPU
    u8 Registers[16];
    u16 IndexRegister;
    u16 ProgramCounter;
} chip8_emulator;

typedef struct {
    u8 Data[Kilobytes(4)];
    u8 Address;
} chip8_memory;

typedef struct {
    u32 ClockHz;
    u32 TimingHz;
    f32 InstructionsPerFrame;
    f32 TimingPeriod;
} chip8_cpu;

// TODO(samuel): Quirks, SUPER CHIP8, Debug, Keyboard, Volume
typedef struct {
    char *LoadedFile;
    char *LoadedFilename;
    u8 *ROM;
    b32 IsRunning;
} chip8_state;

