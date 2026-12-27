CODETECH INTERN ID = CIS1282

# SmartCare – Integrated Hospital Management System

A modern **C++17 + Qt 6 / QML** desktop application for managing multi-specialty hospital workflows, backed by **Supabase PostgreSQL, Auth, and REST APIs**.

> **Current Stage:** **Phase 1 – Project Foundation** (UI shell, theme system, top horizontal navigation across all 14 modules, welcome/login screen with 3D/2D fallback emblem, honest dashboard layout, and C++ architecture foundation). Database connectivity activates in **Phase 2**.

---

## Technology Stack

| Component | Technology |
|---|---|
| Language | C++17 |
| GUI Framework | Qt 6 (Core, Gui, Quick, QuickControls2) |
| 3D Elements | Qt Quick 3D (optional — automatic 2D animated fallback if unavailable) |
| Networking / JSON | Qt Network (`QNetworkAccessManager`), Qt JSON |
| Database / Auth | Supabase PostgreSQL & Supabase Auth (Phase 2) |
| Build System | CMake 3.21+ |
| Version Control | Git |

---

## Installing Prerequisites on Windows (Beginner Guide)

On this machine, **MSYS2 (`C:\msys64`)** and **Git** are already installed, but **Qt 6**, **CMake**, and **Ninja** are not installed yet.

Choose **one** of the two recommended ways to install Qt 6:

### Option A — Qt Online Installer (Best for Qt Creator beginners)
1. Download the free **Qt Online Installer** (Open Source) from [https://www.qt.io/download-qt-installer](https://www.qt.io/download-qt-installer).
2. Create/sign in to a free Qt account.
3. Select **Custom Installation** and choose a recent Qt 6 release (e.g., **Qt 6.7 / 6.8**):
   - **MinGW 64-bit** (or MSVC 2019/2022 if you have Visual Studio installed)
   - **Qt Quick 3D** (under Additional Libraries) — optional, enables the 3D welcome scene
   - **Qt Creator** (under Developer and Designer Tools)
   - **CMake** and **Ninja** (under Developer and Designer Tools)

### Option B — MSYS2 UCRT64 (Fast command-line setup using your existing `C:\msys64`)
Open **MSYS2 UCRT64** from the Start Menu and run:

```bash
pacman -Syu
pacman -S mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja \
  mingw-w64-ucrt-x86_64-qt6-base mingw-w64-ucrt-x86_64-qt6-declarative \
  mingw-w64-ucrt-x86_64-qt6-quick3d mingw-w64-ucrt-x86_64-qt6-svg
```

---

## How to Build & Run

### In Qt Creator (Easiest for Beginners)
1. Open **Qt Creator**.
2. Click **File → Open File or Project...**
3. Select `SmartCare/CMakeLists.txt`.
4. Choose your **Qt 6 Desktop (MinGW 64-bit)** kit and click **Configure Project**.
5. Press **Ctrl + R** (or click the green **Run** triangle button at the bottom-left).

### In VS Code
1. Open the `SmartCare` folder in VS Code.
2. Install extensions: **C/C++** (Microsoft), **CMake Tools** (Microsoft), and optionally **QML** (Qt Group).
3. Press `Ctrl + Shift + P` → **CMake: Select a Kit** → select your Qt 6 / MinGW or UCRT64 compiler.
   - If CMake cannot find Qt automatically, add to `.vscode/settings.json`:
     ```json
     {
       "cmake.configureArgs": ["-DCMAKE_PREFIX_PATH=C:/Qt/6.8.0/mingw_64"]
     }
     ```
     (Or `C:/msys64/ucrt64` if installed via MSYS2.)
4. Run **CMake: Build** (`F7`), then launch `build/SmartCare.exe` (or `Shift + F5`).

### From PowerShell (Command Line)
```powershell
cd "C:\Users\diksha tupere\.gemini\antigravity\scratch\SmartCare"
cmake -B build -G Ninja -DCMAKE_PREFIX_PATH="C:\msys64\ucrt64"
cmake --build build
.\build\SmartCare.exe
```

*(Replace `C:\msys64\ucrt64` with your Qt 6 kit path such as `C:\Qt\6.8.0\mingw_64` if using Option A.)*

---

## Supabase Configuration (Ready for Phase 2)

1. Copy `config/supabase.example.json` to `config/supabase.json`.
2. Fill in your **Supabase project URL** and **publishable (`anon`) key**.
3. **NEVER** put a `service_role` secret key in the desktop app (`AppConfig` actively blocks it).
4. `config/supabase.json` is listed in `.gitignore` so secrets are never committed to Git.

---

## Project Structure (Phase 1)

```text
SmartCare/
├── CMakeLists.txt
├── .gitignore
├── README.md
├── main.cpp
├── main.qml
├── config/
│   └── supabase.example.json
├── cpp/
│   ├── api/
│   │   ├── SupabaseClient.h
│   │   └── SupabaseClient.cpp
│   ├── managers/
│   │   ├── AppController.h
│   │   ├── AppController.cpp
│   │   ├── NavigationManager.h
│   │   └── NavigationManager.cpp
│   └── utils/
│       ├── AppConfig.h
│       └── AppConfig.cpp
└── qml/
    ├── components/
    │   ├── AppIcon.qml
    │   ├── Hero2DFallback.qml
    │   ├── Hero3DScene.qml
    │   ├── StatCard.qml
    │   └── StatusBadge.qml
    ├── dialogs/
    │   └── ConfirmDialog.qml
    ├── layouts/
    │   └── TopNavBar.qml
    ├── pages/
    │   ├── DashboardPage.qml
    │   ├── LoginPage.qml
    │   └── ModulePlaceholderPage.qml
    └── themes/
        └── Theme.qml
```

*(Additional folders `cpp/models/`, `cpp/services/`, `resources/`, and `database/` will be populated in Phases 2–5 as needed.)*

---

## Development Roadmap

- [x] **Phase 1:** Project Foundation, Theme, Horizontal Top Nav, Login (3D/2D), Dashboard Shell
- [ ] **Phase 2:** Supabase Schema (21 tables), Seed Data, RLS Policies, Auth & REST API Client
- [ ] **Phase 3:** Patients, Doctors, Appointments, Departments, OPD
- [ ] **Phase 4:** IPD, Emergency, Beds & Wards, Laboratory, Pharmacy
- [ ] **Phase 5:** Billing, Payments, Staff, Reports & Analytics
- [ ] **Phase 6:** Polish, Animations, Security Audit, Integration Testing & Final Docs

---

> **Disclaimer:** SmartCare uses fictional demonstration data only and does not make autonomous clinical decisions or replace qualified medical professionals.
