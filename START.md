# ANDE 0.6.9 • Launcher icon

The launcher uses the supplied 13033.png artwork with its NsCDE background. Both project trees store the original PNG as res/drawable-nodpi/ande_art.png and res/mipmap-nodpi/ande.png. The adaptive resource adds a slate background and insets the artwork for Android launcher masks. The standard and round icon entries share that resource. Artwork and upstream components retain their respective rights and licenses.

Install the matching architecture over 0.6.8 after ending the active session. The desktop and input code are unchanged.

# ANDE 0.6.8 • Cursor and keyboard

Update the matching APK after ending the active desktop session. Open the session menu with Android Back or the upper-right X. Move the desktop cursor into the upper-left corner to reveal Keys alongside 123. Tap Keys for the floating X11 keyboard in IceWM or NsCDE. The menu also has Show keyboard. ANDE now draws the X server's RichCursor shape locally and updates the previous and new pointer areas.

## Hybrid cursor on Android

Select your regular Android launcher as Home first. Choose Hybrid cursor / Android in ANDE's session menu. Android will ask you to enable ANDE Cursor manually in Accessibility settings. The service can send gestures and navigation actions. It requests no window content or accessibility events. Only enable it if you trust this build. Return to ANDE and choose Hybrid cursor again. Android Home opens with a floating trackpad. This option works independently of Shizuku and uses Android's own keyboard outside X11.

Swipe across either half to steer. Tap the left half for a click or twice for a double click. Taps wait 275 ms for another tap. Tap the right half, use the secondary mouse button on the pad, or long press the pad for Tools. Hold sends a long press at the pointer. Other actions include Back, Home, Recents and scrolling. Tap the title to toggle Tools, or drag the title to uncover a target. Touch outside the pad still operates Android directly.

Triple-tap the pad in pointer view to exit without clicking, or tap OFF from either view. Screen off also ends the overlay. To revoke access disable ANDE Cursor in Android Accessibility settings. The pointer is an overlay sending touch gestures. It cannot provide native hover events or app-specific mouse menus. Android device testing is still needed, especially rotation, typing and gesture delivery.

For gesture timing tests compile TapTest.java together with intel/ANDE/TapSeries.java using javac -d tests and run java -cp tests org.ande.desktop.TapTest. Run gcc -O2 test.c -o test && ./test from intel/ANDE for the cursor protocol test.

## Previous release • ANDE 0.6.7 • Upstream NsCDE 2.3

Finish the active ANDE session, then update the APK in place. The initial desktop remains IceWM unless you previously selected NsCDE. On a new installation press Android Back, select Switch to NsCDE and wait for the setup terminal. Press Back > Show keyboard to enter setup answers. Back > Switch to IceWM returns to the other desktop. ANDE keeps the mode selection. The additional unpacked files use roughly 250 MB beyond 0.6.6, plus installation space.

The NsCDE mode now executes /usr/bin/nscde and upstream Main.fvwmconf using FVWM 2.7.0, the original Korn shell 93, the first-run bootstrap, FvwmScript tools and the upstream panel. User preferences live in /root/.NsCDE. The ANDE popup is added to the NsCDE root menu. The floating keyboard has a dedicated window style. The old /opt/nscde/Main is retained only as part of the previous asset layout and is no longer launched.

This is a device test build. PyQt5 image operations, dependency checks and the 2.3 version command were exercised on x86_64. The actual graphical session needs Android testing. Optional external Linux apps, screen lockers and extra GTK/Qt themes are not all bundled. Select installed tools such as xterm and xfe when configuring the desktop. Some desktop utilities may require Linux features outside the Android guest. A stopped window manager falls back to IceWM.

## Source and verification

Use the setup-tools.sh and bootstrap.sh instructions below, then prepare.sh and build.sh for the chosen architecture. prepare.sh also reads upstream.lock. Run python3 checkfull.py intel/ANDE-0.6.9-x86_64.apk or the corresponding ARM64 path. The x86_64 check runs code from the APK. Use it only with your trusted builds.

Upstream packages come from https://github.com/NsCDE/NsCDE/releases/tag/2.3. The native helper sources are from https://github.com/NsCDE/NsCDE/tree/2.3/src and are built against Alpine libraries. Header files under usr/include come from Alpine libxpm-dev and libxext-dev. The upstream FVWM menu and keyboard style additions are in pack_full.py and AndroidMenu. Runtime package URLs and hashes are in upstream.lock. Debian source packages are at https://deb.debian.org/debian/pool/main/k/ksh93u+m/ and https://deb.debian.org/debian/pool/main/g/glibc/. Alpine packaging recipes are at https://gitlab.alpinelinux.org/alpine/aports/-/tree/3.22-stable.

## Older version notes

# ANDE 0.6.6

