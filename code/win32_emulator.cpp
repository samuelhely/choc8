/*
* A basic TODO list for running the emulator
*  - Keyboard input
*  - Sound
*  - Graphics
*  - Timing
*  - Basic controls (buttons, checkboxes, etc)
*  - Load files
*  - Emulator configurations
*/

#include "windows.h"
#include "audioclient.h"
#include "audiopolicy.h"
#include "mmdeviceapi.h"
#include "shobjidl_core.h"

#include <stdio.h>
#include <stdint.h>
#include <assert.h>
#include <math.h>
#include <mbstring.h>

#include "win32_emulator.h"
#include "chip8.cpp"

global b32 GlobalRunning;

global s32 DisplayWidth;
global s32 DisplayHeight;
global s32 WindowWidth;
global s32 WindowHeight;
global s64 GlobalPerfFrequency;

global win32_offscreen_buffer GlobalBuffer;
global read_file_result EmulatorROM;

#define PI32 3.14159265f

function win32_init_audio_result Win32InitializeAudio()
{
    win32_init_audio_result AudioResult = {};
    HRESULT Result;

    IMMDevice *Device = 0;
    IMMDeviceEnumerator *DeviceEnumerator = 0;

    Result = CoCreateInstance(__uuidof(MMDeviceEnumerator), 0, CLSCTX_ALL, 
                              __uuidof(IMMDeviceEnumerator),
                              (void**)&DeviceEnumerator);
    assert(Result == S_OK);

    Result = DeviceEnumerator->GetDefaultAudioEndpoint(eRender, eConsole, &Device);
    assert(Result == S_OK);

    Result = Device->Activate(__uuidof(IAudioClient), CLSCTX_ALL, 0, 
                              (void**)&AudioResult.Client);
    assert(Result == S_OK);

    WAVEFORMATEX WaveFormat = {};
    WaveFormat.wFormatTag = WAVE_FORMAT_PCM;
    WaveFormat.nChannels = 2;
    WaveFormat.nSamplesPerSec = 48000;
    WaveFormat.wBitsPerSample = 16;
    WaveFormat.nBlockAlign = WaveFormat.nChannels*(WaveFormat.wBitsPerSample/8);
    WaveFormat.nAvgBytesPerSec = WaveFormat.nSamplesPerSec*WaveFormat.nBlockAlign;
    WaveFormat.cbSize = 0;
    
    WAVEFORMATEX *WaveFormatMatch = 0;
    Result = AudioResult.Client->IsFormatSupported(AUDCLNT_SHAREMODE_SHARED, &WaveFormat, &WaveFormatMatch);
    assert(Result == S_OK);

    /*WAVEFORMATEX *WaveFormat = 0;*/
    /*Result = AudioResult.Client->GetMixFormat(&WaveFormat);*/
    /*assert(Result == S_OK);*/

    AudioResult.SamplesPerSecond = WaveFormat.nSamplesPerSec;
    AudioResult.BytesPerSample = WaveFormat.wBitsPerSample/8;

    Result = AudioResult.Client->GetDevicePeriod(&AudioResult.DefaultPeriod, &AudioResult.MinimumPeriod);
    assert(Result == S_OK);

    Result = AudioResult.Client->Initialize(AUDCLNT_SHAREMODE_SHARED, 0, 
                                            AudioResult.MinimumPeriod, 0, &WaveFormat, 0);
    assert(Result == S_OK);

    Result = AudioResult.Client->GetBufferSize(&AudioResult.BufferSize);
    assert(Result == S_OK);

    Result = AudioResult.Client->GetService(__uuidof(IAudioRenderClient), (void**)&AudioResult.RenderClient);
    assert(Result == S_OK);

    return AudioResult;
}

function win32_window_dimension Win32GetWindowDimension(HWND Window)
{
    win32_window_dimension Result = {0};
    
    RECT Rect;
    if(GetClientRect(Window, &Rect))
    {
        Result.Width = Rect.right - Rect.left;
        Result.Height = Rect.bottom - Rect.top;
    }

    return Result;
}

