# ANDE 0.6 • X11 Android windows

Install the matching APK over the previous signed build. Allow about 1 GB of free space. End any current session first. ANDE uses its own X server, IceWM, ADB and scrcpy 3.2. No Termux, host scrcpy installation or Waydroid multi-window setting is needed. This is an experimental build.

## Trust and permissions

X11 setup is optional. The app adds Android's INTERNET permission for loopback sockets. Selecting setup and approving debugging gives ANDE and programs running in its desktop broad Android shell access. Only pair on a trusted device and network. Never share the pairing code or install untrusted desktop scripts in this environment. PRoot is not isolation. The connection target is fixed to 127.0.0.1. ADB's client/server channel uses a private Unix socket. The Android debug listener can still be accessible on your network. Keep wireless debugging off when finished.

## On Waydroid

Start ANDE in the running Android session. Open the IceWM menu, choose X11 setup > Connect Waydroid, then press Enter. Approve the Android prompt if shown. The built-in client tries this container's local ADB endpoint on port 5555. If the endpoint is disabled or inaccessible, this connection will fail. The ordinary system launcher still works. No need to turn off SELinux or weaken Android permissions.

## On Android 11+ phones

Enable Developer options and Wireless debugging on trusted Wi-Fi. Open Settings alongside ANDE in split screen, keeping the pairing dialog visible. Select X11 setup > Pair this phone. Enter the pairing port, then the pairing code when prompted. Next enter the connection port from the main Wireless debugging screen. The two ports usually differ. The 123 button at the top left toggles a numeric input strip for the focused X11 window. Use Reconnect phone with the current connection port for later sessions. Some phones block self-pairing or split screen.

## Launch and test

1. Select Android apps (X11) > Settings, then another compatible app such as Calculator. Each launch starts an SDL X11 client on display 37 with a separate Android virtual display. Each uses the package's default launch activity. App aliases can resolve to the same task.
2. Drag the IceWM title bar, resize, minimize, restore via the taskbar, then close. Resizing scales the 960 × 640 stream. Forwarded touch and keyboard events depend on the app and available input devices. Save work before closing because the virtual display and its tasks can be destroyed.
3. If you see a launch error, check the diagnostic window. Try one app at a time. In particular, Waydroid images may lack a working Android H.264 encoder. Protected content may be blank. Some apps refuse secondary displays. No audio capture or automatic clipboard sync is requested. Use Android apps (system) when needed.
4. Close app windows and select X11 setup > Stop local bridge. To revoke authorization, forget the pairing in Android debugging settings and disable wireless debugging. The stop command alone does not revoke pairing.

The native APK, IceWM client libraries, asset checks, command parsing and simulated setup flow were tested. Live pairing, rendering and input on a device remain unverified. See README.md for build notes. Run bash test_xapp.sh for a mocked launcher test. Both architectures have separate source folders. Build each from its own ANDE folder.
