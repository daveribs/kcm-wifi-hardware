# Wireless Hardware KCM (`kcm-wifi-hardware`)

A KDE Plasma 6 System Settings module (KCM) that provides a Windows Device Manager–style interface for inspecting and configuring hardware-level Wi-Fi adapter settings on Linux.

It registers under **Wi-Fi & Internet** as a 4th entry below *Wi-Fi & Networking*, *Firewall*, and *Proxy*.

## Features

- **Hardware Discovery**: Enumerates wireless interfaces from `/sys/class/net/*/wireless` and reads driver, firmware, and bus info via `sysfs` and `ethtool`.
- **Generic Driver Parameter Parser**: Dynamically inspects the active kernel module via `modinfo -p` and `/sys/module/<driver>/parameters/`, rendering switches, spinboxes, or text fields for any Wi-Fi driver (`iwlwifi`, `mt7921e`, `rtw89`, `ath11k`, etc.).
- **Runtime Controls**: Toggles `nl80211`/`iw` settings such as power save and regulatory domain immediately.
- **Administrative Up/Down**: Brings the selected interface up or down immediately (`ip link set dev <iface> up|down`). The state is not kept across reboots.
- **KAuth / Polkit Helper**: Persists module options to `/etc/modprobe.d/99-kcm-wifi-hardware.conf` with optional driver reload.

## Dependencies (Arch / CachyOS)

```bash
sudo pacman -S --needed cmake ninja extra-cmake-modules qt6-base qt6-declarative kf6-kcmutils kf6-kcoreaddons kf6-ki18n kf6-kauth kirigami ethtool iproute2 iw kmod
```

## Install / Uninstall

```bash
chmod +x manage.sh
./manage.sh install
```

To uninstall cleanly:

```bash
./manage.sh uninstall
```

You can launch the module directly without opening System Settings:

```bash
kcmshell6 kcm_wifi_hardware
```
