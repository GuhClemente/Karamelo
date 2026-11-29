#ifndef PORT_RUNNER_H_INCLUDED
#define PORT_RUNNER_H_INCLUDED

#include <string>
#include <vector>

struct PortGameInfo {
    std::string id;
    std::string name;
    std::string origin;       // console code from the catalog (PortDefinition::origin)
    std::string exe_path;
    std::string working_dir;
    std::string rom_pattern;
    bool is_installed;
};

// Initializes ports subsystem
void PortInit();

// Scans available ports in ports/ directory
std::vector<PortGameInfo> PortGetAvailableList();

// Checks if Dr Mario 64 or other ports are installed
bool PortIsInstalled(const std::string& port_id);

// Searches roms/ and copies matching ROM to port directory if needed
bool PortAutoSetupRom(const std::string& port_id);

// Launches the port executable, minimizes/hides Karamelo, and restores on exit
bool PortLaunch(const std::string& port_id);

// Checks if an external port process is currently active
bool PortIsRunning();

// Waits briefly for any in-flight background thread (download-install, or a
// just-exited port's cleanup) to finish. Call once at app shutdown, before
// CoreShutdown() - a hung core's recovery path tears down toast_lock on the
// assumption nothing else can be touching it, which is false while one of
// these threads could still be calling CoreSetToast().
void PortShutdown();

// Must be called once per frame from the UI thread (the main message loop).
// Performs the actual launch of a port whose background download just
// finished - PortLaunch()'s install thread only signals that a launch is
// pending, it never performs one itself, so CoreShutdown()/window/process
// calls stay on the UI thread the rest of the app already assumes owns them.
void PortPumpPendingLaunch();

// Downloads and extracts a known port without launching it. Used by the
// --install-port headless command-line mode so ports/ can be pre-populated
// without going through the menu UI. Returns true immediately if the port
// is already installed. Sets out_error on failure.
bool PortInstallOnly(const std::string& port_id, std::string& out_error);

// PortInstallOnly() plus, for an Xbox 360 recomp, the dump preparation the
// menu otherwise does right before launch (ISO extraction + basefile.exe /
// _uncrypted.xex generation, digest-checked). Used by --prepare-port.
bool PortPrepareOnly(const std::string& port_id, std::string& out_error);

// Writes the loaded ports catalog as JSON (see port_catalog.h).
bool PortDumpCatalog(const char* path);
// Background check for a newer catalog on karamelo-emu.com (next start).
void PortStartCatalogRefresh();

#endif
