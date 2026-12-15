/* Force-included only when the host probes are built with MinGW (MSYS2
 * UCRT64), for PCs without a Linux toolchain. Maps the POSIX calls used by
 * the runtime to their Windows CRT equivalents. Not used for Vita builds or
 * for the Linux/WSL ASan+UBSan regression. */
#pragma once
#ifdef _WIN32
#include <direct.h>
#include <io.h>
#include <sys/stat.h>
#define mkdir(path, mode) _mkdir(path)
#define fsync(fd) _commit(fd)
#endif
