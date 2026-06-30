#ifndef CHIP8_H
#define CHIP8_H

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

typedef int8_t s8;
typedef int16_t s16;
typedef int32_t s32;
typedef int64_t s64;

typedef uint32_t b32;

typedef float f32;
typedef double f64;

#define global static
#define persistent static
#define function static 

#define Kilobytes(Value)((Value) * 1024)
#define Megabytes(Value)(Kilobytes(Value) * 1024)

#define ArrayCount(Array)(sizeof(Array)/sizeof(((Array)[0])))

#define Assert(Expression) if(!(Expression)) {*(int)0 = 0;}

#define PI 3.14159265359f

#define WINDOW_WIDTH 960
#define WINDOW_HEIGHT 540
#define DISPLAY_WIDTH 64
#define DISPLAY_HEIGHT 32

#define STACK_SIZE 16
#define KEYPAD_SIZE 16

#define PC_START_ADDRESS 0x200
#define FONT_ADDRESS 0x50

struct key
{
    s32 Value;
    b32 IsPressed;
};

struct chip8
{
    u16 Stack[STACK_SIZE];
    u8 StackPointer;
    u8 DelayTimer;
    u8 SoundTimer;
    u8 Keypad[KEYPAD_SIZE];
    u8 Display[DISPLAY_WIDTH*DISPLAY_HEIGHT];
};

struct memory
{
    u8 Data[Kilobytes(4)];
    u8 Address;
};

f32 tSine = 0.0f;

function void InitEmulator(chip8 *Chip8, memory *Memory);

function u8 ReadMemory(memory *Memory, u32 Address);
function void WriteToMemory(memory *Memory, u8 *Data, size_t Size, u32 BaseAddress);

function void StackPush(chip8 *Chip8, u16 Address);
function u16 StackPop(chip8 *Chip8);

#endif // CHIP8_H
