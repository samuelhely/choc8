#include "stdlib.h"
#include "math.h"

#include "raylib.h"
#include "chip8_emulator.h"
#include "chip8_emulator.c"

#define RAYGUI_IMPLEMENTATION
#include "raygui.h"

// TODO(samuel): Move to chip8_state
f32 tSine = 0.0f;

// platform
//  - Audio
//  - Config
//  - Buffer
//  - Timing
//  - Input
//  - UI

// Emulator
// - Cycle
// - Render
// - Audio

internal void InputAudioCallback(void *Buffer, u32 Frames)
{
    u16 *Data = (u16*)Buffer;

    s32 ToneHz = 256;
    s32 WavePeriod = 48000 / ToneHz;

    for(u32 Index = 0; Index < Frames; Index++)
    {
        f32 SineValue = sinf(tSine);
        s16 SampleValue = (s16)(SineValue*2000);

        *Data++ = SampleValue;
        *Data++ = SampleValue;

        tSine += 2.0f*PI*1.0f/(f32)WavePeriod;
        if(tSine > 2.0f*PI)
        {
            tSine -= 2.0f*PI;
        }
    }

}

int main()
{
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Chip 8 Emulator");

    chip8_state State = {0};
    chip8_emulator Emulator = {0};
    chip8_memory Memory = {0};
    
    chip8_cpu CPU = {0};
    CPU.ClockHz = 480;
    CPU.TimingHz = 60;
    CPU.InstructionsPerFrame = (f32)CPU.ClockHz/(f32)CPU.TimingHz;
    CPU.TimingPeriod = 1.0f/(f32)CPU.TimingHz;
    
    InitializeEmulator(&Emulator, &Memory);

    // TODO(samuel): Create a file picker and load to memory
    char *Filename = "IBM_logo.ch8";
    LoadROMIntoMemory(&State, &Memory, Filename);

    InitAudioDevice();
    AudioStream Audio = {0};
    if(IsAudioDeviceReady())
    {
        Audio = LoadAudioStream(44100, 16, 2);
        SetAudioStreamBufferSizeDefault(4096);
        SetAudioStreamCallback(Audio, InputAudioCallback);
    }

    f32 AccumulatorRenderTime = 0.0f;

    f64 LastTime = GetTime();
    while(!WindowShouldClose())
    {
        f64 EndTime = GetTime();
        f32 DeltaTime = (f32)(EndTime - LastTime);
        LastTime = EndTime;

        AccumulatorRenderTime += DeltaTime;
        
        while(AccumulatorRenderTime > CPU.TimingPeriod)
        {
            // EmulatorUpdateAndRender(Rectangle Buffer, AudioStream Audio);
            EmulatorUpdateAndRender(&Emulator, &Memory, &CPU);

            AccumulatorRenderTime -= CPU.TimingPeriod;
        }
    }

    CloseAudioDevice();
    CloseWindow();

    return 0;
}