function void RenderGradient(win32_offscreen_buffer *Buffer)
{
    u8 *Row = (u8*)Buffer->Memory;
    for(s32 Y = 0; Y < Buffer->Height; Y++)
    {
        u32 *Pixel = (u32*)Row;
        for(s32 X = 0; X < Buffer->Width; X++)
        {
            // AARRBBGG
            *Pixel++ = 0x0000FFFF;
        }

        Row += Buffer->Pitch;
    }
}

function void Win32ResizeWindow(win32_offscreen_buffer *Buffer, int Width, int Height)
{
    if(Buffer->Memory)
    {
        VirtualFree(Buffer->Memory, 0, MEM_RELEASE);
    }

    Buffer->Width = Width;
    Buffer->Height = Height;

    Buffer->BitmapInfo.bmiHeader.biSize = sizeof(Buffer->BitmapInfo.bmiHeader);
    Buffer->BitmapInfo.bmiHeader.biWidth = Buffer->Width;
    Buffer->BitmapInfo.bmiHeader.biHeight = -Buffer->Height;
    Buffer->BitmapInfo.bmiHeader.biPlanes = 1;
    Buffer->BitmapInfo.bmiHeader.biBitCount = 32;
    Buffer->BitmapInfo.bmiHeader.biCompression = BI_RGB;

    Buffer->BytesPerPixel = 4;
    Buffer->Pitch = Buffer->Width*Buffer->BytesPerPixel;

    u32 MemorySize = (Buffer->Width*Buffer->Height)*Buffer->BytesPerPixel;

    Buffer->Memory = VirtualAlloc(0, MemorySize, MEM_RESERVE|MEM_COMMIT, PAGE_READWRITE);
}

function void Win32UpdateWindow(win32_offscreen_buffer *Buffer, HDC DeviceContext, 
                                int X, int Y, int Width, int Height)
{
    StretchDIBits(DeviceContext,
                  X, Y, Width, Height,
                  X, Y, Width, Height,
                  Buffer->Memory, &Buffer->BitmapInfo,
                  DIB_RGB_COLORS, SRCCOPY);
}

function void Win32ProcessKeyboardAndMessages(gamepad *Gamepad, HWND Window, MSG Message)
{
    if(PeekMessageA(&Message, Window, 0, 0, PM_REMOVE) != 0)
    {
        if(Message.message == WM_QUIT)
        {
            GlobalRunning = 0;
        }

        switch(Message.message)
        {
            case WM_KEYDOWN:
            case WM_KEYUP:
            case WM_SYSKEYDOWN:
            case WM_SYSKEYUP:
            {
                u32 VKCode = (u32)Message.wParam;
                b32 WasDown = ((Message.lParam & (1 << 30)) == 1);
                b32 IsDown = ((Message.lParam & (1 << 31)) == 0);

                if (VKCode == '1')
                {
                    Gamepad->One.IsPressed = (WasDown != IsDown);
                }
                else if (VKCode == '2')
                {
                    Gamepad->Two.IsPressed = (WasDown != IsDown);
                }
                else if (VKCode == '3')
                {
                    Gamepad->Three.IsPressed = (WasDown != IsDown);
                }
                else if (VKCode == '4')
                {
                    Gamepad->C.IsPressed = (WasDown != IsDown);
                }
                else if (VKCode == 'Q')
                {
                    Gamepad->Four.IsPressed = (WasDown != IsDown);
                }
                else if (VKCode == 'W')
                {
                    Gamepad->Five.IsPressed = (WasDown != IsDown);
                }
                else if (VKCode == 'E')
                {
                    Gamepad->Six.IsPressed = (WasDown != IsDown);
                }
                else if (VKCode == 'R')
                {
                    Gamepad->D.IsPressed = (WasDown != IsDown);
                }
                else if (VKCode == 'A')
                {
                    Gamepad->Seven.IsPressed = (WasDown != IsDown);
                }
                else if (VKCode == 'S')
                {
                    Gamepad->Eight.IsPressed = (WasDown != IsDown);
                }
                else if (VKCode == 'D')
                {
                    Gamepad->Nine.IsPressed = (WasDown != IsDown);
                }
                else if (VKCode == 'F')
                {
                    Gamepad->E.IsPressed = (WasDown != IsDown);
                }
                else if (VKCode == 'Z')
                {
                    Gamepad->A.IsPressed = (WasDown != IsDown);
                }
                else if (VKCode == 'X')
                {
                    Gamepad->Zero.IsPressed = (WasDown != IsDown);
                }
                else if (VKCode == 'C')
                {
                    Gamepad->B.IsPressed = (WasDown != IsDown);
                }
                else if (VKCode == 'V')
                {
                    Gamepad->F.IsPressed = (WasDown != IsDown);
                }
            } break;

            default:
            {
                TranslateMessage(&Message);
                DispatchMessage(&Message);
            } break;
        }
    }
}

