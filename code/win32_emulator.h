#if !defined(WIN32_EMULATOR_H)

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

#define PI 3.14159265359f

struct win32_offscreen_buffer
{
    int Width;
    int Height;
    int BytesPerPixel;
    int Pitch;
    void *Memory;
    BITMAPINFO BitmapInfo;
};

struct win32_window_dimension
{
    int Width;
    int Height;
};

struct win32_init_audio_result
{
    IAudioClient *Client;
    IAudioRenderClient *RenderClient;
    s64 DefaultPeriod;
    s64 MinimumPeriod;
    u32 BufferSize;
    u32 SamplesPerSecond;
    u32 BytesPerSample;
};

struct read_file_result
{
    void *Contents;
    u32 Size;
};

struct button
{
    b32 IsPressed;
    b32 IsReleased;
};

struct gamepad
{
    union
    {
        button Buttons[16];
        struct
        {
            button Zero;
            button One;
            button Two;
            button Three;
            button Four;
            button Five;
            button Six;
            button Seven;
            button Eight;
            button Nine;
            button A;
            button B;
            button C;
            button D;
            button E;
            button F;
        };
    };
};

#define WIN32_EMULATOR_H
#endif // WIN32_EMULATOR_H
