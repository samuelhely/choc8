#include "raylib.h"

#define RAYGUI_IMPLEMENTATION
#include "raygui.h"

#undef RAYGUI_IMPLEMENTATION // Avoid including raygui implementation again

#define GUI_WINDOW_FILE_DIALOG_IMPLEMENTATION
#include "gui_window_file_dialog.h"

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <assert.h>

#include "emulator.h"
#include "cpu.h"
#include "chip8.h"

//#include "cpu.cpp"
//#include "chip8.cpp"

/*
 * Open files (dialog box)
 * Set quirks configurations
 * Select custom colors
 * Debug mode
 * Play/pause button
 * Configure audio volume and wave
 */

void GuiLoadStyleChoco()
{ 
    GuiSetStyle(DEFAULT, BORDER_COLOR_NORMAL, 0xf6c69eff);
    GuiSetStyle(DEFAULT, BASE_COLOR_NORMAL, 0xc9c9c9ff);
    GuiSetStyle(DEFAULT, TEXT_COLOR_NORMAL, 0x686868ff);
    GuiSetStyle(DEFAULT, BORDER_COLOR_FOCUSED, 0x5bb2d9ff);
    GuiSetStyle(DEFAULT, BASE_COLOR_FOCUSED, 0xc9effeff);
    GuiSetStyle(DEFAULT, TEXT_COLOR_FOCUSED, 0x6c9bbcff);
    GuiSetStyle(DEFAULT, BORDER_COLOR_PRESSED, 0x0492c7ff);
    GuiSetStyle(DEFAULT, BASE_COLOR_PRESSED, 0x97e8ffff);
    GuiSetStyle(DEFAULT, TEXT_COLOR_PRESSED, 0x368bafff);
    GuiSetStyle(DEFAULT, BORDER_COLOR_DISABLED, 0xb5c1c2ff);
    GuiSetStyle(DEFAULT, BASE_COLOR_DISABLED, 0xe6e9e9ff);
    GuiSetStyle(DEFAULT, TEXT_COLOR_DISABLED, 0xaeb7b8ff);
    GuiSetStyle(DEFAULT, BORDER_WIDTH, 1);
    GuiSetStyle(DEFAULT, TEXT_PADDING, 0);
    //GuiSetStyle(DEFAULT, TEXT_ALIGNMENT, TEXT_ALIGN_CENTER);
    
    // Initialize default extended property values
    // NOTE: By default, extended property values are initialized to 0
    GuiSetStyle(DEFAULT, TEXT_SIZE, 10);                // DEFAULT, shared by all controls
    GuiSetStyle(DEFAULT, TEXT_SPACING, 1);              // DEFAULT, shared by all controls
    GuiSetStyle(DEFAULT, LINE_COLOR, 0x90abb5ff);       // DEFAULT specific property
    GuiSetStyle(DEFAULT, BACKGROUND_COLOR, 0xf5f5f5ff); // DEFAULT specific property
    GuiSetStyle(DEFAULT, TEXT_LINE_SPACING, 15);        // DEFAULT, 15 pixels between lines
    //GuiSetStyle(DEFAULT, TEXT_ALIGNMENT_VERTICAL, TEXT_ALIGN_MIDDLE);   // DEFAULT, text aligned vertically to middle of text-bounds
}

static void TopMenu(button **Buttons, uint32 ButtonCount, real32 Padding)
{
    Rectangle MenuBounds = (Rectangle){0.0f, 0.0f, (real32)WindowWidth, (real32)MenuHeight};
    GuiDrawRectangle(MenuBounds, 0, MenuBackground, MenuBackground);

    if(Buttons)
    {
        real32 Y = MenuBounds.y + ((real32)MenuHeight - ButtonHeight)*0.5f;
        for(uint32 ButtonIndex = 0; ButtonIndex < ButtonCount; ButtonIndex++)
        {
            real32 X = (MenuBounds.x + Padding) + (ButtonIndex*(Buttons[ButtonIndex]->Position.width + Padding));
            Buttons[ButtonIndex]->Position = (Rectangle){X, Y, ButtonWidth, ButtonHeight};

            if(GuiToggle(Buttons[ButtonIndex]->Position, Buttons[ButtonIndex]->Text, (bool *)&Buttons[ButtonIndex]->WasPressed)) Buttons[ButtonIndex]->WasPressed = !Buttons[ButtonIndex]->WasPressed;
        }
    }
}

void DrawSubMenu(button **Buttons, uint32 ButtonCount, button Anchor)
{
    real32 Offset = 0.0f;
    real32 BaseX = Anchor.Position.x;
    real32 BaseY = Anchor.Position.x + Anchor.Position.height + Offset;

    real32 BaseWidth = 115.0f;
    real32 BaseHeight = 30.0f;

    if(Buttons)
    {
        real32 TotalWidth = Buttons[0]->Position.width;
        real32 TotalHeight = 0;
        for(uint32 ButtonIndex = 0; ButtonIndex < ButtonCount; ButtonIndex++)
        {
            TotalHeight += BaseHeight;
        }
        
        real32 ButtonX = BaseX;
        GuiDrawRectangle((Rectangle){BaseX, BaseY, TotalWidth, TotalHeight}, 0, RED, RAYWHITE);
        for(uint32 ButtonIndex = 0; ButtonIndex < ButtonCount; ButtonIndex++)
        {
            real32 ButtonY = BaseY + (BaseHeight*ButtonIndex);
            Buttons[ButtonIndex]->Position = (Rectangle){ButtonX, ButtonY, BaseWidth, BaseHeight};

            if(GuiButton(Buttons[ButtonIndex]->Position, Buttons[ButtonIndex]->Text)) Buttons[ButtonIndex]->WasPressed = !Buttons[ButtonIndex]->WasPressed;

        }
    }
}

