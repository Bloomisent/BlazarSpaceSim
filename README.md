# Blazar Space Simulator

Trying to be the best cross-platform Space Simulator.

# Prerequisites

Raylib, must be pre-installed on your system.
C++ compiler, such as g++

# Prerequisites::Raylib

On Arch Linux, you get Raylib via the command below:
`sudo pacman -S raylib`

On Windows, you can get Raylib via the commands below:
`winget install raysan5.raylib && setx PATH "%PATH%;C:\raylib\w64devkit\bin"`

Otherwise, you can get Raylib from [here](https://www.raylib.com/).

# Build

To build the project, you can use bash/(INSERT OS)/build.sh to build. This script calls cmake and asks it to build the project.
You can also use bash/(INSERT OS)/br.sh to build and run the game.

**NOTE:** You must run the scripts from the root of the project directory for them to work.

For **Windows** users, you can compile using CMakeLists-win.txt, just make sure to rename it to CMakeLists.txt beforehand.

# Controls

Basic controls are WASD and QE.

Hold right click to change camera rotation.

O and L increase and decrease the camera speed.
= and - increase and decrease the speed of time. (Does make the game laggier)

Semicolon toggles the celestial body viewer.
< and > go left and right on Celestial Body Viewer.

X toggles the Celestial Body Inspector.
Z toggles the Object Store.

Esc to exit the game.
