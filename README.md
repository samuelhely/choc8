# Choco8
A simple chip8 emulator in C.

## About this project
This is my first project in emulation and I chose the chip8 interpreter for its simplicity.

I did not follow any programming convention in this project, just implemented in the simplest way.

In the future I may return to add SUPER-CHIP and XO-CHIP implementations and add UI and options for enabling/disabling quirks.

### How to build?
You will need MSVC compiler in order to compile this project.

The simplest way is to download the Build Tools for Visual Studio and run x64 Native Tools Command Prompt for VS20xx and from the cmd run the build.bat file,
or run vcvarsall.bat x64 from a blank cmd session and then run the build.bat.

After that a build folder will be created with the .exe.

### How to load ROMs?
All you have to do is drag and drop a .ch8 file onto the emulator and thats it.

### How the keys are mapped?
The chip8 has 16 keys starting from 0 through F in a 4x4 grid like this
1	2	3	C
4	5	6	D
7	8	9	E
A	0	B	F

In a QWERTY keyboard they are mapped like bellow
1	2	3	4
Q	W	E	R
A	S	D	F
Z	X	C	V

Sorry, AZERTY users :(