Install over the preceding version after ending the old session. Android Back or the upper right X opens the session panel. Choose Switch to NsCDE or Switch to IceWM. IceWM is the first-run default. Selection is stored in /root/.ande-nscde inside the desktop and takes effect without restarting the X server. Save work before trying the switch. A stopped FVWM triggers IceWM fallback. Back still opens session controls if the front panel does not load.

The alternate desktop is a compact adaptation of NsCDE 2.3 on FVWM 2.7.0 with four desks, ANDE menus and a custom set of front panel actions. Click Apps or the desktop for launchers. Use the Windows button for the window list. The upstream setup wizard, Qt/GTK integration, style managers and Korn shell tools are omitted. The upstream NsCDE project by Hegel3DReloaded is available at https://github.com/NsCDE/NsCDE/tree/2.3. Modified Main and FrontPanel, upstream style, colors, fonts, icons and license files are in nscde/. FVWM sources are available through https://gitlab.alpinelinux.org/alpine/aports/-/tree/f27a63229c77357093c99a764d431a06a1fa5a7f/community/fvwm. See modes.lock for versioned Alpine packages and hashes.

In trackpad mode a stationary press of 380 ms or two close quick taps holds the button for that side. The first tap of a double tap still clicks. Move the pointer with additional swipes. Single taps do not release the hold. Double tap on the same side to release. This replaces automatic repeated clicking. Session controls, loss of focus, input cancellation and mode changes can clear a hold to avoid a stuck button.

Run the earlier build steps with the new prepare.sh, which downloads modes.lock dependencies. Run bash test_modes.sh in the relevant ANDE folder to simulate switching. Run python3 verify_modes.py path-to-apk to check packaged files. Actual FVWM display and Android touch behavior need device testing.

# ANDE 0.6.5

Exit your current desktop and install the matching update over it. In IceWM choose X11 setup > Use Shizuku, then Android apps (fast). This asks Android to launch a normal exported launcher activity in freeform mode using Shizuku. The system renders the app directly and handles its input. Window placement depends on the device and may be fullscreen. Use Android navigation or Recents to get back. ANDE's floating keyboard and trackpad only control the IceWM desktop. Shizuku approval is optional. If unavailable or the request is rejected, ANDE tries a normal Android launch. A timed-out request is not retried automatically.

Android apps (X11) keeps the app inside IceWM, with a 720x480 virtual display at 120 dpi and up to 30 frames per second. This trades pixel detail for less decoding and scaling at the default window size. Android apps (system) still uses the selected system layout.

The floating keyboard sends touch coordinates on finger down through a private named pipe, including additional fingers on the keyboard. It draws the full layout when it changes, rather than twice per letter. Ordinary letters no longer flash on press. Mouse input still uses X11. Shizuku receives no keyboard pipe. Keyboard tests use simulated X calls, including 10,000 ordered letter events. Device input latency, video frame rates and freeform launch have not been measured on Android.

# ANDE 0.6.4

Close the prior session and update in place. On the desktop move the pointer to the upper left for 123 or the upper right for the session X. Tap the visible button directly, or place the trackpad cursor on it and tap. Move away to hide it. Android Back also opens the session menu.

On return ANDE requests a complete desktop update. For the focused scrcpy window it attempts a capture reset with Alt+Shift+R, only if the X11 window PID identifies scrcpy and no keys are held. If a window stays black, focus it and use Back > Refresh app video. This keeps the existing window size and position. If the app left its virtual display or exited, close that window and reopen the app from IceWM. The reset cannot restore an exited app or protected content.

While stopped ANDE suspends new desktop framebuffer requests. The desktop renderer uses the requested damage rectangle, honors Android buffer expansion and skips an intermediate copy with overlays hidden. On x86_64 build the additional test with cc -O2 test_region.c pixels.S -o region and run ./region. Device testing is needed for display recovery and performance.

# ANDE 0.6.3

Install over 0.6.2. In trackpad mode, tap twice close together on the left half to repeat left clicks or on the right half to repeat right clicks at the cursor. The second tap must finish within 320 ms of the first release and start within 48 desktop pixels of the first tap. Both initial clicks go through. After 200 ms repeat starts at up to eight clicks per second. Missed intervals are skipped.

Watch the banner at the top. Tap anywhere once to stop without clicking again. Losing focus, pausing and opening session controls also cancel repetition. A single long press still drags. Direct mouse input and direct taps on the floating keyboard do not start repeat.

Run cc -O2 test_pad.c -o test-pad && ./test-pad in either ANDE directory to test the gesture logic.

# ANDE 0.6.2

Exit ANDE, update the matching APK in place and reopen the desktop. Choose Fastfetch in IceWM or type fastfetch in the desktop Terminal. Fastfetch 2.44.0 runs offline from Alpine. Its default logo is a question mark. Arguments go directly to the upstream binary. The separate Termux shell uses its own packages.

