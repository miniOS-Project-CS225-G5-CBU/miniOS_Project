# Mini OS ERC - Operating System Simulation

A modular simulation of operating system components, including process management, memory allocation, CPU scheduling, and deadlock detection.

## 🚀 Recent Contributions

### 🧑‍💻 Chimunya Masenke
**Project Responsibility**: Process Management Integration

Focused on building the core lifecycle of process termination and its relationship with system-wide resources.

#### Key Implementation Details:
- **Robust Termination Algorithm**: Implemented a contiguous array shifting mechanism in `process.c` to ensure the process table remains dense and sorted after process removal.
- **Pre-Termination Resource Capture**: Developed logic to extract memory requirements (`memory_required`) from the PCB before its deletion, which is essential for accurate resource deallocation.
- **Integration Readiness Phase**: 
    - Designed and placed "Integration Hooks" for the memory and logging modules.
    - Ensured that the termination logic triggers feedback for the UI/Main application.

---

## 🏗️ Project Architecture
- **Process Manager** (`process.c/h`): Handles PCB lifecycles, states, and scheduling metadata.
- **Memory Manager** (`memory.h`): Allocation and deallocation of system memory.
- **Scheduler** (`scheduler.h`): CPU scheduling algorithms (e.g., Round Robin, Priorities).
- **Logging System** (`file_log.h`): Audit trail for system events and process lifecycle changes.
- **Deadlock Detector** (`deadlock.h`): Detection and prevention of resource contention among running processes.

## 🛠️ Build and Run
To compile the project with the current process management module:
```bash
gcc main.c process.c -o miniOS
./miniOS
```
