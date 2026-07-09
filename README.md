# SysPulse

A cross-platform **System Monitoring and Performance Analysis** application developed using **C++**, **Qt 6**, and **CMake**. SysPulse provides real-time monitoring of system resources, process management, configurable alerts, logging, and report generation through an intuitive graphical interface.

## Features

* 📊 Real-time CPU, Memory, and Disk usage monitoring
* 📈 Live resource usage graphs
* ⚙️ Process monitoring and management
* 🚨 Configurable resource usage alerts
* 📝 Performance and alert logging
* 📄 Automatic report generation
* 🔧 JSON-based configuration management
* 🖥️ Modern Qt-based graphical user interface

## Project Structure

```
SysPulse/
├── config/
│   └── config.json
├── logs/
├── reports/
├── src/
│   ├── core/
│   ├── gui/
│   └── main.cpp
├── CMakeLists.txt
├── README.md
├── Setup.md
└── .gitignore
```

## Technologies Used

* C++17
* Qt 6 (Widgets, Charts)
* CMake
* JSON Configuration
* Git & GitHub

## Prerequisites

Before building the project, ensure the following software is installed:

* Qt 6.x
* CMake 3.16 or later
* C++17 compatible compiler

  * GCC
  * Clang
  * MSVC (Visual Studio 2022 recommended)

## Building the Project

Follow the instructions provided in **Setup.md** to configure and build the project on your operating system.

## Running the Application

After building successfully, launch the generated executable from the build directory.

Example:

```
./SysPulse
```

or on Windows

```
SysPulse.exe
```

## Configuration

Application settings are stored in:

```
config/config.json
```

Modify this file to customize:

* Monitoring intervals
* Alert thresholds
* Logging preferences
* Report generation settings

## Reports and Logs

Generated reports are stored inside:

```
reports/
```

Log files are stored inside:

```
logs/
```

## License

This project is licensed under the MIT License. See the **LICENSE** file for details.

## Authors

Developed by **Naveera Farhan**


