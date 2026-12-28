#include "stdlib.h"
#include "math.h"

#include "raylib.h"
#include "chip8_emulator.h"
#include "chip8_emulator.c"

#define RAYGUI_IMPLEMENTATION
#include "raygui.h"

/*
 * TODO(samuel):
 * - Configurations
 *   - Chip8 quirks
 *   - Audio Volume
 *   - Change resolution
 *   - Control CPU clock speed
 *   - Show debug info
 * - Super Chip8 Mode???
*/

// TODO(samuel): Move to chip8_state
global f32 tSine = 0.0f;

// Platform
//  - Audio
//  - Buffer
//  - Timing
//  - Input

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
        s16 SampleValue = (s16)(SineValue*5000);

        *Data++ = SampleValue;
        *Data++ = SampleValue;

        tSine += 2.0f*PI*1.0f/(f32)WavePeriod;
        if(tSine > 2.0f*PI)
        {
            tSine -= 2.0f*PI;
        }
    }
}

internal void LoadFile(chip8_state *State, chip8_emulator *Emulator, chip8_memory *Memory, RenderTexture2D Target)
{
    FilePathList DropedFiles = {0};
    
    if(State->ROM)
    {
        TraceLog(LOG_WARNING, "unload");
        UninitializeEmulator(Emulator, Memory, Target);
        State->ROM = 0;
        State->LoadedFile = "";
    }

    DropedFiles = LoadDroppedFiles();
    char *Filename = DropedFiles.paths[0];
    if(IsFileExtension(Filename, ".ch8"))
    {
        State->LoadedFile = Filename;
        State->LoadedFilename = GetFileName(Filename);

        if(!State->ROM)
        {
            LoadROMIntoMemory(State, Memory);
            InitializeEmulator(Emulator, Memory);
            State->IsRunning = true;
            TraceLog(LOG_WARNING, "load");
        }
    }
    
    UnloadDroppedFiles(DropedFiles);
}

int main()
{
    char *WindowTitle = "Choc8";
    int Width = SCREEN_WIDTH;
    int Height = SCREEN_HEIGHT;
    InitWindow(Width, Height, WindowTitle);

    RenderTexture2D DisplayTarget = LoadRenderTexture(Width, Height); 

    chip8_state State = {0};
    State.LoadedFilename = " - No ROM loaded";
    chip8_emulator Emulator = {0};
    chip8_memory Memory = {0};
    
    chip8_cpu CPU = {0};
    CPU.ClockHz = 540;
    CPU.TimingHz = 60;
    CPU.InstructionsPerFrame = (f32)CPU.ClockHz/(f32)CPU.TimingHz;
    CPU.TimingPeriod = 1.0f/(f32)CPU.TimingHz;
    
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
        if(IsFileDropped())
        {
            State.IsRunning = false;
            LoadFile(&State, &Emulator, &Memory, DisplayTarget);

            SetWindowTitle(State.LoadedFilename);
        }

        if(IsKeyPressed(KEY_P))
        {
            State.IsRunning = !State.IsRunning;
        }
        
        if(State.IsRunning)
        {
            f64 EndTime = GetTime();
            f32 DeltaTime = (f32)(EndTime - LastTime);
            LastTime = EndTime;

            AccumulatorRenderTime += DeltaTime;

            while(AccumulatorRenderTime > CPU.TimingPeriod)
            {
                // EmulatorUpdateAndRender(Rectangle Buffer, AudioStream Audio);
                EmulatorUpdateAndRender(DisplayTarget, &Emulator, &Memory, &CPU, &Audio);
                
                AccumulatorRenderTime -= CPU.TimingPeriod;
            }
        }

        BeginDrawing();
        ClearBackground(RAYWHITE);
        
        Rectangle DisplaySource = {0.0f, 0.0f, (float)DisplayTarget.texture.width, (float)-DisplayTarget.texture.height};
        Rectangle DisplayDest = {0.0f, 0.0f, (float)DisplayTarget.texture.width, (float)DisplayTarget.texture.height};
        DrawTexturePro(DisplayTarget.texture, DisplaySource, DisplayDest, (Vector2){0, 0}, 0.0f, WHITE);
        
        EndDrawing();
    }

    CloseAudioDevice();
    CloseWindow();

    return 0;
}
