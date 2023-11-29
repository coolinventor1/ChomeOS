#include <signal.h>
#include <sys/mman.h>
#define ISOLATED_PKEY 1
size_t kSigaltstackSize = 64 * 1024;
size_t PAGE_SZ = 0x1000;
inline __attribute__((always_inline))
void EnablePkeyAccess() {
  asm volatile(".byte 0x0f,0x01,0xef\n\t"
      : : "a" (0), "c" (0), "d" (0));
}
inline __attribute__((always_inline))
void DisablePkeyAccess() {
  asm volatile(".byte 0x0f,0x01,0xef\n\t"
      : : "a" (PKEY_DISABLE_WRITE << (2*1)), "c" (0), "d" (0));
}
void HandleSignal(int signum, siginfo_t* info, void* context) {
  // TODO: the compiler will add code in the function prologue that accesses
  //       the stack before we have a chance to change the pkey permissions.
  //       We'll have to write this function in a separate file in pure
  //       assembly (or try to find some compiler attributes that prevent
  //       stack access).
  EnablePkeyAccess();
  printf("In handleSignal\n");
}
bool InstallSignalHandler() {
  // TODO: should we have guard pages around the stack?
  //       Probably fine without, but need to think about it.
  //       The same applies to the stack in isolated_thread.
  void* stack = mmap(0, kSigaltstackSize, PROT_READ|PROT_WRITE, MAP_ANONYMOUS|MAP_PRIVATE|MAP_STACK, -1, 0);
  if (stack == MAP_FAILED) {
    perror("mmap(sigaltstack) failed");
    return false;
  }
  if (pkey_mprotect(stack, kSigaltstackSize, PROT_READ | PROT_WRITE,
                    ISOLATED_PKEY) != 0) {
    perror("pkey_mprotect(sigaltstack) failed");
    return false;
  }
  const stack_t stack_descriptor = {
    .ss_sp = stack,
    .ss_flags = 0,
    .ss_size = kSigaltstackSize,
  };
  if (sigaltstack(&stack_descriptor, NULL) != 0) {
    perror("sigaltstack");
    return false;
  }
  struct sigaction action;
  action.sa_sigaction = HandleSignal;
  action.sa_flags = SA_SIGINFO | SA_ONSTACK;
  sigemptyset(&action.sa_mask);
  if (sigaction(SIGUSR1, &action, NULL) != 0) {
    perror("sigaction");
    return false;
  }
  return true;
}
int main(int argc, char *argv[]) {
  int pkey = pkey_alloc(0, PKEY_DISABLE_WRITE);
  if (pkey != ISOLATED_PKEY) {
    perror("pkey_alloc failed");
    return 1;
  }
  if (!InstallSignalHandler()) {
    return 1;
  }
  // TODO: this poc doesn't work. It requires pkey access in the current thread
  //       The difference between with/without the following line is that we
  //       either segfault in the syscall (failure) or we segfault at the
  //       beginning of the signal handler (success).
  //EnablePkeyAccess();
  if (raise(SIGUSR1) != 0) {
    perror("raise");
    return 1;
  }
  return 0;
}
