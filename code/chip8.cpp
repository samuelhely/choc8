#include "raylib.h"

//#define RAYGUI_IMPLEMENTATION
//#include "raygui.h"

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <assert.h>

#include "chip8.h"
#include "cpu.h"
#include "cpu.cpp"

function u8 ReadMemory(memory *Memory, u32 Address)
{
    Assert(Address < ArrayCount(Memory->Data));
    u8 Result = Memory->Data[Address];
    return Result;
}

function void WriteToMemory(memory *Memory, u8 *Data, size_t Size, u32 BaseAddress)
{
    Assert(BaseAddress < ArrayCount(Memory->Data));
    Assert(Size < ArrayCount(Memory->Data));

    for(size_t DataIndex = 0; DataIndex < Size; DataIndex++)
    {
        Memory->Data[BaseAddress + DataIndex] = Data[DataIndex];
    }
}

function void StackPush(chip8 *Chip8, u16 Address)
{
    Chip8->Stack[Chip8->StackPointer++] = Address;

    if(Chip8->StackPointer >= STACK_SIZE)
    {
        // TODO(samuel): Stack overflow error!!
        //TraceLog(LOG_WARNING, "Stack overflow");
    }
}

function u16 StackPop(chip8 *Chip8)
{
    Chip8->StackPointer--;

    if(Chip8->StackPointer < 0)
    {
        // TODO(samuel): Stack underflow error!!
        //TraceLog(LOG_WARNING, "Stack underflow");
    }

    return Chip8->Stack[Chip8->StackPointer];
}

function void InitEmulator(chip8 *Chip8, memory *Memory)
{
    Chip8->DelayTimer = 0;
    Chip8->SoundTimer = 0;

    u8 Font[] = {
        0xF0, 0x90, 0x90, 0x90, 0xF0, // 0
        0x20, 0x60, 0x20, 0x20, 0x70, // 1
        0xF0, 0x10, 0xF0, 0x80, 0xF0, // 2
        0xF0, 0x10, 0xF0, 0x10, 0xF0, // 3
        0x90, 0x90, 0xF0, 0x10, 0x10, // 4
        0xF0, 0x80, 0xF0, 0x10, 0xF0, // 5
        0xF0, 0x80, 0xF0, 0x90, 0xF0, // 6
        0xF0, 0x10, 0x20, 0x40, 0x40, // 7
        0xF0, 0x90, 0xF0, 0x90, 0xF0, // 8
        0xF0, 0x90, 0xF0, 0x10, 0xF0, // 9
        0xF0, 0x90, 0xF0, 0x90, 0x90, // A
        0xE0, 0x90, 0xE0, 0x90, 0xE0, // B
        0xF0, 0x80, 0x80, 0x80, 0xF0, // C
        0xE0, 0x90, 0x90, 0x90, 0xE0, // D
        0xF0, 0x80, 0xF0, 0x80, 0xF0, // E
        0xF0, 0x80, 0xF0, 0x80, 0x80, // F
    };

    WriteToMemory(Memory, Font, ArrayCount(Font), FONT_ADDRESS);
}
    
#if 1
function void InputAudioCallback(void *Buffer, u32 Frames)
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
#endif

/*function void EmulatorUpdateAndRender(offscreen_buffer *Buffer, emulator_input *Input, emulator_config Config)*/
/*{*/
/*}*/

