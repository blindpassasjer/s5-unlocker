# S5 Unlocker 3.0

Open S5-Unlocker.html directly in desktop Chrome or Edge. See RECOVERY.txt before connecting. The installer contains the full HTML, CSS and JavaScript source. To build the complete pack locally on macOS with Xcode Command Line Tools and Python 3.10+, run python3 -B build.py. No account or payment is required. Extract the resulting downloads/S5-Plugin-Pack.zip. See READ ME.txt inside for installation. All plugins are free. Optional tips help fund development.

## S5IIX Probe (research, read-only)

S5IIX-Probe.html is a separate read-only page for the Lumix S5IIX and S5II. It unlocks nothing. It records the camera's USB identity, checks whether the S5 Service Mode read command (opcode 0x9B) answers, fingerprints a few memory regions and can save raw .bin dumps (up to 256 KB each) for offline analysis. It never sends a write, flash or execute command. Run its tests with `node --test source/tests/`.
