CODETECH INTERN ID = CIS1282

# SmartCare – Integrated Hospital Management System

A desktop hospital management system built with C++17, Qt 6 (Qt Quick/QML) and Supabase. Phase 2 (modules 2D–2J) is implemented.

## Modules
| Module | What it does |
|---|---|
| Patients | Registration with automatic PT- IDs, search, gender filter, profile, editing, history |
| Doctors and departments | Profiles, qualification, licence, fee, availability, department link |
| Appointments | Book, reschedule, confirm, complete, cancel; 30-minute slots with no double booking |
| OPD | Medical records and prescriptions with several medicines |
| Pharmacy | Prescription dispensing only. **No medicine stock or inventory management** |
| Laboratory | Test catalogue and pricing, orders, sample status, results |
| Beds, IPD, Emergency | Wards, beds, admission, transfer, discharge, triage |
| Billing | Invoices, items, automatic totals, payments, payment history, summary |
| Staff and reports | Staff profiles, roles, activation, live counts and revenue |

## Project layout
- `cpp/api` – Supabase REST client
- `cpp/services` – business logic (`ModuleSpecs.cpp` describes each module screen)
- `cpp/managers` – session, access control, navigation
- `qml` – user interface

## Requirements (Windows 11)
- Qt 6.12.1 MinGW 64-bit at `C:\Qt\6.12.1\mingw_64` (include Qt Quick 3D)
- MinGW 15.1.0 at `C:\Qt\Tools\mingw1510_64`
- CMake at `C:\Qt\Tools\CMake_64` and Ninja at `C:\Qt\Tools\Ninja`

Do not mix MinGW installations.

## Build and run
In PowerShell, from the project folder:

```powershell
$env:PATH = "C:\Qt\6.12.1\mingw_64\bin;C:\Qt\Tools\mingw1510_64\bin;C:\Qt\Tools\CMake_64\bin;C:\Qt\Tools\Ninja;" + $env:PATH

# First time only
cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH="C:/Qt/6.12.1/mingw_64"

cmake --build build --parallel 4
Start-Process -FilePath ".\build\SmartCare_Updated.exe"
```

## Configure Supabase
1. Copy `config/supabase.example.json` to `config/supabase.json` (skip this if you already have it).
2. Enter your project URL and **publishable** key.

`config/supabase.json` is listed in `.gitignore`. Never put a `service_role` or secret key in this application, and never share the file.

## Database migration
`SmartCare_Phase2_Complete_Migration.sql` is delivered separately. Run it once in the Supabase SQL Editor on the existing SmartCare database (18 tables). It is safe to run again. It adds the permissions, row level security policies, triggers, indexes and number sequences the modules need. It deletes no rows.

## Staff accounts
Create the login in Supabase Authentication, then add the profile under **Staff** using its User ID. For doctors, also add the doctor profile under **Doctors**.

## Who sees which patients
Admin and receptionist see all. Doctors see patients linked by appointment, admission or emergency. Nurses see current admissions, open emergencies and nearby appointments. Lab technicians, pharmacists and accountants see patients with a lab order, prescription or invoice.

## Known limitations
- Lists load the newest 200 records; drop-downs load up to 500.
- Row level security limits rows, not columns: support roles can see the contact details of the patients visible to them.
- Nurses register emergencies, but a receptionist or admin registers new admissions.
- Deactivated accounts can still sign in but cannot read or change hospital data.
- Refunds, printing and export are not implemented.
