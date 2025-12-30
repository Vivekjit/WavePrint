This `README.md` is designed to be the "storefront" for your project. It combines the professional academic tone of your IIT Madras report with the high-tech energy of an audio engineering tool.

---

# 🎵 WavePrint: The Digital Ear

**WavePrint** is a high-performance, real-time audio analysis and fingerprinting engine built from the ground up in C++. It bridges the gap between raw acoustic physics and algorithmic recognition, allowing a computer to "hear," visualize, and identify songs using the same mathematical principles as industry-leading apps like Shazam. 

---

## 🚀 Key Features

* **Real-Time Spectrum Analysis:** High-speed visualization of the frequency domain using the Fast Fourier Transform (FFT).
* **Acoustic Constellation Mapping:** Identifies "Peak" frequencies (local maxima) to create a unique star map of any sound.
* **Temporal Fingerprinting:** Uses bit-packed hashing to store relationships between notes, making recognition resistant to volume changes and noise.
* **Dual-Mode Operation:** * **Record (Training):** Capture audio and save it to a local hash-map database with custom metadata.
* **Listen (Recognition):** Match live microphone input against the database with  lookup efficiency.


* 
**Custom Graphics Engine:** A dedicated 2D/3D visualization pipeline built using Raylib. 



---

## 🛠 The Tech Stack

| Component | Technology | Purpose |
| --- | --- | --- |
| **Language** | C++17 | Performance and memory management. |
| **Audio I/O** | Miniaudio | Low-latency microphone capture. |
| **Math** | FFTW3 | Complex Discrete Fourier Transforms. |
| **Visuals** | Raylib | Real-time GPU-accelerated rendering. |
| **Concurrency** | `std::mutex` | Thread-safe Producer-Consumer architecture. |

---

## 📐 The Mathematics

### 1. Fast Fourier Transform (FFT)

To transform a signal from the **Time Domain** (amplitude) to the **Frequency Domain** (pitch), WavePrint utilizes the Discrete Fourier Transform:

The magnitude of the resulting complex numbers is calculated to drive the visualizer:


### 2. Bitwise Fingerprinting

To ensure the database is lightning fast, we pack the frequency of two related peaks () and their time difference () into a single 32-bit integer:

```cpp
unsigned long hash = (f1 << 20) | (f2 << 8) | delta;

```

---

## 📂 Project Structure

```text
WavePrint/
├── src/
│   └── main.cpp         # Core Engine & State Machine
├── libs/
│   └── miniaudio.h      # Single-header audio driver
├── CMakeLists.txt       # Build configuration
└── README.md            # You are here!

```

---

## 🔨 Build Instructions (MacOS)

1. **Install Dependencies:**
```bash
brew install raylib fftw pkg-config

```


2. **Clone & Build:**
```bash
mkdir build && cd build
cmake ..
make
./WavePrint

```



---

## 🎓 Personal Connection

This project was developed by **Vivekjit Das** at **IIT Madras**. It represents a technical journey from abstract physics equations to a polished, real-world application. Much like my previous work on **OrbitView**, which tracked the ISS from **Agartala**, WavePrint focuses on building complex systems from "first principles" without relying on pre-made black-box libraries. 

---

