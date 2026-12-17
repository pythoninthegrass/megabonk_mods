"""C source that runs the pinned ELF's startup hooks once, in order, when the rebuilt image loads."""


def source(hooks: list[int]) -> str:
    """The startup entry `lift_startup` and a load-time constructor that calls it, over `hooks` in slot order.

    Each hook runs through the register-file convention and aborts by name if it returns with an unbalanced guest stack.
    It must follow the host source so the data constructor defined there runs first.
    """
    if not hooks:
        raise ValueError("no startup hooks")
    names = [f"sub_{address:x}" for address in hooks]
    declarations = "".join(f"void {name}(unsigned char *);\n" for name in sorted(set(names)))
    table = ", ".join(names)
    labels = ", ".join(f'"{name}"' for name in names)
    return f"""
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

{declarations}
static void (*const lift_startup_hooks[])(unsigned char *) = {{{table}}};
static const char *const lift_startup_names[] = {{{labels}}};
static pthread_once_t lift_startup_once = PTHREAD_ONCE_INIT;

static void lift_startup_run(void) {{
  for (size_t i = 0; i < sizeof lift_startup_hooks / sizeof *lift_startup_hooks; i++) {{
    _Alignas(16) unsigned char reg[8192] = {{0}};
    _Alignas(16) unsigned char stack[65536] = {{0}};
    uintptr_t rsp = (uintptr_t)(stack + sizeof stack - 8), returned;
    memcpy(reg + 32, &rsp, sizeof rsp);
    lift_startup_hooks[i](reg);
    memcpy(&returned, reg + 32, sizeof returned);
    if (returned != rsp + 8) {{
      fprintf(stderr, "lift_startup: guest stack imbalance in %s\\n", lift_startup_names[i]);
      abort();
    }}
  }}
}}

void lift_startup(void) {{ pthread_once(&lift_startup_once, lift_startup_run); }}

__attribute__((constructor)) static void lift_startup_at_load(void) {{ lift_startup(); }}
"""
