# DAW Setup

ArpeSynthVST Pro is a VST3 instrument. The installer puts it in `C:\Program Files\Common Files\VST3`, which every VST3 host scans by default.

## General steps

1. Close your DAW and run the installer.
2. Open the DAW and rescan plug-ins if ArpeSynthVST Pro is not listed.
3. Create an instrument track and choose **ArpeSynthVST Pro** by **MetaGLSL**.
4. Arm the track and play.

## Where to rescan

| Host | Menu |
|---|---|
| Ableton Live | Options, Preferences, Plug-Ins, enable VST3 System Folders, Rescan |
| FL Studio | Options, Manage plugins, Find installed plugins |
| Cubase and Nuendo | Studio, VST Plug-in Manager, Rescan |
| Reaper | Options, Preferences, Plug-ins, VST, Re-scan |
| Studio One | Options, Locations, VST Plug-ins, Reset blocklist and rescan |
| Bitwig Studio | Dashboard, Settings, Locations |

## Tempo and automation

The arpeggiator, the synced LFOs and the delay follow the host tempo and position. Every control is available as an automation parameter.

## If the plug-in does not appear

- Check that the file `C:\Program Files\Common Files\VST3\ArpeSynthVST Pro.vst3` exists.
- Check that your host is 64-bit and supports VST3.
- Remove it from the host blocklist and rescan.
