# MP3 Tag Reader & Editor (ID3v2.3)

A command-line utility written in C that parses, displays, and modifies **ID3v2.3 metadata tags** inside `.mp3` audio files without 
altering the underlying audio stream.

## 📌 Overview

MP3 files store descriptive metadata—such as song title, artist, album, release year, genre, and comments—inside a structured binary 
header known as the **ID3v2 tag**. This tool reads the ID3v2.3 frame headers (`TIT2`, `TPE1`, `TALB`, `TYER`, `TCON`, `COMM`),
handles big-endian to little-endian byte conversion, and safely rewrites updated tag frames while preserving audio integrity.

## ✨ Features

* **Tag Inspection (`-v`):** Reads and displays formatted metadata fields from valid ID3v2.3 MP3 files.
* **In-Place Tag Editing (`-e`):** Modifies specific metadata tags (`Title`, `Artist`, `Album`, `Year`, `Genre`, `Comment`) and
dynamically adjusts frame and header sizes.
* **Format Validation:** Verifies the `"ID3"` file signature and checks for version `v2.3` compatibility before processing.
* **Safe File Reconstruction:** Uses a temporary buffer file during edits to ensure zero corruption of audio frames.

## 🛠️ Tech Stack & Concepts

* **Language:** C (C99/C11)
* **Compiler:** GCC
* **Core Concepts:** Binary File I/O (`fread`, `fwrite`, `fseek`, `ftell`), Endianness Conversion (Big-Endian to Little-Endian),
ID3v2.3 Frame Parsing, Dynamic Memory Allocation, CLI Flag Parsing.

## 📂 Project Structure

```text
├── src/
│   ├── main.c       # CLI argument validation and mode routing (-v, -e, --help)
│   ├── mp3view.c    # ID3v2.3 header verification and metadata extraction
│   ├── mp3edit.c    # Frame size recalculation and tag modification logic
│   └── mp3.h        # Struct definitions, tag identifiers, and function prototypes
└── samples/
    └── sample.mp3   # Sample MP3 file with ID3v2.3 metadata for testing
```

## 🚀 Getting Started

### Prerequisites

* GCC compiler installed on Linux, macOS, or Windows (MinGW/WSL).

### Compilation

Compile all source files into an executable:

```bash
gcc src/*.c -o mp3tag
```

## 💻 Usage

### 1. View Metadata Tags (`-v`)

Display all supported ID3v2.3 tags from an MP3 file:

```bash
./mp3tag -v <mp3_filename.mp3>
```

**Example:**
```bash
./mp3tag -v samples/sample.mp3
```

### 2. Edit Metadata Tags (`-e`)

Modify a specific tag using its corresponding modifier flag:

```bash
./mp3tag -e <modifier_flag> "<new_value>" <mp3_filename.mp3>
```

| Flag | Frame ID | Metadata Field |
| :--- | :--- | :--- |
| **`-t`** | `TIT2` | Song Title |
| **`-a`** | `TPE1` | Artist Name |
| **`-A`** | `TALB` | Album Name |
| **`-y`** | `TYER` | Release Year |
| **`-m`** | `TCON` | Genre / Content Type |
| **`-c`** | `COMM` | Comment |

**Example:**
```bash
./mp3tag -e -t "New Song Title" samples/sample.mp3
```

### 3. Help Menu (`--help`)

Display usage instructions and supported flags in the terminal:

```bash
./mp3tag --help
```

## 🧠 How It Works

1. **Header Verification:** Reads the first 10 bytes of the file to confirm the `"ID3"` identifier and `0x03 0x00` (v2.3) version bytes.
2. **Endianness Handling:** ID3v2.3 stores frame sizes in **Big-Endian** format. The program converts these 4-byte integers into
**Little-Endian** format so host systems can accurately read frame boundaries.
3. **Frame Traversal:** Iterates through each 10-byte frame header (4-byte Frame ID + 4-byte Size + 2-byte Flags) to extract or
update payload strings.
4. **Safe Rebuilding:** During edits, updated frame sizes and the master tag header size are recalculated, written to a temporary file
alongside the remaining audio stream, and renamed back to the original filename.
