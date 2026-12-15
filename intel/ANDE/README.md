# ANDE 0.6 • Android Desktop Environment

Experimental standalone x86_64 Android app. NativeActivity in C with an x86_64 scanline scaler. It packages real IceWM 3.7.5, Xfe, xterm and TigerVNC Xvnc with an Alpine 3.22 userspace. The display client uses raw RFB over an app-private Unix socket. X11 TCP and RFB TCP are disabled. No separate X app, network download, root or Termux installation is needed to launch it. The APK includes its own copies of PRoot and two support libraries from the Termux package repository. PRoot is a compatibility layer, not a security boundary.

## First run

Use an x86_64 test device with Android 8 or newer and at least 1 GB free. Sideload the test-signed APK. Open ANDE like any app first. Keep your existing Home app until you have tested launch, app switching and exit. The initial launch expands roughly 600 MB of files in private storage. The app targets Android API 28 for native executable compatibility. Android may warn about the older target. Device policies, ptrace restrictions, 16 KB pages and background process killing may prevent the desktop from starting or surviving. The desktop is fixed at 1280 × 720 and scales to the landscape surface.

- Slide one finger to move the pointer. Lift to reposition your finger. Tap anywhere on the left half for left click or the right half for right click at the pointer. Hold still for 380 ms before sliding to drag. Lift to release. Slide two fingers vertically to scroll.
- A physical mouse uses direct input by default. For testing on Waydroid open X and select Mouse mode to toggle trackpad emulation for the session. Click and drag to simulate one finger. The scroll wheel still works. The X and session controls always use direct taps.
- Use IceWM's bottom-left menu to open Android apps. The list is generated on session start. Use Android apps (system) for ordinary Android activities. Return through Recents or Home. Xfe browses the private desktop filesystem. Android downloads opens the system downloads activity if available. There is no full shared-storage mount.
- A physical keyboard supports basic keys. Open Keyboard in the IceWM menu for touch input.
- Tap X at the top right or press Back to show session options. End session closes running desktop programs. Save your work first. Files in the private desktop persist between runs. Clearing app data or uninstalling deletes them.
- For persistent Home mode choose Android Home settings and select ANDE. To revert, use the same screen to reselect your previous launcher before ending the session. ANDE doesn't replace Android System UI or run as a permanent service.

## Optional boot hook

Only this hook needs Termux and Termux:Boot. Install matching builds and launch Termux:Boot once. With the ZIP extracted in Downloads, grant Termux access via termux-setup-storage, then run in Termux:

    mkdir -p ~/.termux/boot
    cp ~/storage/downloads/ANDE/ande-boot ~/.termux/boot/ande-boot
    chmod 700 ~/.termux/boot/ande-boot

Remove that one script to disable it. Android may block background activity launches. No hook is necessary for Android to use a selected default Home launcher.

## Build and checks

Use Linux x86-64, Android NDK r27c, platform 35, build-tools 35, Java 21, zip, curl, dpkg-deb, Python 3 and Bash. Work inside ANDE in a disposable parent directory. Set ANDROID_NDK_HOME, BUILD_TOOLS (directory), and ANDROID_JAR (file) to the local tools. The debug signing key is generated locally. A different signing key cannot update this test APK in place.

    bash prepare.sh
    bash build.sh
    gcc -Wall test.c -o test && ./test
    python3 check.py ../ANDE-0.6-x86_64.apk

Run the top-level setup-tools.sh and bootstrap.sh first as described in START.md. Keep the prepared Alpine runtime for linking the keyboard.

The APK passed signature and archive checks. Host tests use synthetic RFB records. This workspace denied AF_UNIX socket creation during an x86-64 Xvnc smoke test. Android launch, desktop rendering, native app switching and boot remain unverified. Startup errors may show the last lines of session.log. If startup fails, capture that screen and the Android version.

## Third-party software

Components.txt lists Alpine package versions, licenses and upstream build recipes. PRoot 5.1.107.105 (GPL-2.0, https://github.com/termux/proot/tree/v5.1.107.105), talloc 2.5.0 (LGPL, https://talloc.samba.org/), libandroid-shmem 0.7 (see shmem-license.txt, https://github.com/termux/libandroid-shmem) are bundled independently. Build recipes are at https://github.com/termux/termux-packages/tree/master/packages. The NDK supplies android_native_app_glue. DejaVu Sans Mono supplies the raster glyphs. Package licenses remain with their respective authors. This is an experimental personal test build. Review corresponding source and notices before redistribution.

## Waydroid smoke test on Plasma Wayland

With Waydroid initialized and its container running, run bash test-waydroid.sh with the APK path. Wait for the IceWM taskbar, open Files, and launch Android Settings from the menu. Return with Recents and end the session using X. If the app exits, run sudo waydroid logcat and look for org.ande.desktop or Fatal signal. The helper checks installation and requests launch. Visual results need confirmation on the device.

To exercise the x86_64 assembly on a Linux host run gcc -O2 scale_test.c pixels.S -o scale_test && ./scale_test.
Run gcc -O2 test_pad.c -o test_pad && ./test_pad to test the trackpad state machine.

## 0.2.1 startup fix

The native launcher writes a fresh display 37 cookie to a private temporary file and atomically renames it before starting the desktop. Xvnc still requires the cookie. Its PID file lock is disabled because the desktop uses an app-private socket and some Android filesystems restrict hard links. The launcher passes the current session script directly to the shell, including on cached installations. The copy of /session in older desktop archives is unused. Keep existing app data when upgrading.

To test on a Linux host use a disposable directory with an empty tmp subdirectory. Compile test_auth.c and pass the parent directory as its sole argument. The test replaces tmp/ande.Xauthority there 50 times.

## System launcher fallback only (0.3)

Open X or press Back, then tap the Apps row to cycle through cascade, left half, right half and system default. Select Return to desktop. The setting persists across launches. Use the IceWM Android apps menu. ANDE requests bounds for new tasks using Android ActivityOptions. Android can ignore bounds or reuse an existing task. Try two different apps. The Android system or host compositor manages their windows. IceWM manages X11 clients only. ANDE's touch controls operate inside its own surface.

On KDE Wayland with Waydroid running, save work first. To enable multi-window mode for the whole Waydroid session, run these commands after installing the x86_64 APK.

    waydroid prop set persist.waydroid.multi_windows true
    waydroid session stop
    waydroid session start

Once Android is ready, run this in a second terminal.

    waydroid app launch org.ande.desktop

To revert, set the same property to false in a running session and restart that session. Test geometry on a Linux host with gcc -O2 test_layout.c -o test_layout && ./test_layout.
