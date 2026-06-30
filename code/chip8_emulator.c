internal u8 ReadMemory(chip8_memory *Memory, u32 Address)
{
    Assert(Address < ArrayCount(Memory->Data));
    u8 Result = Memory->Data[Address];
    return Result;
}

internal void WriteToMemory(chip8_memory *Memory, u8 *Data, size_t Size, u32 BaseAddress)
{
    Assert(BaseAddress < ArrayCount(Memory->Data));
    Assert(Size < ArrayCount(Memory->Data));

    for (u32 DataIndex = 0; DataIndex < Size; ++DataIndex)
    {
        Memory->Data[BaseAddress + DataIndex] = Data[DataIndex];
    }
}

internal void StackPush(chip8_emulator *Emulator, u16 Address)
{
    // NOTE(samuel): Check stack overflow
    Assert(Emulator->StackPointer <= STACK_SIZE);

    Emulator->Stack[Emulator->StackPointer++] = Address;
}

internal u16 StackPop(chip8_emulator *Emulator)
{
    Emulator->StackPointer--;

    Assert(Emulator->StackPointer >= 0);

    return Emulator->Stack[Emulator->StackPointer];
}

internal void Operations(chip8_emulator *Emulator, u8 VX, u8 VY, u8 N4)
{
    // NOTE(samuel): Logical and arithmetics operations.
    switch(N4)
    {
        case 0x0 :
        {
            Emulator->Registers[VX] = Emulator->Registers[VY];
        } break;

        case 0x1 :
        {
            Emulator->Registers[VX] |= Emulator->Registers[VY];
            Emulator->Registers[0xF] = 0;
        } break;

        case 0x2 :
        {
            Emulator->Registers[VX] &= Emulator->Registers[VY];
            Emulator->Registers[0xF] = 0;
        } break;

        case 0x3 :
        {
            Emulator->Registers[VX] ^= Emulator->Registers[VY];
            Emulator->Registers[0xF] = 0;
        } break;

        case 0x4 :
        {
            u8 Flag = ((Emulator->Registers[VX] + Emulator->Registers[VY]) > 0xFF);
            Emulator->Registers[VX] += Emulator->Registers[VY];
            Emulator->Registers[0xF] = Flag;
        } break;

        case 0x5 :
        {
            u8 Flag = (Emulator->Registers[VX] >= Emulator->Registers[VY]);
            Emulator->Registers[VX] -= Emulator->Registers[VY];
            Emulator->Registers[0xF] = Flag;
        } break;

        case 0x6 :
        {
            u8 Value = (u8)((Emulator->Registers[VX] & 0x1) > 0);
            Emulator->Registers[VX] = Emulator->Registers[VY] >> 1;
            Emulator->Registers[0xF] = Value;
        } break;

        case 0x7 :
        {
            u8 Flag = (Emulator->Registers[VY] >= Emulator->Registers[VX]);
            Emulator->Registers[VX] = (Emulator->Registers[VY] - Emulator->Registers[VX]);
            Emulator->Registers[0xF] = Flag;
        } break;

        case 0xE :
        {
            u8 Value = (u8)((Emulator->Registers[VX] & (0x1 << 7)) > 0);
            Emulator->Registers[VX] = Emulator->Registers[VY] << 1;
            Emulator->Registers[0xF] = Value;
        } break;
    }
}

internal void Draw(chip8_emulator *Emulator, chip8_memory *Memory, u8 VX, u8 VY, u8 N4)
{
    u8 NumRows = N4;

    u8 X = Emulator->Registers[VX] % DISPLAY_WIDTH;
    u8 Y = Emulator->Registers[VY] % DISPLAY_HEIGHT;

    Emulator->Registers[0xF] = 0;

    for(s32 Row = 0; Row < NumRows; Row++)
    {
        u8 Sprite = ReadMemory(Memory, Emulator->IndexRegister + Row);

        if((Y + Row) > DISPLAY_HEIGHT)
        {
            break;
        }

        for(s32 Bit = 0; Bit < 8; Bit++)
        {
            if((X + Bit) > DISPLAY_WIDTH)
            {
                break;
            }

            u8 Pixel = (Sprite & (0x80 >> Bit)) >> (7 - Bit);
            u8 *DisplayValue = &Emulator->Display[(Y + Row)*DISPLAY_WIDTH + (X + Bit)];

            if(Pixel && *DisplayValue)
            {
                Emulator->Registers[0xF] = 1;
            }

            *DisplayValue ^= Pixel;
        }
    }
}

