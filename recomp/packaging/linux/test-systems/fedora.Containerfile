# D24L: Fedora with a desktop's OpenGL and no developer tools.
FROM registry.fedoraproject.org/fedora:43
RUN dnf install -y --setopt=install_weak_deps=False libglvnd-glx libglvnd-egl mesa-libGL mesa-libEGL mesa-dri-drivers && dnf clean all