function read_file_result Win32ReadEntireFile(char *Filename)
{
    read_file_result Result = {};

    HANDLE Handle = CreateFileA(Filename, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
    if(Handle != INVALID_HANDLE_VALUE)
    {
        LARGE_INTEGER FileSizeResult;
        if(GetFileSizeEx(Handle, &FileSizeResult))
        {
            DWORD BytesRead;
            u32 FileSize = (u32)FileSizeResult.QuadPart;
            Result.Contents = VirtualAlloc(0, FileSize, MEM_RESERVE|MEM_COMMIT, PAGE_READWRITE);
            if(ReadFile(Handle, Result.Contents, FileSize, &BytesRead, 0) && BytesRead == FileSize)
            {
                Result.Size = FileSize;
            }
            else
            {
                if(Result.Contents)
                {
                    VirtualFree(Result.Contents, 0, MEM_RELEASE);
                    Result.Contents = 0;
                }
            }
        }

        CloseHandle(Handle);
    }

    return Result;
}

function char *Win32ConvertString(wchar_t *String)
{
    size_t StringSize = wcslen(String) + 1;

    size_t NewStringSize = StringSize * 2;
    char *NewString = new char[NewStringSize];

    size_t ConvertedChars = 0;

    wcstombs_s(&ConvertedChars, NewString, NewStringSize, String, _TRUNCATE);

    return NewString;
}

function LRESULT WindowsMessages(HWND Window, UINT Message, WPARAM WParam, LPARAM LParam)
{
#define ID_OPEN 0001
#define ID_CLOSE 0002

    LRESULT Result = 0;
    switch(Message)
    {
        case WM_CREATE:
        {
            OutputDebugStringA("Application created\n");
#if 1
            // Button example
            HWND OpenFileButton = CreateWindow("BUTTON", "SELECT ROM",
                                               WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON,
                                               720, 20, 100, 30,
                                               Window, (HMENU)ID_OPEN, (HINSTANCE)GetWindowLongPtr(Window, GWLP_HINSTANCE), 0);
            
            HWND Test = CreateWindow("BUTTON", "OK",
                                     WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON,
                                     850, 20, 100, 30,
                                     Window, (HMENU)ID_CLOSE, (HINSTANCE)GetWindowLongPtr(Window, GWLP_HINSTANCE), 0);

            SendMessage(OpenFileButton, BN_CLICKED, WParam, LParam);
#endif

        } break;
        
        case WM_COMMAND:
        {
            switch(LOWORD(WParam))
            {
                case ID_OPEN:
                {
                    OutputDebugStringA("Open File\n");

                    HRESULT Result;
                    IFileOpenDialog *OpenFile;
                    Result = CoCreateInstance(CLSID_FileOpenDialog, 0, CLSCTX_ALL,
                                              IID_IFileOpenDialog, (void**)(&OpenFile));

                    if(Result == S_OK)
                    {
                        if(OpenFile->Show(0) == S_OK)
                        {
                            IShellItem *ItemResult;
                            if(OpenFile->GetResult(&ItemResult) == S_OK)
                            {
                                PWSTR Filename;
                                ItemResult->GetDisplayName(SIGDN_FILESYSPATH, &Filename);
                                ItemResult->Release();

                                char *ConvertedFilename = Win32ConvertString(Filename);

                                EmulatorROM = Win32ReadEntireFile(ConvertedFilename);
                            }
                        }
                    }

                    OpenFile->Release();
                    CoUninitialize();

                } break;
                
                case ID_CLOSE:
                {
                    OutputDebugStringA("Close File\n");
                } break;
            }
        } break;

        case WM_SIZE:
        {
        } break;

        case WM_CLOSE:
        {
            GlobalRunning = false;
        } break;

        case WM_QUIT:
        {
            GlobalRunning = false;
        } break;

        case WM_PAINT:
        {
            PAINTSTRUCT Paint = {0};
            HDC DeviceContext = BeginPaint(Window, &Paint);

            Rectangle(DeviceContext, 0, 0, GlobalBuffer.Width + 2, GlobalBuffer.Height + 2);

            win32_window_dimension ClientWindow = Win32GetWindowDimension(Window);
            Win32UpdateWindow(&GlobalBuffer, DeviceContext, 1, 1, GlobalBuffer.Width, GlobalBuffer.Height);
            EndPaint(Window, &Paint);
        } break;

        case WM_KEYDOWN:
        case WM_KEYUP:
        case WM_SYSKEYDOWN:
        case WM_SYSKEYUP:
        {
            OutputDebugStringA("Don't go through this path\n");
        } break;

        default:
        {
            Result = DefWindowProc(Window, Message, WParam, LParam);
        }
    }
    return Result;
}

inline LARGE_INTEGER Win32GetPerfCounter()
{
    LARGE_INTEGER Result;
    QueryPerformanceCounter(&Result);

    return Result;
}
           
inline f32 Win32GetSecondsElapsed(LARGE_INTEGER Start, LARGE_INTEGER End)
{
    f32 Result = (((f32)(End.QuadPart - Start.QuadPart)) / (f32)GlobalPerfFrequency);
    
    return Result;
}

int WINAPI wWinMain(HINSTANCE Instance, HINSTANCE PrevInstance, PWSTR CmdLine, int CmdShow)
{
    LARGE_INTEGER PerformanceFrequencyResult;
    QueryPerformanceFrequency(&PerformanceFrequencyResult);
    GlobalPerfFrequency = PerformanceFrequencyResult.QuadPart;

    DisplayWidth = 640;
    DisplayHeight = 320;

    WindowWidth = 1280;
    WindowHeight = 720;
    Win32ResizeWindow(&GlobalBuffer, DisplayWidth, DisplayHeight);

    s32 TargetUpdateHZ = 60;
    f32 TargetSecondsPerFrame = 1.0f/(f32)TargetUpdateHZ;

    char *WindowClassName = "Chip8ClassName";

    WNDCLASSEXA WindowClass = {0};
    WindowClass.cbSize = sizeof(WindowClass);
    WindowClass.style = CS_HREDRAW|CS_VREDRAW;
    WindowClass.lpfnWndProc = WindowsMessages;
    WindowClass.hInstance = Instance;
    //WindowClass.hIcon;
    //WindowClass.hCursor;
    //WindowClass.hbrBackground;
    WindowClass.lpszMenuName = "Chip8_emulator";
    WindowClass.lpszClassName = WindowClassName;
    //WindowClass.hIconSm;
    
    RegisterClassExA(&WindowClass);

    HWND Window = CreateWindowExA(0, WindowClassName, "Chip8 Emulator", 
                                  WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX|WS_MAXIMIZEBOX|WS_VISIBLE, 
                                  CW_USEDEFAULT, CW_USEDEFAULT,
                                  CW_USEDEFAULT, CW_USEDEFAULT,
                                  0, 0, Instance, 0);

    if(Window)
    {
        MSG Message = {0};
        GlobalRunning = true;

        gamepad Gamepad = {0};

        win32_init_audio_result Audio = Win32InitializeAudio();
        u8 *AudioBuffer;
        s32 ToneHz = 261;
        s16 ToneVolume = 3000;
        s32 WavePeriod = Audio.SamplesPerSecond/ToneHz;
        s32 HalfWavePeriod = WavePeriod/2;
        f32 tSine = 0.0f;
        
        Audio.RenderClient->GetBuffer(Audio.BufferSize, &AudioBuffer);
        Audio.RenderClient->ReleaseBuffer(Audio.BufferSize, 0);
        Audio.Client->Start();

        LARGE_INTEGER LastCounter = Win32GetPerfCounter();
        while(GlobalRunning)
        {
            Win32ProcessKeyboardAndMessages(&Gamepad, Window, Message);

            RenderGradient(&GlobalBuffer);

            // Audio
            u32 RemainingBufferSize;
            if(SUCCEEDED(Audio.Client->GetCurrentPadding(&RemainingBufferSize)))
            {
                u32 AvailableBufferSize = Audio.BufferSize - RemainingBufferSize;
                if(SUCCEEDED(Audio.RenderClient->GetBuffer(AvailableBufferSize, &AudioBuffer)))
                {
                    s16 *SampleOut = (s16*)AudioBuffer;
                    for(u32 SampleIndex = 0; SampleIndex < AvailableBufferSize; ++SampleIndex)
                    {
                        f32 SineValue = sinf(tSine);
                        s16 SampleValue = (s16)(SineValue*ToneVolume);
                        *SampleOut++ = SampleValue;
                        *SampleOut++ = SampleValue;

                        tSine += 2.0f*PI32 * 1.0f/(f32)WavePeriod;
                        if(tSine > 2.0f*PI32)
                        {
                            tSine -= 2.0f*PI32;
                        }
                    }
                    
                    Audio.RenderClient->ReleaseBuffer(AvailableBufferSize, 0);
                }
            }
            
            LARGE_INTEGER WorkCounter = Win32GetPerfCounter();
            f32 SecondsElapsedForWork = Win32GetSecondsElapsed(LastCounter, WorkCounter);

            f32 SecondsElapsedForFrame = SecondsElapsedForWork;
            if(SecondsElapsedForFrame < TargetSecondsPerFrame)
            {
                /*DWORD SleepMS = (DWORD)(1000.0f*(TargetSecondsPerFrame - SecondsElapsedForFrame));*/
                /*if(SleepMS > 0)*/
                /*{*/
                /*    Sleep(SleepMS);*/
                /*}*/

                while(SecondsElapsedForFrame < TargetSecondsPerFrame)
                {
                    SecondsElapsedForFrame = Win32GetSecondsElapsed(LastCounter, Win32GetPerfCounter());
                }
            }
            else
            {
                OutputDebugStringA("MISSED FRAME\n");
            }
            
            // Graphics 
            HDC DeviceContext = GetDC(Window);
            win32_window_dimension ClientWindow = Win32GetWindowDimension(Window);
            Win32UpdateWindow(&GlobalBuffer, DeviceContext, 1, 1, GlobalBuffer.Width, GlobalBuffer.Height);
            ReleaseDC(Window, DeviceContext);

#if 0
            f32 MSPerFrame = 1000.0f*Win32GetSecondsElapsed(LastCounter, Win32GetPerfCounter());
            f32 FPS = 1000.0f/MSPerFrame; //(f32)GlobalPerfFrequency/(f32)LastCounter;
            char Buffer[256];
            _sprintf_p(Buffer, sizeof(Buffer), "MS/Frame:%.2f FPS:%.2f\n", MSPerFrame, FPS);
            OutputDebugStringA(Buffer);
#endif

            LARGE_INTEGER EndCounter = Win32GetPerfCounter();
            LastCounter = EndCounter;
        }
        
        Audio.Client->Stop();
    }
    else
    {
        //TODO(samuel): Logging
    }

    return 0;
}
