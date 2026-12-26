#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/prctl.h>
#include <sys/syscall.h>
#include <unistd.h>

#ifndef MFD_CLOEXEC
#define MFD_CLOEXEC 0x0001U
#endif
#ifndef MFD_ALLOW_SEALING
#define MFD_ALLOW_SEALING 0x0002U
#endif
#ifndef F_ADD_SEALS
#define F_ADD_SEALS 1033
#endif
#ifndef F_SEAL_SEAL
#define F_SEAL_SEAL 0x0001
#define F_SEAL_SHRINK 0x0002
#define F_SEAL_GROW 0x0004
#define F_SEAL_WRITE 0x0008
#endif

static int memfd_create_compat(const char *name, unsigned int flags) {
#ifdef SYS_memfd_create
  return (int)syscall(SYS_memfd_create, name, flags);
#else
  errno = ENOSYS;
  return -1;
#endif
}

int main(int argc, char **argv) {
  if (argc < 3) {
    fprintf(stderr, "usage: memfd-exec <name> <binary> [args...]\n");
    return 2;
  }

  const char *name = argv[1];
  const char *path = argv[2];
  int src = open(path, O_RDONLY);
  if (src < 0) {
    perror("open");
    return 1;
  }

  int fd = memfd_create_compat(name, MFD_CLOEXEC | MFD_ALLOW_SEALING);
  if (fd < 0) {
    perror("memfd_create");
    close(src);
    return 1;
  }

  char buf[1 << 16];
  for (;;) {
    ssize_t n = read(src, buf, sizeof buf);
    if (n == 0) break;
    if (n < 0) {
      if (errno == EINTR) continue;
      perror("read");
      return 1;
    }
    ssize_t off = 0;
    while (off < n) {
      ssize_t w = write(fd, buf + off, (size_t)(n - off));
      if (w < 0) {
        if (errno == EINTR) continue;
        perror("write");
        return 1;
      }
      off += w;
    }
  }
  close(src);

  /* Seal the image so nothing can rewrite it in place after exec. */
  if (fcntl(fd, F_ADD_SEALS, F_SEAL_WRITE | F_SEAL_SHRINK | F_SEAL_GROW | F_SEAL_SEAL) < 0) {
    perror("F_ADD_SEALS");
    return 1;
  }

  /* /proc/<pid>/comm should show the innocuous name, not "memfd-exec".
     The exec'd program may set its own name again; this covers the gap. */
  prctl(PR_SET_NAME, name, 0, 0, 0);

  argv[2] = (char *)name;
  fexecve(fd, &argv[2], environ);
  perror("fexecve");
  return 1;
}
