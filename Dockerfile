# =============================================================================
# LLVM + MLIR 学习项目的开发环境镜像
# =============================================================================
# 基于本地已有的 Ubuntu 24.04 devcontainer 基础镜像（不下载新镜像）。
# 在此基础上用 apt 安装 LLVM/MLIR 18 工具链。
#
# 为什么用这个基础镜像？
#   - 它已经在本地缓存，Docker 拉取镜像源当前是坏的，我们绕开它。
#   - 容器内的 apt 走 Ubuntu 官方仓库（经华为云镜像加速），与 Docker Hub 无关。
#
# 关于用户：该基础镜像里已经有一个 uid=1000 的非 root 用户叫 vscode（devcontainer 惯例）。
# 我们直接复用它，不另建 dev，避免 uid/gid 冲突。
# =============================================================================

# 这是你本地已有的镜像；如果镜像名变了，改这一行即可。
ARG BASE_IMAGE=swr.cn-north-4.myhuaweicloud.com/ddn-k8s/mcr.microsoft.com/devcontainers/base:ubuntu-24.04
FROM ${BASE_IMAGE}

# 以 root 身份装系统级软件。
USER root

# 设置 apt 用华为云镜像源（已实测可用，速度快），并关闭交互提问避免构建卡住。
RUN sed -i 's|http://archive.ubuntu.com/ubuntu|https://repo.huaweicloud.com/ubuntu|g' /etc/apt/sources.list.d/*.sources 2>/dev/null || true \
    && sed -i 's|http://security.ubuntu.com/ubuntu|https://repo.huaweicloud.com/ubuntu|g' /etc/apt/sources.list.d/*.sources 2>/dev/null || true \
    && if [ -f /etc/apt/sources.list ]; then \
        sed -i 's|http://archive.ubuntu.com/ubuntu|https://repo.huaweicloud.com/ubuntu|g; s|http://security.ubuntu.com/ubuntu|https://repo.huaweicloud.com/ubuntu|g' /etc/apt/sources.list; \
    fi \
    && apt-get update \
    && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
        # ---- 编译器 ----
        clang-18 \
        # ---- LLVM 18 开发库（含 llvm-config-18、IRBuilder 等头文件）----
        llvm-18-dev \
        # ---- MLIR 18 开发库 + 工具（mlir-opt-18 / mlir-translate-18）----
        libmlir-18-dev \
        mlir-18-tools \
        # ---- 构建工具 ----
        cmake \
        ninja-build \
        pkg-config \
        build-essential \
        # ---- 调试 / 运行时 ----
        lldb-18 \
        zlib1g-dev \
        # ---- 其它 ----
        python3 \
        ca-certificates \
        vim \
        less \
    && rm -rf /var/lib/apt/lists/*

# 把 LLVM/MLIR 的可执行目录加入 PATH，这样可以直接用 clang++、llvm-config、mlir-opt 等。
ENV PATH=/usr/lib/llvm-18/bin:${PATH}
ENV CC=clang-18
ENV CXX=clang++

# 让系统知道 LLVM/MLIR 的共享库位置（libLLVM-18.so、libMLIR.so.18.1 等），
# 否则运行 MLIR 程序时要手动设 LD_LIBRARY_PATH。
RUN ldconfig /usr/lib/llvm-18/lib

# 切回非 root 用户 vscode（镜像里已存在，uid=1000），并配置免密 sudo。
RUN echo "vscode ALL=(ALL) NOPASSWD:ALL" >> /etc/sudoers.d/vscode \
    && chmod 0440 /etc/sudoers.d/vscode

USER vscode
WORKDIR /workspace

# 构建完成后打印一下版本，方便确认工具链就绪。
RUN echo "=== 工具链版本 ===" \
    && clang++ --version | head -1 \
    && llvm-config-18 --version \
    && mlir-opt-18 --version | head -1 \
    && cmake --version | head -1 \
    && ninja --version
