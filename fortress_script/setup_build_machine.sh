#!/usr/bin/env bash
# Provision mesin build Fortress (Ubuntu 22.04, min 16GB RAM / 200GB disk)
set -euo pipefail

sudo apt-get update
sudo apt-get install -y git python3 python3-pip ninja-build pkg-config curl unzip \
  openjdk-17-jdk nodejs npm yarn libnss3-dev libatk-bridge2.0-dev libgtk-3-dev \
  libgbm-dev libu2f-udev

# Chromium Android build deps ( depot_tools )
git clone https://chromium.googlesource.com/chromium/tools/depot_tools.git ~/depot_tools
echo 'export PATH="$HOME/depot_tools:$PATH"' >> ~/.bashrc

# sysroot deps via install-build-deps
sudo apt-get install -y lsb-release
cd ~/ && echo "Jalankan: cd mises-browser-core && yarn && yarn browser_init"

cat <<'EOF'
Selesai provisioning. Lanjut:
  git clone https://github.com/DizT12/mises-browser-core.git fortress-browser
  cd fortress-browser && yarn && yarn browser_init   (target_os android ditambahkan ke .gclient)
EOF
