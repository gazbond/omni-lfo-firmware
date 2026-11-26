# Source from zsh/bash: source tools/dev-env.sh
# Project-local FMini-1 build tools; no global shell configuration changes.
export OMNI_FW_ROOT="$(cd "$(dirname "${BASH_SOURCE:-${(%):-%x}}")/.." && pwd)"
export PATH="$OMNI_FW_ROOT/.tools/venv/bin:$PATH"
export PYTHON="$OMNI_FW_ROOT/.tools/venv/bin/python"
export JIELI_TOOLCHAIN="$OMNI_FW_ROOT/.tools/jieli/toolchain"
export AC79_SDK="$OMNI_FW_ROOT/.tools/ac79-sdk"
export WASI_SDK="$OMNI_FW_ROOT/.tools/wasi-sdk-25.0-arm64-macos"