int main(int ArgCount, char **ArgValues)
{
    // https://colordesigner.io/color-palette-builder?mode=srgb&steps=10#DB073D-DBA507-8EC7D2-0D6986-07485B
    button_style Primary = {0};
    Primary.BorderWidth = 1;
    Primary.Border = (Color){246, 198, 158, 255};
    Primary.Text = (Color){246, 198, 158, 255};
    Primary.Normal = (Color){166, 75, 51, 255};
    Primary.Focused = (Color){217, 126, 78, 255};
    Primary.Pressed = (Color){214, 56, 41, 255};
    Primary.Disabled = (Color){96, 108, 56, 255};

    MenuHeight = 35;
    WindowWidth = DISPLAY_WIDTH*10;
    WindowHeight = DISPLAY_HEIGHT*10 + MenuHeight;
    real32 Padding = 10.0f;

    MenuBackground = (Color){68, 26, 25, 255};

    ButtonWidth = 80.0f;
    ButtonHeight = 0.7f*(real32)MenuHeight;
    real32 ButtonPosX = Padding;
    real32 ButtonPosY = 0.5f*((real32)MenuHeight - ButtonHeight);

    Rectangle MenuBounds = (Rectangle){0.0f, 0.0f, (real32)WindowWidth, (real32)MenuHeight};
    Rectangle DisplayBounds = (Rectangle){0.0f, (real32)MenuHeight, (real32)WindowWidth, (real32)WindowHeight};

    Color DarkBlue = (Color){68, 26, 25, 255};
    Color LightBlue = (Color){65, 90, 119, 255};
    
    bool EditFilepathTextBox = true;
    char DirectoryPathText[1024] = "c:\\";
    bool SearchPathButtonPressed = false;

    // NOTE(samuel): Top menu buttons
    button GameButton = {0};
    GameButton.Text = "GAME";

    button QuirksButton = {0};
    QuirksButton.Text = "QUIRKS";

    button ConfigButton = {0};
    ConfigButton.Text = "CONFIG";

    // NOTE(samuel): Game submenu buttons
    button LoadButton = {0};
    LoadButton.Text = "LOAD";
    
    button QuitButton = {0};
    QuitButton.Text = "QUIT";

    button *TopMenuButtons[] = {
        &GameButton,
        &QuirksButton,
        &ConfigButton,
    };

    button *GameMenuButtons[] = {
        &LoadButton,
        &QuitButton,
    };

    // Custom file dialog
    GuiWindowFileDialogState FileDialogState = InitGuiWindowFileDialog(GetWorkingDirectory());
    char FileNameToLoad[512] = {0};
    Texture Texture = {0};

    InitWindow(WindowWidth, WindowHeight, "Chip8");

    while(!WindowShouldClose())
    {
        if (FileDialogState.SelectFilePressed)
        {
            // Load image file (if supported extension)
            if (IsFileExtension(FileDialogState.fileNameText, ".ch8"))
            {
                strcpy(FileNameToLoad, TextFormat("%s" PATH_SEPERATOR "%s", FileDialogState.dirPathText, FileDialogState.fileNameText));
                UnloadTexture(Texture);
                Texture = LoadTexture(FileNameToLoad);
            }

            TraceLog(LOG_WARNING, "File: %s", FileNameToLoad);
            FileDialogState.SelectFilePressed = false;
        }

        BeginDrawing();
        GuiLoadStyleChoco();

        ClearBackground(DARKGRAY);

        TopMenu(TopMenuButtons, ArrayCount(TopMenuButtons), Padding);
        GuiDrawRectangle(DisplayBounds, 1, LightBlue, LightBlue);

        if(GameButton.WasPressed)
        {
            DrawSubMenu(GameMenuButtons, ArrayCount(GameMenuButtons), GameButton);

            if(LoadButton.WasPressed)
            {
                GameButton.WasPressed = 0;
                LoadButton.WasPressed = 0;
                FileDialogState.windowActive = true;
            }

            if(QuitButton.WasPressed)
            {
                GuiDrawRectangle((Rectangle){ButtonPosX + 200.0f, ButtonHeight + ButtonPosY + 5.0f, 120.0f, 150.0f}, 0, RED, RAYWHITE);
            }
        }

        if(FileDialogState.windowActive)
        {
            //FileDialogState.windowActive = true;
            GuiWindowFileDialog(&FileDialogState);
        }

        EndDrawing();
    }

    return 0;
}
