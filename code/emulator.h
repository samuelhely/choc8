#ifndef EMULATOR_H
#define EMULATOR_H

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;

typedef int8_t s8;
typedef int16_t s16;
typedef int32_t s32;

typedef uint32_t b32;

typedef float f32;
typedef double f64;

#define Kilobytes(Value)((Value) * 1024)
#define Megabytes(Value)(Kilobytes(Value) * 1024)

#define ArrayCount(Array)(sizeof(Array)/sizeof(((Array)[0])))

#define WINDOW_WIDTH 960
#define WINDOW_HEIGHT 540

int32 WindowWidth;
int32 WindowHeight;
int32 MenuHeight;

real32 ButtonWidth;
real32 ButtonHeight;

Color MenuBackground;

// Primary Button
 
typedef struct
{
    int32 BorderWidth;
    Color Border;
    Color Text;
    Color Normal;
    Color Focused;
    Color Pressed;
    Color Disabled;
} button_style;

typedef struct
{
    Rectangle Position;
    char *Text;
    int32 WasPressed;
} button;

typedef struct
{
    uint32 ClockSpeed;
    char Filepath[1024];
} emulator_config;

#endif