The keyboard now has a dedicated ? beside /. Package commands recreate the Android APT cache, including on existing installations. Rendering batches RFB reads and requests partial redraws when possible. Android may expand those regions. When X11 exits with an error, type y at the prompt to try the system launcher. For a blank window, close it and use Android apps (system).

For a source build, use prepare.sh to download the locked Fastfetch package before build.sh. See Fastfetch-LICENSE.txt. Tests cover simulated input and launch, display decoding, cache creation and package contents. Real Android video, latency and package downloads require device testing.

# ANDE 0.6.1 test update

Exit the desktop and install over the matching 0.6 build. Keep your app data. The update overlay replaces only the CLI, package setup scripts and X11 launch helpers. It leaves your home and installed package database in place.

Use Terminal > ande install fastfetch, then ande run fastfetch. The private bootstrap now reads only standard output for the numeric UID. Repeated identical linker configuration warnings are condensed for package operations. The Termux shell opens without waiting for setup. Interactive programs may still show warnings.

For Shizuku, choose X11 setup > Use Shizuku, then Android apps (X11) > Settings. Local TCP sockets now stay in the app. Three pipes carry video and control across Binder. If startup fails, check the launch dialog and /tmp/ande-display-error in Terminal. The host tests cover mocked launch, routing and installer behavior. Device streaming and live Android package installation remain unverified.

Read PACKAGES.md for ANDE 0.6.1 installation, package commands and build prerequisites.

# ANDE 0.5 • Floating keyboard and Shizuku

Install the matching APK as an update. Exit any current desktop session first. These are test builds.

## Keyboard

Choose Keyboard in the IceWM start menu or toolbar. Click an input field, then tap the English QWERTY keys directly. Mouse users can click keys. Move the window by its title bar, resize from the edge, or minimize it. Reopening Keyboard raises the existing window. Shift, Ctrl and Alt apply to the next key. Caps stays on until toggled. The 123 button remains a separate numeric strip. The keyboard uses XTEST within ANDE's X display and sends input to the focused X11 client. It is not an Android system IME. Apps launched via the ordinary system menu use their own keyboard.

## Optional Shizuku mode

1. Install and start Shizuku 13 or newer. On a non-rooted phone follow https://shizuku.rikka.app/guide/setup/ for initial pairing and startup.
2. Choose X11 setup > Use Shizuku. Approve ANDE in the Shizuku permission dialog if you trust it. If previously denied, check Authorized applications in Shizuku. Only a deliberate selection requests permission.
3. Wait for the connected notice, then select Android apps (X11) and launch a compatible app. The mode preference is saved. If Shizuku is running and ANDE is still authorized, ANDE attempts to bind again without a prompt. After reboot you normally need to start Shizuku again when using wireless debugging.
4. To leave this mode close your app windows and select X11 setup > Switch to ADB. Revoke the permission in Shizuku to remove ANDE's authorization. If a separate ADB session is already running, stop that bridge separately. Switching modes does not revoke an earlier Android pairing.

This grants privileged access. Only use a build you trust. ANDE remains an ordinary application. The Shizuku user service starts a fixed local scrcpy virtual display process from the APK and relays its video and control streams. It accepts no arbitrary shell command. Up to four streams are allowed. Programs inside ANDE share its environment, so do not run untrusted programs. The feature depends on device support for virtual displays, video encoding, local sockets and shell services. The underlying tools may behave differently on different Android versions. Use the ordinary system launcher if a particular app requires it.

The ADB fallback remembers the last successfully approved local port and retries it on launch. A changed debugging port can require Reconnect phone. Stop local bridge forgets the saved port. See the architecture-specific START-HERE.md for ADB details.

## Build

From the archive root run bash setup-tools.sh and bash bootstrap.sh once on x86_64 Linux. It checks the Eclipse compiler, Shizuku SDK 13.1.5 and Alpine development packages against tools.lock. Keep the directory hierarchy. Choose arm/ANDE or intel/ANDE and use its README.md with a complete prepare.sh build. Android build tools 35, android.jar API 35, NDK r27c and Java 21 were used. The launcher remains C and assembly, the X11 keyboard is C, and the optional Android Binder integration uses Java. The test signing key is not in this archive.

The Shizuku API is from https://github.com/RikkaApps/Shizuku-API and scrcpy 3.2 from https://github.com/Genymobile/scrcpy. The second dex is copied from the same scrcpy-server packaged inside the X11 runtime.

## Checks

Run bash test_xapp.sh and bash test_transport.sh in the architecture folder. For keyboard hit testing on a Linux host with X11 headers and libX11, run gcc -O2 -ffunction-sections -fdata-sections -Wl,--gc-sections test_keys.c -o testkeys -lX11 and then ./testkeys. These tests simulate key delivery and connection setup. They do not exercise a running Shizuku instance, real focus handling, or video streaming. Those need a physical device or a working Waydroid session.