internal void KeyPress(chip8_emulator *Emulator, u8 VX, u8 NN)
{
    switch(NN)
    {
        case 0x9E :
        {
            if(Emulator->Keypad[Emulator->Registers[VX]])
            {
                Emulator->ProgramCounter += 2;
            }
        } break;

        case 0xA1 :
        {
            if(!Emulator->Keypad[Emulator->Registers[VX]])
            {
                Emulator->ProgramCounter += 2;
            }
        } break;
    }
}

internal void Misc(chip8_emulator *Emulator, chip8_memory *Memory, u8 VX, u8 NN)
{
    switch(NN)
    {
        case 0x07 :
        {
            Emulator->Registers[VX] = Emulator->DelayTimer;
        } break;

        case 0x0A :
        {
            for(u8 KeypadIndex = 0; KeypadIndex < KEYPAD_SIZE; KeypadIndex++)
            {
                if(Emulator->Keypad[KeypadIndex])
                {
                    Emulator->Registers[VX] = KeypadIndex;
                    return;
                }
            }

            Emulator->ProgramCounter -= 2;
        } break;

        case 0x15 :
        {
            Emulator->DelayTimer = Emulator->Registers[VX];
        } break;

        case 0x18 :
        {
            Emulator->SoundTimer = Emulator->Registers[VX];
        } break;

        case 0x1E :
        {
            // TODO(samuel): Is this a quirk?
            if((Emulator->IndexRegister + Emulator->Registers[VX]) > 0xFFF)
            {
                Emulator->Registers[0xF] = 1;
            }

            Emulator->IndexRegister += Emulator->Registers[VX];
        } break;

        case 0x29 :
        {
            u8 FontSize = 5;
            Emulator->IndexRegister = (u8)(FONT_ADDRESS + Emulator->Registers[VX]*FontSize);
        } break;

        case 0x33 :
        {
            u8 Value = Emulator->Registers[VX];
            u8 Data[] = {
                (u8)(Value / 100),
                (u8)((Value / 10) % 10),
                (u8)(Value % 10)
            };
            WriteToMemory(Memory, Data, ArrayCount(Data), Emulator->IndexRegister);
            //Memory[Emulator->IndexRegister + 0] = (u8)(Value / 100);
            //Memory[Emulator->IndexRegister + 1] = (u8)((Value / 10) % 10);
            //Memory[Emulator->IndexRegister + 2] = (u8)(Value % 10);
        } break;

        case 0x55 :
        {
            // TODO(samuel): Implement quirks
            for(u8 Index = 0; Index <= VX; Index++)
            {
                WriteToMemory(Memory, &Emulator->Registers[Index], sizeof(u8), Emulator->IndexRegister++);
                //Memory[Emulator->IndexRegister++] = Emulator->Registers[Index];
            }
            //Emulator->IndexRegister++;
        } break;

        case 0x65 :
        {
            // TODO(samuel): Implement quirks
            for(u8 Index = 0; Index <= VX; Index++)
            {
                Emulator->Registers[Index] = ReadMemory(Memory, Emulator->IndexRegister++);
                //Emulator->Registers[Index] = Memory[Emulator->IndexRegister++];
            }
            //Emulator->IndexRegister++;
        } break;
    }
}

