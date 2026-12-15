#!/usr/bin/env bash
# 一键构建 mprpc
#
# 用法: ./autobuild.sh [-c] [-r] [-h]
#   -c  清空 build 目录后重新构建
#   -r  Release 构建（默认 Debug）
#   -h  显示帮助
#
# 产物: bin/        可执行文件
#       lib/        mprpc 库
#       lib/include 框架头文件
# muduo 不在默认路径时: MUDUO_ROOT=/path/to/muduo ./autobuild.sh

set -euo pipefail

# 以脚本所在目录为项目根目录，从任何位置执行都可以
ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${ROOT_DIR}/build"

usage() {
    echo "用法: $0 [-c] [-r] [-h]"
    echo "  -c  清空 build 目录后重新构建"
    echo "  -r  Release 构建（默认 Debug）"
    echo "  -h  显示帮助"
}

clean=0
build_type=Debug
while getopts "crh" opt; do
    case "${opt}" in
        c) clean=1 ;;
        r) build_type=Release ;;
        h) usage; exit 0 ;;
        *) usage >&2; exit 1 ;;
    esac
done

if [[ ${clean} -eq 1 ]]; then
    rm -rf "${BUILD_DIR}"
fi

cmake_args=(
    -DCMAKE_BUILD_TYPE="${build_type}"
    -DCMAKE_EXPORT_COMPILE_COMMANDS=ON # 供 clangd 使用
)

# 首次配置时优先使用 Ninja；已配置过的目录不能更换生成器
if [[ ! -f "${BUILD_DIR}/CMakeCache.txt" ]] && command -v ninja >/dev/null; then
    cmake_args+=(-G Ninja)
fi

if [[ -n "${MUDUO_ROOT:-}" ]]; then
    cmake_args+=(-DMUDUO_ROOT="${MUDUO_ROOT}")
fi

cmake -S "${ROOT_DIR}" -B "${BUILD_DIR}" "${cmake_args[@]}"
cmake --build "${BUILD_DIR}" --parallel "$(nproc)"

# 导出框架头文件，先删除旧目录，避免残留已删除的头文件
rm -rf "${ROOT_DIR}/lib/include"
cp -r "${ROOT_DIR}/src/include" "${ROOT_DIR}/lib/include"

echo "构建完成 (${build_type})"
