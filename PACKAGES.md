# ANDE 0.6.1 • Termux packages

Close the existing session and install the matching signed update. Use x86_64 for Intel Waydroid or arm64 for most recent Android phones. The new runtime adds about 90 MB of unpacked files. It uses the official Termux apt.android-7 bootstrap for ARM64 or x86_64 and a private prefix inside ANDE. No separate Termux installation, Shizuku permission or Android debugging session is needed for package management.

## Try it

Open Terminal from IceWM and run the following commands individually.

    ande doctor
    ande install fastfetch
    ande run fastfetch --version
    ande run fastfetch

The first installation configures the bootstrap and refreshes the signed index. Review APT's proposed changes and confirm if prompted. Use ande search NAME, ande info NAME, ande list, ande remove NAME or ande update. The package index refreshes automatically when missing or older than a day. Use ande install x11-repo for the optional Termux X11 repository. A package name may differ from its command name. The CLI prints commands from the selected packages after installation.

The IceWM menu's Termux shell or ande shell opens a Bash session with the Termux tools on PATH. Inside that shell use fastfetch directly. Type exit to leave it. The shell has its own home directory and shares the desktop's DISPLAY and Xauthority. There are no automatic application shortcuts in this version.

## Scope

The package source is https://packages.termux.dev/apt/termux-main/ stable main. APT checks repository signatures and resolves dependencies. The private /data/data/com.termux/files/usr path is located in ANDE's guest directory. Android system runtime directories are visible for Bionic binaries. The C launcher drops PRoot's simulated root identity to the app UID for package commands. Package installation and maintainer scripts run with the app's access. Only install software you trust. The private directory separates package databases but is not a security sandbox.

Termux plug-ins, commands that need the actual Termux Android app, GUI programs, services, and packages requiring unsupported Android features may fail. Android restrictions, DNS, PRoot and linker behavior vary. A live signed index and tree packages were checked, and a host APT simulation resolved dependencies for both architectures. Installing and executing a Termux binary inside Android still needs device testing. If the first test fails, keep the output of ande doctor and ande update. Do not disable signature or TLS checks.

## Build and verification

Run bash setup-tools.sh and bash bootstrap.sh at the archive root. The latter uses SHA-256 values from https://github.com/termux/termux-packages/releases/tag/bootstrap-2026.12.13-r1%2Bapt.android-7. Each architecture directory includes its own Termux package inventory. For each one follow its README and use a fresh prepare.sh build before build.sh. The APK build consumes that tree for keyboard and package CLI linking. Keep the archive layout. From the architecture's ANDE directory run bash test_cli.sh and python3 ../../check_repo.py ../ANDE-0.6.1-x86_64.apk (or use the arm64 filename). The CLI routing test uses mocked commands. The archive check reads the built APK. Source recipes and licenses for the additional packages are available at https://github.com/termux/termux-packages and inside the bootstrap's share/doc directory.
