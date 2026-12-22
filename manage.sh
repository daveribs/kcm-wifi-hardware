#!/usr/bin/env bash
set -euo pipefail

BUILD_DIR="build"
PREFIX="/usr"
MODPROBE_CONF="/etc/modprobe.d/99-kcm-wifi-hardware.conf"

usage() {
    echo "Usage: $0 {install|uninstall}"
    exit 1
}

install_kcm() {
    echo "==> Configuring with CMake..."
    cmake -B "${BUILD_DIR}" -G Ninja \
        -DCMAKE_INSTALL_PREFIX="${PREFIX}" \
        -DKDE_INSTALL_USE_QT_SYS_PATHS=ON \
        -DCMAKE_BUILD_TYPE=Release

    echo "==> Building..."
    cmake --build "${BUILD_DIR}"

    echo "==> Installing (requires sudo)..."
    sudo cmake --install "${BUILD_DIR}"

    if command -v kbuildsycoca6 >/dev/null 2>&1; then
        echo "==> Refreshing KDE plugin cache..."
        kbuildsycoca6 --noincremental || true
    fi

    echo "==> Installed! Open System Settings -> Wi-Fi & Internet -> Wireless Hardware"
    echo "    Or run: kcmshell6 kcm_wifi_hardware"
}

uninstall_kcm() {
    if [[ ! -f "${BUILD_DIR}/install_manifest.txt" ]]; then
        echo "Error: ${BUILD_DIR}/install_manifest.txt not found."
        echo "If you deleted the build directory, re-run './manage.sh install' first or remove installed files manually."
        exit 1
    fi

    echo "==> Removing installed files (requires sudo)..."
    sudo xargs -r rm -v < "${BUILD_DIR}/install_manifest.txt"

    if [[ -f "${MODPROBE_CONF}" ]]; then
        read -r -p "Remove saved driver config ${MODPROBE_CONF}? [y/N] " reply
        if [[ "${reply}" =~ ^[Yy]$ ]]; then
            sudo rm -v "${MODPROBE_CONF}"
        fi
    fi

    if command -v kbuildsycoca6 >/dev/null 2>&1; then
        echo "==> Refreshing KDE plugin cache..."
        kbuildsycoca6 --noincremental || true
    fi

    echo "==> Uninstalled cleanly."
}

[[ $# -eq 1 ]] || usage

case "$1" in
    install)   install_kcm ;;
    uninstall) uninstall_kcm ;;
    *)         usage ;;
esac