internal void Cycle(chip8_emulator *Emulator, chip8_memory *Memory)
{
    // Fetching
    u16 OpCode = (u16)(((u16)ReadMemory(Memory, Emulator->ProgramCounter) << 8) | ReadMemory(Memory, Emulator->ProgramCounter + 1));
    if(OpCode)
    {
        Emulator->ProgramCounter += 2;
    }

    // NOTE(samuel): Separate by nimbles
    u8 N1 = (u8)((OpCode & 0xF000) >> 12);
    u8 VX = (u8)((OpCode & 0x0F00) >> 8);
    u8 VY = (u8)((OpCode & 0x00F0) >> 4);
    u8 N4 = (u8)((OpCode & 0x000F) >> 0);

    u8 NN = (u8)(OpCode & 0x00FF);
    u16 NNN = (OpCode & 0x0FFF);

    switch(N1)
    {
        case 0x0 :
        {
            if(OpCode == 0x00E0)
            {
                // NOTE(samuel): Clear the display
                for(u32 ScreenIndex = 0; ScreenIndex < ArrayCount(Emulator->Display); ScreenIndex++)
                {
                    Emulator->Display[ScreenIndex] = 0;
                }
            }
            else if(OpCode == 0x00EE)
            {
                Emulator->ProgramCounter = StackPop(Emulator);
            }
        } break;

        case 0x1 :
        {
            u16 Address = NNN;
            Emulator->ProgramCounter = Address;
        } break;

        case 0x2 :
        {
            StackPush(Emulator, Emulator->ProgramCounter);

            u16 Address = NNN;
            Emulator->ProgramCounter = Address;
        } break;

        case 0x3 :
        {
            u8 Value = NN;

            if(Emulator->Registers[VX] == Value)
            {
                Emulator->ProgramCounter += 2;
            }
        } break;

        case 0x4 :
        {
            u8 Value = NN;

            if(Emulator->Registers[VX] != Value)
            {
                Emulator->ProgramCounter += 2;
            }
        } break;

        case 0x5 :
        {
            if(Emulator->Registers[VX] == Emulator->Registers[VY])
            {
                Emulator->ProgramCounter += 2;
            }
        } break;

        case 0x6 :
        {
            u8 Value = NN;

            Emulator->Registers[VX] = Value;
        } break;

        case 0x7 :
        {
            u8 Value = NN;

            Emulator->Registers[VX] += Value;
        } break;

        case 0x8 :
        {
            Operations(Emulator, VX, VY, N4);
        } break;

        case 0x9 :
        {
            if(Emulator->Registers[VX] != Emulator->Registers[VY])
            {
                Emulator->ProgramCounter += 2;
            }
        } break;

        case 0xA :
        {
            u16 Value = NNN;
            Emulator->IndexRegister = Value;
        } break;

        case 0xB :
        {
            u16 Value = NNN;
            Emulator->ProgramCounter = (u16)(Value + Emulator->Registers[0]);
        } break;

        case 0xC :
        {
            u8 Rand = (u8)rand();
            u8 Value = NN;
            Emulator->Registers[VX] = (u8)(Rand & Value);
        } break;

        case 0xD :
        {
            Draw(Emulator, Memory, VX, VY, N4);
        } break;

        case 0xE :
        {
            KeyPress(Emulator, VX, NN);
        } break;

        case 0xF :
        {
            Misc(Emulator, Memory, VX, NN);
        } break;
    }
}

internal void InitializeEmulator(chip8_emulator *Emulator, chip8_memory *Memory)
{
    Emulator->DelayTimer = 0;
    Emulator->SoundTimer = 0;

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

    // NOTE(samuel): Pointer to the program counter start address
    Emulator->ProgramCounter = PC_START_ADDRESS;
}

internal void LoadROMIntoMemory(chip8_state *State, chip8_memory *Memory, char *Filename)
{
    s32 Filesize = GetFileLength(Filename);
    State->ROM = LoadFileData(Filename, &Filesize);
    if(Filesize > 0 && State->ROM)
    {
        WriteToMemory(Memory, State->ROM, Filesize, PC_START_ADDRESS);
    }
}

