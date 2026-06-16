# Starship Decryptor - Game Running Guide

This project includes two fully-functional versions of the **Starship Decryptor** game:
1. **React Web Version**: A visually spectacular React & Tailwind SPA web build with beautiful chiptone-synthesized audio, animations, and high-fidelity layouts.
2. **Native C++ Game Version**: A standalone, high-performance chiptune C++ application utilizing the **Raylib** library for desktop execution.

Below are step-by-step instructions to compile and run either version on your PC depending on your operating system.

---

## 🎮 Option 1: Run the Web Version (React / Vite / TypeScript)

This is the interactive client-side browser version of the game.

### Prerequisites:
- **Node.js** installed on your system. If you do not have it, download and install the latest LTS version from [nodejs.org](https://nodejs.org/).

### Running Steps:
1. Open your terminal, command prompt, or PowerShell.
2. Navigate to the root directory of the unzipped folder:
   ```bash
   cd /path/to/your/unzipped/folder
   ```
3. Install the project's node dependencies:
   ```bash
   npm install
   ```
4. Start the local development server:
   ```bash
   npm run dev
   ```
5. Open your web browser and go to the local URL printed in the terminal (usually **`http://localhost:3000`**).

---

## 🚀 Option 2: Build & Run the Native C++ Version (Raylib)

The `cpp_project` subfolder contains the modular, native C++ conversion of the game.

### Step 1: Install Compiler & Raylib Libraries

#### **💻 Windows (Recommended via MSYS2 or w64devkit)**
To compile C++ and link with Raylib on Windows, you will need a C++ compiler and the Raylib library:
1. Download and install **MSYS2** from [msys2.org](https://www.msys2.org/).
2. Open the **MSYS2 UCRT64** terminal and run the following command to install the compiler chain and Raylib:
   ```bash
   pacman -S mingw-w64-ucrt-x86_64-toolchain mingw-w64-ucrt-x86_64-raylib
   ```
3. Ensure the newly installed binaries (`g++`, `make`) are added to your System's environment **PATH** variables (typically under `C:\msys64\ucrt64\bin`).

#### **🍎 macOS**
1. Install **Homebrew** if you don't have it installed:
   ```bash
   /bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"
   ```
2. Install the GCC compiler, Make, and the Raylib development library:
   ```bash
   brew install raylib make gcc
   ```

#### **🐧 Linux (Debian / Ubuntu / Linux Mint)**
1. Standard C++ development libraries are installed easily via `apt`:
   ```bash
   sudo apt update
   ```
2. Install compilers and development dependencies:
   ```bash
   sudo apt install build-essential git libraylib-dev
   ```

---

### Step 2: Compile & Run the binary

Once the dependencies are ready:

1. Open your terminal or powershell and navigate to the `cpp_project` subfolder:
   ```bash
   cd cpp_project
   ```
2. Compile the game using the custom configured system `Makefile`:
   ```bash
   make
   ```
3. Launch your newly generated game executable:
   - **Windows (PowerShell/CMD)**:
     ```powershell
     .\starship_decryptor.exe
     ```
   - **macOS & Linux**:
     ```bash
     ./starship_decryptor
     ```

*To clean compiled binaries and start fresh, you can run:*
```bash
make clean
```