#if 1
void main(int ArgCount, char** ArgValues)
{
    cpu CPU = {};
    CPU.ProgramCounter = PC_START_ADDRESS;

    chip8 Chip8 = {};

    memory Memory = {};

    InitEmulator(&Chip8, &Memory);

    char *Filename = "Beep.ch8";
    int FileSize = GetFileLength(Filename);
    u8 *ROMData = LoadFileData(Filename, &FileSize);
    if(FileSize > 0 && ROMData)
    {
        WriteToMemory(&Memory, ROMData, FileSize, PC_START_ADDRESS);
    }
    
    InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "Chip8");
    
    InitAudioDevice();
    AudioStream Stream = {};
    if(IsAudioDeviceReady())
    {
        Stream = LoadAudioStream(44100, 16, 2);
        SetAudioStreamBufferSizeDefault(4096);
        SetAudioStreamCallback(Stream, InputAudioCallback);
    }

    f32 AccumulatorRenderTime = 0.0f;
    
    u32 CPUClockHz = 480;
    u32 TimingHz = 60;

    f32 InstructionsPerFrame = (f32)CPUClockHz/(f32)TimingHz;
    f32 TimingPeriod = 1.0f/(f32)TimingHz;
    
    f64 LastTime = GetTime();
    while(!WindowShouldClose())
    {
        f64 EndTime = GetTime();
        f32 DeltaTime = (f32)(EndTime - LastTime);
        LastTime = EndTime;

        AccumulatorRenderTime += DeltaTime;

        while(AccumulatorRenderTime > TimingPeriod)
        {
            // Input
            Chip8.Keypad[1] = IsKeyDown(KEY_ONE) ? 1 : 0;
            Chip8.Keypad[2] = IsKeyDown(KEY_TWO) ? 1 : 0;
            Chip8.Keypad[3] = IsKeyDown(KEY_THREE) ? 1 : 0;
            Chip8.Keypad[4] = IsKeyDown(KEY_Q) ? 1 : 0;
            Chip8.Keypad[5] = IsKeyDown(KEY_W) ? 1 : 0;
            Chip8.Keypad[6] = IsKeyDown(KEY_E) ? 1 : 0;
            Chip8.Keypad[7] = IsKeyDown(KEY_A) ? 1 : 0;
            Chip8.Keypad[8] = IsKeyDown(KEY_S) ? 1 : 0;
            Chip8.Keypad[9] = IsKeyDown(KEY_D) ? 1 : 0;
            Chip8.Keypad[0] = IsKeyDown(KEY_X) ? 1 : 0;
            Chip8.Keypad[10] = IsKeyDown(KEY_Z) ? 1 : 0;
            Chip8.Keypad[11] = IsKeyDown(KEY_C) ? 1 : 0;
            Chip8.Keypad[12] = IsKeyDown(KEY_FOUR) ? 1 : 0;
            Chip8.Keypad[13] = IsKeyDown(KEY_R) ? 1 : 0;
            Chip8.Keypad[14] = IsKeyDown(KEY_F) ? 1 : 0;
            Chip8.Keypad[15] = IsKeyDown(KEY_V) ? 1 : 0;

            for(s32 InstructionCount = 0; InstructionCount < InstructionsPerFrame; InstructionCount++)
            {
                Cycle(&CPU, &Chip8, &Memory);
            }

            if(Chip8.DelayTimer > 0)
            {
                Chip8.DelayTimer--;
            }

            if(Chip8.SoundTimer > 0)
            {
                Chip8.SoundTimer--;
                PlayAudioStream(Stream);
            }
            else
            {
                IsAudioStreamPlaying(Stream);
                StopAudioStream(Stream);
            }

            s32 PixelSize = 10;
            s32 ScreenWidth = DISPLAY_WIDTH*PixelSize;
            s32 ScreenHeight = DISPLAY_HEIGHT*PixelSize;

            BeginDrawing();
            ClearBackground(GRAY);

            u8 *Row = (u8*)Chip8.Display; 

            for(u8 Y = 0; Y < DISPLAY_HEIGHT; Y++)
            {
                for(u8 X = 0; X < DISPLAY_WIDTH; X++)
                {
                    u8 Value = (u8)Chip8.Display[Y*DISPLAY_WIDTH + X];
                    Color Pixel = BLACK;
                    if(Value == 1)
                    {
                        Pixel = RED;
                    }

                    s32 MinX = X * PixelSize;
                    s32 MinY = Y * PixelSize;
                    s32 MaxX = MinX + PixelSize;
                    s32 MaxY = MinY + PixelSize;
                    DrawRectangle(MinX, MinY, MaxX, MaxY, Pixel);
                }
            }

            DrawRectangle(DISPLAY_WIDTH*PixelSize, 0, WINDOW_WIDTH, WINDOW_HEIGHT, WHITE);
            DrawRectangle(0, DISPLAY_HEIGHT*PixelSize, DISPLAY_WIDTH*PixelSize, WINDOW_HEIGHT, WHITE);

            EndDrawing();

            AccumulatorRenderTime -= TimingPeriod;
        }
    }

    CloseAudioDevice();
}
#endif
