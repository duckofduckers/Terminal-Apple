# Terminal-Apple

![Project Banner](apple.jpg)

## What is this?

Terminal-Apple is a ASCII art C script coded from scratch that displays a spinning apple inside your terminal interface using math and ASCII.

## Usage

Listen to these instructions to get started with using the software effectively if you do not understand the specific usage instructions of the project.

- Download the file by using this command via your Terminal.

```sh
curl -sLf https://raw.githubusercontent.com/duckofduckers/Terminal-Apple/refs/heads/main/apple.c -o apple.c
```

- Compile the source code using your compiler of choice. (GCC Example)

```sh
gcc -O3 -march=native -flto -funroll-loops -fno-plt -fomit-frame-pointer -o apple apple.c -lm
```

- Run the compiled output file.

```sh
./apple
```

Note: To exit the frame enter `CTRL C` or use `ESC`.

## Extra

This script is coded without any standard library and is adapted to be versatile and fast and simple to use and uses a external Terminal frame to display the 3D visualization of the apple without messing up the main Terminal interface.
