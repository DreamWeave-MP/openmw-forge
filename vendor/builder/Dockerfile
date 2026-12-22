FROM docker.io/almalinux/9-base:9.5-20250519
# The 9.7 glibc 2.34 backport exports selected GLIBC_2.35 symbols that
# pre-backport EL9 installations lack. A dated base tag is not enough: DNF
# repositories float unless all AlmaLinux channels are pinned as well.
# The 9.5 vault predates this backport and contains GCC Toolset 13.
RUN rm -f /etc/yum.repos.d/*.repo \
    && printf '%s\n' \
      '[baseos]' 'name=AlmaLinux 9.5 BaseOS' 'baseurl=https://vault.almalinux.org/9.5/BaseOS/$basearch/os/' 'enabled=1' 'gpgcheck=1' 'gpgkey=file:///etc/pki/rpm-gpg/RPM-GPG-KEY-AlmaLinux-9' \
      '[appstream]' 'name=AlmaLinux 9.5 AppStream' 'baseurl=https://vault.almalinux.org/9.5/AppStream/$basearch/os/' 'enabled=1' 'gpgcheck=1' 'gpgkey=file:///etc/pki/rpm-gpg/RPM-GPG-KEY-AlmaLinux-9' \
      '[crb]' 'name=AlmaLinux 9.5 CRB' 'baseurl=https://vault.almalinux.org/9.5/CRB/$basearch/os/' 'enabled=0' 'gpgcheck=1' 'gpgkey=file:///etc/pki/rpm-gpg/RPM-GPG-KEY-AlmaLinux-9' \
      '[extras]' 'name=AlmaLinux 9.5 Extras' 'baseurl=https://vault.almalinux.org/9.5/extras/$basearch/os/' 'enabled=1' 'gpgcheck=1' 'gpgkey=file:///etc/pki/rpm-gpg/RPM-GPG-KEY-AlmaLinux-9' \
      > /etc/yum.repos.d/forge-almalinux-9.5.repo
# Preflight BEFORE provisioning the full C++ toolchain or building Autoconf.
# Some older EL9 glibc RPMs already define a GLIBC_2.35 version node.
# Version-node greps incorrectly reject those historical builds. Instead,
# reject *defined* exports of the specific RHEL 9.7 backported functions that
# introduced the portability regression. The SDK/release ABI scanner still
# rejects EVERY imported GLIBC version greater than 2.34, not just these names.
# nm is provided by binutils. The RPM identifiers are logged for diagnosis.
RUN dnf install -y binutils \
    && rpm -q glibc glibc-common \
    && nm -D --defined-only /lib64/libc.so.6 /lib64/ld-linux-x86-64.so.2 > /tmp/forge-glibc-exports.txt \
    && if grep -E '(^|[[:space:]])(__epoll_pwait2_time64|__memcmpeq|_dl_find_object|epoll_pwait2|posix_spawn_file_actions_addtcsetpgrp_np|posix_spawnattr_tcgetpgrp_np|posix_spawnattr_tcsetpgrp_np)@{1,2}GLIBC_2[.]35($|[[:space:]])' /tmp/forge-glibc-exports.txt; then \
         echo 'ERROR: builder libc exposes post-baseline GLIBC_2.35 function exports'; \
         exit 1; \
       fi \
    && rm /tmp/forge-glibc-exports.txt
# Build tooling belongs to the image layer, not every short-lived worker.
RUN dnf install -y epel-release dnf-plugins-core
RUN dnf config-manager --set-enabled crb
# AlmaLinux 9 ships curl-minimal; full curl conflicts with the base RPM.
RUN dnf install -y git tar gzip p7zip zip unzip curl-minimal gcc-toolset-13 ninja-build ccache lld \
    perl autoconf autoconf-archive automake libtool nasm pkgconfig mesa-libGL-devel \
    mesa-libEGL-devel vulkan-loader-devel libXcursor-devel libXi-devel libX11-devel libXft-devel libXext-devel \
    libxkbcommon-devel libxkbcommon-x11 wayland-devel texinfo gettext-devel \
    kernel-headers python3 python3-pip make patch libstdc++ \
    libxcb xcb-util xcb-util-image xcb-util-keysyms xcb-util-wm \
    xcb-util-renderutil xcb-util-cursor && dnf clean all
# AlmaLinux 9.5's validation layer (1.3.283) does not follow timeline-semaphore waits,
# so it reports write-after-write hazards between frames that OpenMW does wait for.
# Take the layer, and the SPIRV-Tools it was built with, from the 9.7 vault. The layer
# RPM names no SPIRV-Tools version, so DNF alone would keep the 9.5 one. includepkgs
# keeps the rest of 9.7, its glibc above all, out of this image. Tests load the layer;
# releases do not ship it.
RUN printf '%s\n' \
      '[forge-validation]' 'name=AlmaLinux 9.7 AppStream (Vulkan validation only)' 'baseurl=https://vault.almalinux.org/9.7/AppStream/$basearch/os/' 'enabled=0' 'gpgcheck=1' 'gpgkey=file:///etc/pki/rpm-gpg/RPM-GPG-KEY-AlmaLinux-9' 'includepkgs=vulkan-validation-layers,spirv-tools-libs' \
      > /etc/yum.repos.d/forge-validation-9.7.repo \
    && dnf install -y --enablerepo=forge-validation \
      vulkan-validation-layers-1.4.313.0-1.el9 spirv-tools-libs-2025.2-1.el9 \
    && rpm -q vulkan-validation-layers-1.4.313.0-1.el9 spirv-tools-libs-2025.2-1.el9 \
    && python3 -c 'import ctypes, os; ctypes.CDLL("libVkLayer_khronos_validation.so", mode=os.RTLD_NOW)' \
    && dnf clean all
# Verify again after all DNF transactions: later installs must not replace
# libc with the specific RHEL 9.7 GLIBC_2.35 backport exports.
RUN rpm -q glibc glibc-common \
    && nm -D --defined-only /lib64/libc.so.6 /lib64/ld-linux-x86-64.so.2 > /tmp/forge-glibc-exports.txt \
    && if grep -E '(^|[[:space:]])(__epoll_pwait2_time64|__memcmpeq|_dl_find_object|epoll_pwait2|posix_spawn_file_actions_addtcsetpgrp_np|posix_spawnattr_tcgetpgrp_np|posix_spawnattr_tcsetpgrp_np)@{1,2}GLIBC_2[.]35($|[[:space:]])' /tmp/forge-glibc-exports.txt; then \
         echo 'ERROR: C++ toolchain provisioning introduced post-baseline GLIBC_2.35 exports'; \
         exit 1; \
       fi \
    && rm /tmp/forge-glibc-exports.txt
# OpenMW requires CMake 3.28 and AlmaLinux 9.5 ships 3.26. Kitware's portable
# release is checked against its published SHA-256 and lands in /usr/local,
# ahead of /usr/bin. vcpkg still downloads the CMake it pins for itself.
RUN curl --fail --location --retry 3 -o /tmp/cmake-3.31.12.tar.gz \
      https://github.com/Kitware/CMake/releases/download/v3.31.12/cmake-3.31.12-linux-x86_64.tar.gz \
    && echo '0dc2e9a6860f06bf10bd8fadc03e35d9eeb4df46e33763a7e480e987758f385c  /tmp/cmake-3.31.12.tar.gz' | sha256sum --check - \
    && tar xzf /tmp/cmake-3.31.12.tar.gz -C /usr/local --strip-components=1 \
    && rm /tmp/cmake-3.31.12.tar.gz \
    && cmake --version | grep -Fx 'cmake version 3.31.12'
# vcpkg requires Autoconf 2.72. Build it ONCE in the cached image rather than
# recompiling it in each disposable dependency worker. Verify before extraction.
RUN curl --fail --location --retry 3 -o /tmp/autoconf-2.72.tar.gz \
      https://ftp.gnu.org/gnu/autoconf/autoconf-2.72.tar.gz \
    && echo '3f71d459e2127ef2c98b37f11f5284f0c92318ad8d31c5b6034bed370adfe9f3d0f7a12f87e2efced06c11e2a159de4d4a292b751104e83daf11342f25ba9721  /tmp/autoconf-2.72.tar.gz' | sha512sum --check - \
    && tar xzf /tmp/autoconf-2.72.tar.gz -C /tmp \
    && cd /tmp/autoconf-2.72 && ./configure --prefix=/usr/local \
    && make -j2 && make install \
    && rm -rf /tmp/autoconf-2.72 /tmp/autoconf-2.72.tar.gz
