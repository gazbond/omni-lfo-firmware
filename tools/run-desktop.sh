#!/bin/zsh
# SPDX-License-Identifier: GPL-3.0-only
set -eu
cd "${0:A:h}/.."
source tools/dev-env.sh
python desktop/build.py
exec python -m http.server --bind 127.0.0.1 -d build/desktop 8790
