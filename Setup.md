# Build Instructions

This guide explains how to build and run **SysPulse**.

---

## 1. Install Prerequisites

Install the following software:

* Qt 6.x
* CMake (3.16 or newer)
* C++17 compatible compiler

### Windows

Recommended:

* Visual Studio 2022
* Qt 6 (MSVC kit)
* CMake

### Linux

Example (Ubuntu):

```bash
sudo apt install cmake g++
sudo apt install qt6-base-dev
```

---

## 2. Clone the Repository

```bash
git clone https://github.com/Naveera18/SysPulse.git
cd SysPulse
```

---

## 3. Create a Build Directory

```bash
mkdir build
cd build
```

---

## 4. Configure the Project

```bash
cmake ..
```

If multiple Qt versions are installed, specify the Qt installation path:

```bash
cmake .. -DCMAKE_PREFIX_PATH="path/to/Qt/6.x"
```

---

## 5. Build the Project

### Windows

```bash
cmake --build . --config Release
```

### Linux

```bash
cmake --build .
```

---

## 6. Run the Application

Windows:

```bash
Release/SysPulse.exe
```

or

```bash
SysPulse.exe
```

Linux:

```bash
./SysPulse
```

---

## Configuration

Edit the configuration file located at:

```
config/config.json
```

to customize monitoring intervals and alert thresholds.

---

## Output

Generated reports:

```
reports/
```

Generated logs:

```
logs/
```

---

## Troubleshooting

### CMake cannot find Qt

Specify the Qt installation path during configuration:

```bash
cmake .. -DCMAKE_PREFIX_PATH="C:/Qt/6.x/msvc2022_64"
```

### Build directory already exists

Delete the existing build directory and create a new one:

```bash
rm -rf build
mkdir build
```

or on Windows:

```cmd
rmdir /S build
mkdir build
```

---

## Clean Build

```bash
cmake --build . --target clean
```

or simply delete the **build** directory and repeat the build steps.