internal void DrawDisplay(chip8_emulator *Emulator, int OffsetX, int OffsetY, int Width, int Height)
{
    s32 PixelSizeX = Width/DISPLAY_WIDTH;
    s32 PixelSizeY = Height/DISPLAY_HEIGHT;

    for(s32 Y = 0; Y < DISPLAY_HEIGHT; ++Y)
    {
        for(s32 X = 0; X < DISPLAY_WIDTH; ++X)
        {
            Color Pixel = BLACK;
            
            u8 Value = Emulator->Display[Y*DISPLAY_WIDTH + X];
            if(Value == 1)
            {
                Pixel = RED;
            }

            s32 ScreenX = X * PixelSizeX + OffsetX;
            s32 ScreenY = Y * PixelSizeY + OffsetY;

            DrawRectangle(ScreenX, ScreenY, PixelSizeX, PixelSizeY, Pixel);
        }
    }
}

internal void EmulatorUpdateAndRender(chip8_emulator *Emulator, chip8_memory *Memory, chip8_cpu *CPU)
{
    // Input
    Emulator->Keypad[1] = IsKeyDown(KEY_ONE) ? 1 : 0;
    Emulator->Keypad[2] = IsKeyDown(KEY_TWO) ? 1 : 0;
    Emulator->Keypad[3] = IsKeyDown(KEY_THREE) ? 1 : 0;
    Emulator->Keypad[4] = IsKeyDown(KEY_Q) ? 1 : 0;
    Emulator->Keypad[5] = IsKeyDown(KEY_W) ? 1 : 0;
    Emulator->Keypad[6] = IsKeyDown(KEY_E) ? 1 : 0;
    Emulator->Keypad[7] = IsKeyDown(KEY_A) ? 1 : 0;
    Emulator->Keypad[8] = IsKeyDown(KEY_S) ? 1 : 0;
    Emulator->Keypad[9] = IsKeyDown(KEY_D) ? 1 : 0;
    Emulator->Keypad[0] = IsKeyDown(KEY_X) ? 1 : 0;
    Emulator->Keypad[10] = IsKeyDown(KEY_Z) ? 1 : 0;
    Emulator->Keypad[11] = IsKeyDown(KEY_C) ? 1 : 0;
    Emulator->Keypad[12] = IsKeyDown(KEY_FOUR) ? 1 : 0;
    Emulator->Keypad[13] = IsKeyDown(KEY_R) ? 1 : 0;
    Emulator->Keypad[14] = IsKeyDown(KEY_F) ? 1 : 0;
    Emulator->Keypad[15] = IsKeyDown(KEY_V) ? 1 : 0;
            
    for(s32 InstructionCount = 0; InstructionCount < CPU->InstructionsPerFrame; InstructionCount++)
    {
        Cycle(Emulator, Memory);
    }

    if(Emulator->DelayTimer > 0)
    {
        Emulator->DelayTimer--;
    }

    if(Emulator->SoundTimer > 0)
    {
        Emulator->SoundTimer--;
        //PlayAudioStream(*Audio);
    }
    else
    {
        //IsAudioStreamPlaying(*Audio);
        //StopAudioStream(*Audio);
    }

    BeginDrawing();
    ClearBackground(RAYWHITE);
    
#if 0
    s32 PixelSize = 10;
    s32 ScreenWidth = DISPLAY_WIDTH*PixelSize;
    s32 ScreenHeight = DISPLAY_HEIGHT*PixelSize;

    u8 *Row = (u8*)Emulator->Display; 

    for(u32 Y = 0; Y < DISPLAY_HEIGHT; Y++)
    {
        for(u32 X = 0; X < DISPLAY_WIDTH; X++)
        {
            u8 Value = (u8)Emulator->Display[Y*DISPLAY_WIDTH + X];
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
#else
    DrawDisplay(Emulator, 10, 10, 640, 320);
    //DrawRectangle(10, 10, 320, 160, RED);
#endif

    //DrawRectangle(DISPLAY_WIDTH*PixelSize, 0, SCREEN_WIDTH, SCREEN_HEIGHT, WHITE);
    //DrawRectangle(0, DISPLAY_HEIGHT*PixelSize, DISPLAY_WIDTH*PixelSize, SCREEN_HEIGHT, WHITE);

    EndDrawing();
}
