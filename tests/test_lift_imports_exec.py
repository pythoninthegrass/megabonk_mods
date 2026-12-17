"""Execute lifted bodies that call generated import stubs; every binary runs as a subprocess with a timeout."""

import lift_abi as abi
import lift_imports as li
import lift_probe as lp
import lift_sdk as sdk
import os
import pcode_lift as pl
import pytest
import signal
import subprocess
import sys
import test_pcode_lift as t

pytestmark = pytest.mark.skipif(
    sys.platform != "darwin" or os.uname().machine != "arm64" or not (lp.LLVM / "clang").exists(),
    reason="needs native arm64 macOS and LLVM",
)

CALLER = 0x2000
STUB = 0x5000
IMAGE_BODY = 0x3000
IMAGE_STUB = 0x5800


@pytest.fixture(scope="module")
def measured():
    return sdk.load()


def caller(start, stub):
    """A lifted body that calls one stub and returns, the shape a PLT call has in lifted code."""
    return {
        **t.body(
            t.insn(start, 5, t.op("CALL", None, f"ram,{stub:x},8")),
            t.insn(start + 5, 1, t.op("RETURN", None, "register,288,8")),
            start=start,
        ),
        "undecoded": 0,
    }


def returns_seven(start):
    """An image function: rax = 7, then the pop of the return address a `ret` performs."""
    ops = [
        t.op("COPY", "register,0,8", "const,7,8"),
        t.op("INT_ADD", "register,20,8", "register,20,8", "const,8,8"),
        t.op("RETURN", None, "register,288,8"),
    ]
    return {**t.body(t.insn(start, 6, *ops), start=start), "undecoded": 0}


def build(tmp_path, view, imports, driver, shared=False):
    """Lift one caller per export, define every stub, and link them with a driver; returns the output path.

    `imports` is (export name, signature, import name); each gets its own caller body and stub address.
    """
    stubs = {STUB + 0x10 * i: name for i, (_, _, name) in enumerate(imports)}
    stubs[IMAGE_STUB] = "il2cpp_seven"
    plan = li.plan_stubs(view, stubs, {"il2cpp_seven": IMAGE_BODY}, {IMAGE_BODY})
    exports, bodies = [], [returns_seven(IMAGE_BODY)]
    for i, (export, signature, _) in enumerate(imports):
        exports.append(abi.Binding(CALLER + 0x10 * i, export, signature))
        bodies.append(caller(CALLER + 0x10 * i, STUB + 0x10 * i))
    exports.append(abi.Binding(CALLER + 0x10 * len(imports), "call_seven", abi.Signature((), "u64")))
    bodies.append(caller(CALLER + 0x10 * len(imports), IMAGE_STUB))
    lifted = [pl.lift_body(row) for row in bodies]
    ir, shim, source = tmp_path / "lifted.ll", tmp_path / "shim.c", tmp_path / "driver.c"
    ir.write_text(pl.module_for(lifted))
    shim.write_text(
        abi.generate(exports, plan.imports, callable_bodies=[IMAGE_BODY], aliases=plan.aliases)
        + li.abort_source(plan.rows)
        + "\n"
        + li.abort_stubs(plan.rows)
        + "\n"
    )
    source.write_text(driver)
    out = tmp_path / ("libimports.dylib" if shared else "imports")
    flags = ["-dynamiclib", "-Wl,-undefined,error"] if shared else []
    subprocess.run(
        [lp.LLVM / "clang", "-arch", "arm64", "-O2", *flags, ir, shim, source, "-o", out],
        check=True,
        capture_output=True,
        text=True,
        timeout=120,
    )
    return out, plan


def run(exe, *args):
    return subprocess.run([str(exe), *args], capture_output=True, text=True, timeout=30)


FORWARDING = [
    ("call_abs", abi.Signature(("i32",), "i32"), "abs"),
    ("call_strlen", abi.Signature(("ptr",), "u64"), "strlen"),
    ("call_atan2", abi.Signature(("f64", "f64"), "f64"), "atan2"),
    ("call_memchr", abi.Signature(("ptr", "i32", "u64"), "ptr"), "memchr"),
    ("call_sinf", abi.Signature(("f32",), "f32"), "sinf"),
]
DRIVER = """
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
int32_t call_abs(int32_t);
uint64_t call_strlen(void *);
double call_atan2(double, double);
void *call_memchr(void *, int32_t, uint64_t);
float call_sinf(float);
uint64_t call_seven(void);
int main(void) {
  char text[] = "hello";
  printf("%d %llu %.6f %d %.6f %llu\\n", call_abs(-5), (unsigned long long)call_strlen(text), call_atan2(1.0, 1.0),
         (int)((char *)call_memchr(text, 'l', 5) - text), call_sinf(0.5f), (unsigned long long)call_seven());
  return 0;
}
"""


@pytest.fixture(scope="module")
def forwarding(tmp_path_factory, measured):
    exe, plan = build(tmp_path_factory.mktemp("forward"), measured, FORWARDING, DRIVER)
    return exe, plan


def test_a_bound_import_forwards_integer_pointer_double_and_float_arguments_and_results(forwarding):
    result = run(forwarding[0])
    assert result.returncode == 0, result.stderr
    assert result.stdout.split()[:5] == ["5", "5", "0.785398", "2", f"{__import__('math').sin(0.5):.6f}"]


def test_a_stub_of_a_function_the_image_defines_forwards_to_that_body(forwarding):
    assert run(forwarding[0]).stdout.split()[5] == "7"
    assert forwarding[1].aliases == {IMAGE_STUB: IMAGE_BODY}


REFUSED = [
    ("call_fseek", "fseek", "record parameter"),
    ("call_sprintf", "sprintf", "variadic"),
    ("call_read", "getifaddrs", sdk.OUTSIDE),
    ("call_ctype", "__ctype_b_loc", sdk.ABSENT),
]
REFUSED_DRIVER = """
#include <stdint.h>
#include <string.h>
uint64_t call_fseek(void);
uint64_t call_sprintf(void);
uint64_t call_read(void);
uint64_t call_ctype(void);
uint64_t call_seven(void);
int main(int argc, char **argv) {
  if (!strcmp(argv[1], "fseek")) return (int)call_fseek();
  if (!strcmp(argv[1], "sprintf")) return (int)call_sprintf();
  if (!strcmp(argv[1], "getifaddrs")) return (int)call_read();
  if (!strcmp(argv[1], "ctype")) return (int)call_ctype();
  return 0;
}
"""


@pytest.fixture(scope="module")
def refused(tmp_path_factory, measured):
    imports = [(export, abi.Signature((), "u64"), name) for export, name, _ in REFUSED]
    return build(tmp_path_factory.mktemp("refused"), measured, imports, REFUSED_DRIVER)[0]


@pytest.mark.parametrize(
    "mode, name, reason",
    [
        ("fseek", "fseek", "record parameter"),
        ("sprintf", "sprintf", "variadic"),
        ("getifaddrs", "getifaddrs", sdk.OUTSIDE),
        ("ctype", "__ctype_b_loc", sdk.ABSENT),
    ],
)
def test_a_refused_import_aborts_naming_the_symbol_and_the_reason(refused, mode, name, reason):
    result = run(refused, mode)
    assert result.returncode == -signal.SIGABRT
    assert f"lift_import_refused: {name}: {reason}" in result.stderr


def test_a_dylib_defines_every_stub_and_loads_in_a_fresh_process(tmp_path_factory, measured):
    work = tmp_path_factory.mktemp("dylib")
    dylib, _ = build(work, measured, FORWARDING, "int unused_main_marker;\n", shared=True)
    undefined = subprocess.run([lp.LLVM / "llvm-nm", "-u", dylib], capture_output=True, text=True, check=True).stdout
    assert not [line for line in undefined.split() if line.lstrip("_").startswith("sub_")]
    arch = subprocess.run(["lipo", "-archs", str(dylib)], capture_output=True, text=True, check=True).stdout.split()
    assert arch == ["arm64"]
    loader = work / "loader.c"
    loader.write_text(
        '#include <dlfcn.h>\n#include <stdio.h>\nint main(int c, char **v) { return dlopen(v[1], RTLD_NOW) ? 0 : (puts(dlerror()), 1); }\n'
    )
    program = work / "loader"
    subprocess.run([lp.LLVM / "clang", "-arch", "arm64", loader, "-o", program], check=True, capture_output=True, timeout=60)
    result = run(program, str(dylib))
    assert result.returncode == 0, result.stdout + result.stderr


ATEXIT_STUBS = {0x5000: "__cxa_atexit", 0x5010: "__cxa_finalize"}

ATEXIT_DRIVER = """
#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int32_t import___cxa_atexit(void *, void *, void *);
void import___cxa_finalize(void *);

static atomic_int logged;
static int ids[256];
static uintptr_t args[256];

static void record(int id, unsigned char *reg) {
    uint64_t arg, rsp;
    memcpy(&arg, reg + 0x38, 8);
    int at = atomic_fetch_add(&logged, 1);
    ids[at] = id;
    args[at] = (uintptr_t)arg;
    memcpy(&rsp, reg + 32, 8);
    rsp += 8;
    memcpy(reg + 32, &rsp, 8);
}
#define DTOR(n) static void d##n(unsigned char *reg) { record(n, reg); }
DTOR(1)
DTOR(2)
DTOR(3)
DTOR(4)
static void bad(unsigned char *reg) { (void)reg; }

static int fail_next_alloc;
void *lift_atexit_alloc(size_t size) { return fail_next_alloc ? (fail_next_alloc = 0, NULL) : malloc(size); }

static void report(const char *label) {
    printf("%s ", label);
    for (int i = 0; i < atomic_load(&logged); i++) printf("%d:%llu ", ids[i], (unsigned long long)args[i]);
    printf("\\n");
}

static void *registerer(void *arg) {
    for (int i = 0; i < 50; i++) {
        if (import___cxa_atexit((void *)(uintptr_t)d1, (void *)(uintptr_t)(100 + i), (void *)(uintptr_t)1)) abort();
    }
    (void)arg;
    return NULL;
}

int main(int argc, char **argv) {
    void *a = (void *)0xAAAA, *b = (void *)0xBBBB;
    if (!strcmp(argv[1], "lifo")) {
        if (import___cxa_atexit((void *)(uintptr_t)d1, (void *)11, a)) return 1;
        if (import___cxa_atexit((void *)(uintptr_t)d2, (void *)22, a)) return 1;
        if (import___cxa_atexit((void *)(uintptr_t)d3, (void *)33, b)) return 1;
        if (import___cxa_atexit((void *)(uintptr_t)d4, (void *)44, NULL)) return 1;
        if (import___cxa_atexit(NULL, (void *)55, NULL)) return 1;
        import___cxa_finalize(a);
        if (atomic_load(&logged) != 2) return 2;
        import___cxa_finalize(a);
        if (atomic_load(&logged) != 2) return 2;
        import___cxa_finalize(NULL);
        report("lifo");
        return 0;
    }
    if (!strcmp(argv[1], "imbalance")) {
        import___cxa_atexit((void *)(uintptr_t)bad, NULL, NULL);
        import___cxa_finalize(NULL);
        return 0;
    }
    if (!strcmp(argv[1], "threads")) {
        pthread_t first, second;
        if (pthread_create(&first, NULL, registerer, NULL) || pthread_create(&second, NULL, registerer, NULL)) return 1;
        if (pthread_join(first, NULL) || pthread_join(second, NULL)) return 1;
        import___cxa_finalize(NULL);
        return atomic_load(&logged) == 100 ? 0 : 2;
    }
    if (!strcmp(argv[1], "oom")) {
        fail_next_alloc = 1;
        int first = import___cxa_atexit((void *)(uintptr_t)d1, (void *)11, NULL);
        import___cxa_finalize(NULL);
        printf("oom %d %d\\n", first, atomic_load(&logged));
        return 0;
    }
    return 3;
}
"""


def build_atexit(tmp_path):
    plan = li.plan_stubs(sdk.Sdk([]), ATEXIT_STUBS, {})
    shim = tmp_path / "atexit_shim.c"
    shim.write_text(abi.generate([], plan.imports, aliases=plan.aliases) + "\n" + li.compat_source(plan.compat) + "\n")
    driver = tmp_path / "atexit_driver.c"
    driver.write_text(ATEXIT_DRIVER)
    exe = tmp_path / "atexit"
    subprocess.run(
        [lp.LLVM / "clang", "-arch", "arm64", "-O2", shim, driver, "-o", exe],
        check=True,
        capture_output=True,
        text=True,
        timeout=120,
    )
    return exe


@pytest.fixture(scope="module")
def atexit_exe(tmp_path_factory):
    return build_atexit(tmp_path_factory.mktemp("atexit"))


def test_atexit_registrations_drain_last_in_first_out_order_filtered_by_dso(atexit_exe):
    result = run(atexit_exe, "lifo")
    assert result.returncode == 0, result.stdout + result.stderr
    assert result.stdout.split() == ["lifo", "2:22", "1:11", "4:44", "3:33"]


def test_a_destructor_that_leaves_the_guest_stack_imbalanced_aborts_by_name(atexit_exe):
    result = run(atexit_exe, "imbalance")
    assert result.returncode == -signal.SIGABRT
    assert "lift_compat: __cxa_finalize: guest stack imbalance" in result.stderr


def test_concurrent_registrations_all_drain_exactly_once(atexit_exe):
    result = run(atexit_exe, "threads")
    assert result.returncode == 0, result.stdout + result.stderr


def test_a_registration_that_cannot_allocate_returns_nonzero_without_storing_the_entry(atexit_exe):
    result = run(atexit_exe, "oom")
    assert result.returncode == 0, result.stdout + result.stderr
    assert result.stdout.split() == ["oom", "1", "0"]


MUTEX_NAMES = [
    "pthread_mutex_init",
    "pthread_mutex_lock",
    "pthread_mutex_unlock",
    "pthread_mutex_destroy",
    "pthread_mutexattr_init",
    "pthread_mutexattr_settype",
    "pthread_mutexattr_destroy",
]

MUTEX_DRIVER = """
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int32_t import_pthread_mutex_init(void *, void *);
int32_t import_pthread_mutex_destroy(void *);
int32_t import_pthread_mutex_lock(void *);
int32_t import_pthread_mutex_unlock(void *);
int32_t import_pthread_mutexattr_init(void *);
int32_t import_pthread_mutexattr_settype(void *, int32_t);
int32_t import_pthread_mutexattr_destroy(void *);

#define L_EPERM 1
#define L_EBUSY 16
#define L_EINVAL 22
#define L_ENOMEM 12
#define L_EDEADLK 35

static int fail_next_alloc;
void *lift_mutex_alloc(size_t size) { return fail_next_alloc ? (fail_next_alloc = 0, NULL) : malloc(size); }
void lift_mutex_free(void *ptr) { free(ptr); }

static _Alignas(8) unsigned char mutex[40];
static _Alignas(4) unsigned char attr[4];

static long counter;
static void *worker(void *arg) {
    for (int i = 0; i < 10000; i++) {
        if (import_pthread_mutex_lock(arg)) abort();
        counter += 1;
        if (import_pthread_mutex_unlock(arg)) abort();
    }
    return NULL;
}

int main(int argc, char **argv) {
    const char *mode = argv[1];
    memset(mutex, 0, sizeof mutex);
    memset(attr, 0x5A, sizeof attr);
    if (!strcmp(mode, "basic")) {
        if (import_pthread_mutex_init(mutex, NULL)) return 1;
        if (import_pthread_mutex_lock(mutex)) return 2;
        if (import_pthread_mutex_unlock(mutex)) return 3;
        if (import_pthread_mutex_destroy(mutex)) return 4;
        return 0;
    }
    if (!strcmp(mode, "static")) {
        if (import_pthread_mutex_lock(mutex)) return 1;
        if (import_pthread_mutex_unlock(mutex)) return 2;
        if (import_pthread_mutex_destroy(mutex)) return 3;
        return 0;
    }
    if (!strcmp(mode, "kinds")) {
        if (import_pthread_mutexattr_init(attr)) return 1;
        if (*(int *)attr != 0) return 1;
        if (import_pthread_mutexattr_settype(attr, 2)) return 2;
        if (import_pthread_mutex_init(mutex, attr)) return 3;
        if (*(int *)(mutex + 24) != 2) return 3;
        if (import_pthread_mutex_lock(mutex)) return 4;
        if (import_pthread_mutex_lock(mutex) != L_EDEADLK) return 5;
        if (import_pthread_mutex_unlock(mutex)) return 6;
        if (import_pthread_mutex_unlock(mutex) != L_EPERM) return 7;
        if (import_pthread_mutex_destroy(mutex)) return 8;
        memset(mutex, 0, sizeof mutex);
        if (import_pthread_mutexattr_settype(attr, 1)) return 9;
        if (import_pthread_mutex_init(mutex, attr)) return 10;
        if (import_pthread_mutex_lock(mutex)) return 11;
        if (import_pthread_mutex_lock(mutex)) return 12;
        if (import_pthread_mutex_unlock(mutex)) return 13;
        if (import_pthread_mutex_unlock(mutex)) return 14;
        if (import_pthread_mutexattr_destroy(attr)) return 15;
        return 0;
    }
    if (!strcmp(mode, "contend")) {
        pthread_t first, second;
        if (pthread_create(&first, NULL, worker, mutex) || pthread_create(&second, NULL, worker, mutex)) return 1;
        if (pthread_join(first, NULL) || pthread_join(second, NULL)) return 2;
        return counter == 20000 ? 0 : 3;
    }
    if (!strcmp(mode, "destroy-locked")) {
        if (import_pthread_mutex_init(mutex, NULL)) return 1;
        if (import_pthread_mutex_lock(mutex)) return 2;
        if (import_pthread_mutex_destroy(mutex) != L_EBUSY) return 3;
        if (import_pthread_mutex_unlock(mutex)) return 4;
        if (import_pthread_mutex_destroy(mutex)) return 5;
        return 0;
    }
    if (!strcmp(mode, "badtype")) {
        if (import_pthread_mutexattr_init(attr)) return 1;
        if (import_pthread_mutexattr_settype(attr, 4) != L_EINVAL) return 2;
        if (import_pthread_mutexattr_settype(attr, -1) != L_EINVAL) return 3;
        if (import_pthread_mutexattr_settype(attr, 0)) return 4;
        if (import_pthread_mutexattr_settype(attr, 3)) return 5;
        if (import_pthread_mutexattr_destroy(attr)) return 6;
        return 0;
    }
    if (!strcmp(mode, "oom")) {
        fail_next_alloc = 1;
        if (import_pthread_mutex_init(mutex, NULL) != L_ENOMEM) return 1;
        return 0;
    }
    return 3;
}
"""


def build_mutex(tmp_path):
    stubs = {0x5000 + 0x10 * i: name for i, name in enumerate(MUTEX_NAMES)}
    plan = li.plan_stubs(sdk.Sdk([]), stubs, {})
    shim = tmp_path / "mutex_shim.c"
    shim.write_text(abi.generate([], plan.imports, aliases=plan.aliases) + "\n" + li.compat_source(plan.compat) + "\n")
    driver = tmp_path / "mutex_driver.c"
    driver.write_text(MUTEX_DRIVER)
    exe = tmp_path / "mutex"
    subprocess.run(
        [lp.LLVM / "clang", "-arch", "arm64", "-O2", shim, driver, "-o", exe],
        check=True,
        capture_output=True,
        text=True,
        timeout=120,
    )
    return exe


@pytest.fixture(scope="module")
def mutex_exe(tmp_path_factory):
    return build_mutex(tmp_path_factory.mktemp("mutex"))


@pytest.mark.parametrize("mode", ["basic", "static", "kinds", "contend", "destroy-locked", "badtype", "oom"])
def test_guest_mutexes_keep_glibc_lock_semantics_and_return_codes(mutex_exe, mode):
    result = run(mutex_exe, mode)
    assert result.returncode == 0, f"{mode}: rc={result.returncode} out={result.stdout} err={result.stderr}"


KEY_NAMES = [
    "pthread_key_create",
    "pthread_key_delete",
    "pthread_getspecific",
    "pthread_setspecific",
]

KEY_DRIVER = """
#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int32_t import_pthread_key_create(void *, void *);
int32_t import_pthread_key_delete(int32_t);
void *import_pthread_getspecific(int32_t);
int32_t import_pthread_setspecific(int32_t, void *);

#define L_EAGAIN 11
#define L_EINVAL 22
#define L_ENOMEM 12
#define LIFT_KEYS_MAX 1024

static int fail_next_alloc;
void *lift_key_alloc(size_t size) { return fail_next_alloc ? (fail_next_alloc = 0, NULL) : malloc(size); }
void lift_key_free(void *ptr) { free(ptr); }

static atomic_int dtor_runs;
static atomic_uintptr_t dtor_value;

static void dtor(unsigned char *reg) {
    uint64_t arg, rsp;
    memcpy(&arg, reg + 0x38, 8);
    memcpy(&rsp, reg + 32, 8);
    rsp += 8;
    memcpy(reg + 32, &rsp, 8);
    atomic_store(&dtor_value, (uintptr_t)arg);
    atomic_fetch_add(&dtor_runs, 1);
}

static int key;
static void *const marker = (void *)0xF00D;

static void *setter(void *arg) {
    if (import_pthread_setspecific(key, arg)) abort();
    for (int i = 0; i < 10000; i++) {
        if (import_pthread_getspecific(key) != arg) abort();
    }
    return NULL;
}

int main(int argc, char **argv) {
    const char *mode = argv[1];
    if (!strcmp(mode, "basic")) {
        int k;
        if (import_pthread_key_create(&k, NULL)) return 1;
        if (k < 0 || k >= LIFT_KEYS_MAX) return 1;
        if (import_pthread_setspecific(k, marker)) return 2;
        if (import_pthread_getspecific(k) != marker) return 3;
        if (import_pthread_setspecific(k, NULL)) return 4;
        if (import_pthread_key_delete(k)) return 5;
        return 0;
    }
    if (!strcmp(mode, "invalid")) {
        if (import_pthread_getspecific(-1)) return 1;
        if (import_pthread_getspecific(LIFT_KEYS_MAX)) return 2;
        if (import_pthread_setspecific(LIFT_KEYS_MAX, marker) != L_EINVAL) return 3;
        if (import_pthread_key_delete(LIFT_KEYS_MAX) != L_EINVAL) return 4;
        if (import_pthread_key_delete(-1) != L_EINVAL) return 5;
        return 0;
    }
    if (!strcmp(mode, "isolation")) {
        if (import_pthread_key_create(&key, NULL)) return 1;
        pthread_t first, second;
        if (pthread_create(&first, NULL, setter, (void *)0x1000) || pthread_create(&second, NULL, setter, (void *)0x2000)) return 2;
        if (pthread_join(first, NULL) || pthread_join(second, NULL)) return 3;
        if (import_pthread_key_delete(key)) return 4;
        return 0;
    }
    if (!strcmp(mode, "destructor")) {
        if (import_pthread_key_create(&key, (void *)dtor)) return 1;
        pthread_t thread;
        if (pthread_create(&thread, NULL, setter, marker)) return 2;
        if (pthread_join(thread, NULL)) return 3;
        if (atomic_load(&dtor_runs) != 1) return 4;
        if (atomic_load(&dtor_value) != (uintptr_t)marker) return 5;
        if (import_pthread_key_delete(key)) return 6;
        return 0;
    }
    if (!strcmp(mode, "exhaustion")) {
        static int keys[LIFT_KEYS_MAX];
        for (int i = 0; i < LIFT_KEYS_MAX; i++) {
            if (import_pthread_key_create(&keys[i], NULL)) return 1;
            if (keys[i] < 0 || keys[i] >= LIFT_KEYS_MAX) return 1;
        }
        int extra;
        if (import_pthread_key_create(&extra, NULL) != L_EAGAIN) return 2;
        for (int i = 0; i < LIFT_KEYS_MAX; i++) {
            if (import_pthread_key_delete(keys[i])) return 3;
        }
        if (import_pthread_key_create(&extra, NULL)) return 4;
        if (import_pthread_key_delete(extra)) return 5;
        return 0;
    }
    if (!strcmp(mode, "oom")) {
        int k;
        if (import_pthread_key_create(&k, NULL)) return 1;
        fail_next_alloc = 1;
        if (import_pthread_setspecific(k, marker) != L_ENOMEM) return 2;
        fail_next_alloc = 0;
        if (import_pthread_setspecific(k, marker)) return 3;
        if (import_pthread_getspecific(k) != marker) return 4;
        if (import_pthread_key_delete(k)) return 5;
        return 0;
    }
    return 3;
}
"""


def build_key(tmp_path):
    stubs = {0x5000 + 0x10 * i: name for i, name in enumerate(KEY_NAMES)}
    plan = li.plan_stubs(sdk.Sdk([]), stubs, {})
    shim = tmp_path / "key_shim.c"
    shim.write_text(abi.generate([], plan.imports, aliases=plan.aliases) + "\n" + li.compat_source(plan.compat) + "\n")
    driver = tmp_path / "key_driver.c"
    driver.write_text(KEY_DRIVER)
    exe = tmp_path / "key"
    subprocess.run(
        [lp.LLVM / "clang", "-arch", "arm64", "-O2", shim, driver, "-o", exe],
        check=True,
        capture_output=True,
        text=True,
        timeout=120,
    )
    return exe


@pytest.fixture(scope="module")
def key_exe(tmp_path_factory):
    return build_key(tmp_path_factory.mktemp("key"))


@pytest.mark.parametrize("mode", ["basic", "invalid", "isolation", "destructor", "exhaustion", "oom"])
def test_guest_thread_keys_are_independent_per_host_thread(key_exe, mode):
    result = run(key_exe, mode)
    assert result.returncode == 0, f"{mode}: rc={result.returncode} out={result.stdout} err={result.stderr}"


CLOCK_DRIVER = """
#include <stdint.h>
#include <stdio.h>
#include <string.h>

int32_t import_clock_gettime(int32_t, void *);

#define L_EINVAL 22

static void spin(void) {
    volatile long sink = 0;
    for (long i = 0; i < 20000000L; i++) sink += i;
}

int main(int argc, char **argv) {
    const char *mode = argv[1];
    int64_t ts[2], later[2];
    if (!strcmp(mode, "realtime")) {
        ts[0] = ts[1] = -7;
        if (import_clock_gettime(0, ts)) return 1;
        if (ts[0] < 1700000000LL || ts[0] > 4000000000LL) return 2;
        if (ts[1] < 0 || ts[1] >= 1000000000LL) return 3;
        return 0;
    }
    if (!strcmp(mode, "monotonic")) {
        if (import_clock_gettime(1, ts)) return 1;
        if (ts[0] < 0 || ts[0] > 1000000000LL) return 2;
        if (ts[1] < 0 || ts[1] >= 1000000000LL) return 3;
        spin();
        if (import_clock_gettime(1, later)) return 4;
        if (later[0] * 1000000000LL + later[1] <= ts[0] * 1000000000LL + ts[1]) return 5;
        return 0;
    }
    if (!strcmp(mode, "ids")) {
        int ids[] = {2, 3, 4, 5, 6, 7};
        for (unsigned i = 0; i < sizeof ids / sizeof ids[0]; i++) {
            if (import_clock_gettime(ids[i], ts)) return 1 + (int)i;
        }
        return 0;
    }
    if (!strcmp(mode, "invalid")) {
        memset(ts, 0xAA, sizeof ts);
        if (import_clock_gettime(99, ts) != L_EINVAL) return 1;
        int64_t poison = (int64_t)0xAAAAAAAAAAAAAAAALL;
        if (ts[0] != poison || ts[1] != poison) return 2;
        if (import_clock_gettime(0, NULL) != L_EINVAL) return 3;
        return 0;
    }
    return 3;
}
"""


def build_clock(tmp_path):
    plan = li.plan_stubs(sdk.Sdk([]), {0x5000: "clock_gettime"}, {})
    shim = tmp_path / "clock_shim.c"
    shim.write_text(abi.generate([], plan.imports, aliases=plan.aliases) + "\n" + li.compat_source(plan.compat) + "\n")
    driver = tmp_path / "clock_driver.c"
    driver.write_text(CLOCK_DRIVER)
    exe = tmp_path / "clock"
    subprocess.run(
        [lp.LLVM / "clang", "-arch", "arm64", "-O2", shim, driver, "-o", exe],
        check=True,
        capture_output=True,
        text=True,
        timeout=120,
    )
    return exe


@pytest.fixture(scope="module")
def clock_exe(tmp_path_factory):
    return build_clock(tmp_path_factory.mktemp("clock"))


@pytest.mark.parametrize("mode", ["realtime", "monotonic", "ids", "invalid"])
def test_guest_clock_ids_keep_glibc_semantics_and_write_the_guest_timespec(clock_exe, mode):
    result = run(clock_exe, mode)
    assert result.returncode == 0, f"{mode}: rc={result.returncode} out={result.stdout} err={result.stderr}"


def build_service(tmp_path, names, driver_source):
    """Compiles the compat services for `names` with a C driver into one executable."""
    plan = li.plan_stubs(sdk.Sdk([]), {0x5000 + 0x10 * i: name for i, name in enumerate(names)}, {})
    shim = tmp_path / "service_shim.c"
    shim.write_text(abi.generate([], plan.imports, aliases=plan.aliases) + "\n" + li.compat_source(plan.compat) + "\n")
    driver = tmp_path / "service_driver.c"
    driver.write_text(driver_source)
    exe = tmp_path / "service"
    subprocess.run(
        [lp.LLVM / "clang", "-arch", "arm64", "-O2", shim, driver, "-o", exe],
        check=True,
        capture_output=True,
        text=True,
        timeout=120,
    )
    return exe


LOCALE_DRIVER = """
#include <stdint.h>
#include <stdio.h>
#include <string.h>

void *import_setlocale(int32_t, void *);

#define L_LC_ALL 6

int main(int argc, char **argv) {
    const char *mode = argv[1];
    if (!strcmp(mode, "query")) {
        const char *now = import_setlocale(L_LC_ALL, NULL);
        return now && !strcmp(now, "C") ? 0 : 1;
    }
    if (!strcmp(mode, "portable")) {
        const char *names[] = {"", "C", "POSIX"};
        for (unsigned i = 0; i < 3; i++) {
            const char *got = import_setlocale(L_LC_ALL, (void *)names[i]);
            if (!got || strcmp(got, "C")) return 1 + (int)i;
        }
        for (int category = 0; category <= 12; category++) {
            if (!import_setlocale(category, "C")) return 10 + category;
        }
        return 0;
    }
    if (!strcmp(mode, "unsupported")) {
        if (import_setlocale(L_LC_ALL, "en_US.UTF-8")) return 1;
        if (import_setlocale(L_LC_ALL, "de_DE")) return 2;
        const char *after = import_setlocale(L_LC_ALL, NULL);
        return after && !strcmp(after, "C") ? 0 : 3;
    }
    if (!strcmp(mode, "category")) {
        if (import_setlocale(-1, "C")) return 1;
        if (import_setlocale(13, "C")) return 2;
        if (import_setlocale(1000, NULL)) return 3;
        return 0;
    }
    return 3;
}
"""


def build_locale(tmp_path):
    exe = build_service(tmp_path, ['setlocale'], LOCALE_DRIVER)
    return exe


@pytest.fixture(scope="module")
def locale_exe(tmp_path_factory):
    return build_locale(tmp_path_factory.mktemp("locale"))


@pytest.mark.parametrize("mode", ["query", "portable", "unsupported", "category"])
def test_guest_setlocale_offers_only_the_c_locale(locale_exe, mode):
    result = run(locale_exe, mode)
    assert result.returncode == 0, f"{mode}: rc={result.returncode} out={result.stdout} err={result.stderr}"


SELF_DRIVER = """
#include <pthread.h>
#include <stdint.h>
#include <string.h>

void *import_pthread_self(void);

static void *seen;

static void *remember(void *arg) {
    (void)arg;
    seen = import_pthread_self();
    return NULL;
}

int main(int argc, char **argv) {
    const char *mode = argv[1];
    void *here = import_pthread_self();
    if (!here) return 1;
    if (here != import_pthread_self()) return 2;
    if (!strcmp(mode, "stable")) return 0;
    if (!strcmp(mode, "distinct")) {
        pthread_t other;
        if (pthread_create(&other, NULL, remember, NULL)) return 3;
        pthread_join(other, NULL);
        return seen && seen != here ? 0 : 4;
    }
    return 3;
}
"""


def build_self(tmp_path):
    exe = build_service(tmp_path, ['pthread_self'], SELF_DRIVER)
    return exe


@pytest.fixture(scope="module")
def self_exe(tmp_path_factory):
    return build_self(tmp_path_factory.mktemp("self"))


@pytest.mark.parametrize("mode", ["stable", "distinct"])
def test_guest_pthread_self_identifies_the_calling_host_thread(self_exe, mode):
    result = run(self_exe, mode)
    assert result.returncode == 0, f"{mode}: rc={result.returncode} out={result.stdout} err={result.stderr}"


NEWLOCALE_DRIVER = """
#include <stdint.h>
#include <string.h>

void *import_newlocale(int32_t, void *, void *);
void import_freelocale(void *);

#define ALL_MASK 0x1fbf

int main(int argc, char **argv) {
    const char *mode = argv[1];
    if (!strcmp(mode, "create")) {
        void *a = import_newlocale(ALL_MASK, "C", NULL);
        void *b = import_newlocale(ALL_MASK, "POSIX", NULL);
        void *c = import_newlocale(1, "", NULL);
        if (!a || !b || !c || a == b || b == c || a == c) return 1;
        import_freelocale(a);
        import_freelocale(b);
        import_freelocale(c);
        import_freelocale(NULL);
        return 0;
    }
    if (!strcmp(mode, "unsupported")) {
        if (import_newlocale(ALL_MASK, "en_US.UTF-8", NULL)) return 1;
        if (import_newlocale(1 << 6, "C", NULL)) return 2;
        if (import_newlocale(1 << 13, "C", NULL)) return 3;
        if (import_newlocale(-1, "C", NULL)) return 4;
        return 0;
    }
    if (!strcmp(mode, "base")) {
        void *base = import_newlocale(1, "C", NULL);
        if (import_newlocale(2, "C", base) != base) return 1;
        if (import_newlocale(2, "fr_FR", base)) return 2;
        import_freelocale(base);
        return 0;
    }
    return 3;
}
"""


def build_newlocale(tmp_path):
    exe = build_service(tmp_path, ['newlocale', 'freelocale'], NEWLOCALE_DRIVER)
    return exe


@pytest.fixture(scope="module")
def newlocale_exe(tmp_path_factory):
    return build_newlocale(tmp_path_factory.mktemp("newlocale"))


@pytest.mark.parametrize("mode", ["create", "unsupported", "base"])
def test_guest_locale_objects_exist_only_for_the_c_locale(newlocale_exe, mode):
    result = run(newlocale_exe, mode)
    assert result.returncode == 0, f"{mode}: rc={result.returncode} out={result.stdout} err={result.stderr}"


OPEN_DRIVER = """
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

int32_t import_open64(void *, int32_t, int32_t);
int32_t *import___errno_location(void);

#define L_O_WRONLY 01
#define L_O_RDWR 02
#define L_O_CREAT 0100
#define L_O_EXCL 0200
#define L_O_TRUNC 01000
#define L_O_APPEND 02000
#define L_O_DIRECTORY 0200000
#define L_O_CLOEXEC 02000000
#define L_ENOENT 2
#define L_EEXIST 17
#define L_ENOTDIR 20
#define L_ENAMETOOLONG 36

int main(int argc, char **argv) {
    const char *mode = argv[1];
    const char *path = argv[2];
    if (!strcmp(mode, "create")) {
        int fd = import_open64((void *)path, L_O_WRONLY | L_O_CREAT | L_O_TRUNC, 0640);
        if (fd < 0) return 1;
        if (write(fd, "abc", 3) != 3) return 2;
        close(fd);
        struct stat st;
        if (stat(path, &st) || st.st_size != 3 || (st.st_mode & 0777) != 0640) return 3;
        fd = import_open64((void *)path, 0, 0);
        char buf[4] = {0};
        if (fd < 0 || read(fd, buf, 3) != 3 || strcmp(buf, "abc")) return 4;
        close(fd);
        fd = import_open64((void *)path, L_O_WRONLY | L_O_APPEND, 0);
        if (fd < 0 || write(fd, "d", 1) != 1) return 5;
        close(fd);
        if (stat(path, &st) || st.st_size != 4) return 6;
        return 0;
    }
    if (!strcmp(mode, "errno")) {
        *import___errno_location() = 0;
        if (import_open64((void *)path, 0, 0) != -1) return 1;
        if (*import___errno_location() != L_ENOENT) return 2;
        int fd = import_open64((void *)path, L_O_WRONLY | L_O_CREAT, 0600);
        if (fd < 0) return 3;
        close(fd);
        if (import_open64((void *)path, L_O_WRONLY | L_O_CREAT | L_O_EXCL, 0600) != -1) return 4;
        if (*import___errno_location() != L_EEXIST) return 5;
        if (import_open64((void *)path, L_O_DIRECTORY, 0) != -1) return 6;
        if (*import___errno_location() != L_ENOTDIR) return 7;
        char longpath[2000];
        memset(longpath, 'a', sizeof longpath - 1);
        longpath[sizeof longpath - 1] = 0;
        if (import_open64(longpath, 0, 0) != -1) return 8;
        if (*import___errno_location() != L_ENAMETOOLONG) return 9;
        return 0;
    }
    if (!strcmp(mode, "cloexec")) {
        int fd = import_open64((void *)path, L_O_RDWR | L_O_CLOEXEC, 0);
        if (fd < 0) return 1;
        int flags = fcntl(fd, F_GETFD);
        close(fd);
        if (!(flags & FD_CLOEXEC)) return 2;
        fd = import_open64((void *)path, L_O_RDWR, 0);
        if (fd < 0) return 3;
        flags = fcntl(fd, F_GETFD);
        close(fd);
        return flags & FD_CLOEXEC ? 4 : 0;
    }
    if (!strcmp(mode, "thread-errno")) {
        return import___errno_location() == import___errno_location() ? 0 : 1;
    }
    return 3;
}
"""


def build_open(tmp_path):
    exe = build_service(tmp_path, ['open64', '__errno_location'], OPEN_DRIVER)
    return exe


@pytest.fixture(scope="module")
def open_exe(tmp_path_factory):
    return build_open(tmp_path_factory.mktemp("open"))


@pytest.mark.parametrize("mode", ["create", "errno", "cloexec"])
def test_guest_open64_translates_flags_and_reports_linux_errno(open_exe, tmp_path, mode):
    target = tmp_path / "target.bin"
    if mode == "cloexec":
        target.write_bytes(b"x")
    result = subprocess.run([open_exe, mode, str(target)], capture_output=True, text=True, timeout=30)
    assert result.returncode == 0, f"{mode}: rc={result.returncode} out={result.stdout} err={result.stderr}"


FXSTAT_DRIVER = """
#include <fcntl.h>
#include <stdint.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

int32_t import___fxstat64(int32_t, int32_t, void *);
int32_t *import___errno_location(void);

#define L_EBADF 9
#define L_EINVAL 22

static int64_t i64(const unsigned char *buf, int offset) { int64_t v; memcpy(&v, buf + offset, 8); return v; }
static uint32_t u32(const unsigned char *buf, int offset) { uint32_t v; memcpy(&v, buf + offset, 4); return v; }

int main(int argc, char **argv) {
    const char *mode = argv[1];
    if (!strcmp(mode, "layout")) {
        int fd = open(argv[2], O_RDONLY);
        struct stat host;
        if (fd < 0 || fstat(fd, &host)) return 1;
        _Alignas(16) unsigned char guest[144];
        memset(guest, 0xAA, sizeof guest);
        if (import___fxstat64(1, fd, guest)) return 2;
        if (i64(guest, 0) != (int64_t)host.st_dev) return 3;
        if (i64(guest, 8) != (int64_t)host.st_ino) return 4;
        if (i64(guest, 16) != (int64_t)host.st_nlink) return 5;
        if (u32(guest, 24) != host.st_mode || (u32(guest, 24) & 0170000) != 0100000) return 6;
        if (u32(guest, 28) != host.st_uid || u32(guest, 32) != host.st_gid) return 7;
        if (i64(guest, 48) != 5) return 8;
        if (i64(guest, 56) != (int64_t)host.st_blksize || i64(guest, 64) != (int64_t)host.st_blocks) return 9;
        if (i64(guest, 72) != (int64_t)host.st_atimespec.tv_sec || i64(guest, 80) != (int64_t)host.st_atimespec.tv_nsec) return 10;
        if (i64(guest, 88) != (int64_t)host.st_mtimespec.tv_sec || i64(guest, 96) != (int64_t)host.st_mtimespec.tv_nsec) return 11;
        if (i64(guest, 104) != (int64_t)host.st_ctimespec.tv_sec || i64(guest, 112) != (int64_t)host.st_ctimespec.tv_nsec) return 12;
        for (int i = 120; i < 144; i++) if (guest[i]) return 13;
        close(fd);
        return 0;
    }
    if (!strcmp(mode, "errors")) {
        _Alignas(16) unsigned char guest[144];
        memset(guest, 0xAA, sizeof guest);
        if (import___fxstat64(1, 999, guest) != -1 || *import___errno_location() != L_EBADF) return 1;
        if (guest[0] != 0xAA) return 2;
        if (import___fxstat64(0, 0, guest) != -1 || *import___errno_location() != L_EINVAL) return 3;
        return 0;
    }
    return 3;
}
"""


def build_fxstat(tmp_path):
    exe = build_service(tmp_path, ['__fxstat64', '__errno_location'], FXSTAT_DRIVER)
    return exe


@pytest.fixture(scope="module")
def fxstat_exe(tmp_path_factory):
    return build_fxstat(tmp_path_factory.mktemp("fxstat"))


@pytest.mark.parametrize("mode", ["layout", "errors"])
def test_guest_fxstat64_writes_the_glibc_x86_64_stat_layout(fxstat_exe, tmp_path, mode):
    target = tmp_path / "five.bin"
    target.write_bytes(b"12345")
    result = subprocess.run([fxstat_exe, mode, str(target)], capture_output=True, text=True, timeout=30)
    assert result.returncode == 0, f"{mode}: rc={result.returncode} out={result.stdout} err={result.stderr}"


FD_DRIVER = """
#include <fcntl.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>

int32_t import_dup(int32_t);
int64_t import_read(int32_t, void *, int64_t);
int64_t import_lseek64(int32_t, int64_t, int32_t);
int32_t *import___errno_location(void);

#define L_EBADF 9
#define L_ESPIPE 29
#define L_EINVAL 22

int main(int argc, char **argv) {
    const char *mode = argv[1];
    int fd = open(argv[2], O_RDONLY);
    if (fd < 0) return 1;
    if (!strcmp(mode, "dup")) {
        int copy = import_dup(fd);
        if (copy < 0 || copy == fd) return 2;
        char c;
        if (read(fd, &c, 1) != 1 || c != 'a') return 3;
        if (read(copy, &c, 1) != 1 || c != 'b') return 4;
        if (import_dup(999) != -1 || *import___errno_location() != L_EBADF) return 5;
        return 0;
    }
    if (!strcmp(mode, "read")) {
        char buf[16] = {0};
        if (import_read(fd, buf, 3) != 3 || strcmp(buf, "abc")) return 2;
        if (import_read(fd, buf, 16) != 2) return 3;
        if (import_read(fd, buf, 16) != 0) return 4;
        if (import_read(999, buf, 1) != -1 || *import___errno_location() != L_EBADF) return 5;
        return 0;
    }
    if (!strcmp(mode, "lseek")) {
        if (import_lseek64(fd, 2, 0) != 2) return 2;
        if (import_lseek64(fd, 1, 1) != 3) return 3;
        if (import_lseek64(fd, -1, 2) != 4) return 4;
        char c;
        if (read(fd, &c, 1) != 1 || c != 'e') return 5;
        if (import_lseek64(fd, -100, 0) != -1 || *import___errno_location() != L_EINVAL) return 6;
        int pipefd[2];
        if (pipe(pipefd)) return 7;
        if (import_lseek64(pipefd[0], 0, 0) != -1 || *import___errno_location() != L_ESPIPE) return 8;
        return 0;
    }
    return 3;
}
"""


def build_fd(tmp_path):
    exe = build_service(tmp_path, ['dup', 'read', 'lseek64', '__errno_location'], FD_DRIVER)
    return exe


@pytest.fixture(scope="module")
def fd_exe(tmp_path_factory):
    return build_fd(tmp_path_factory.mktemp("fd"))


@pytest.mark.parametrize("mode", ["dup", "read", "lseek"])
def test_guest_descriptor_calls_keep_linux_results_and_errno(fd_exe, tmp_path, mode):
    target = tmp_path / "five.bin"
    target.write_bytes(b"abcde")
    result = subprocess.run([fd_exe, mode, str(target)], capture_output=True, text=True, timeout=30)
    assert result.returncode == 0, f"{mode}: rc={result.returncode} out={result.stdout} err={result.stderr}"


PAGE_DRIVER = """
#include <stdint.h>
#include <sys/mman.h>
#include <unistd.h>

int32_t import_getpagesize(void);

int main(int argc, char **argv) {
    int32_t size = import_getpagesize();
    if (size != (int32_t)sysconf(_SC_PAGESIZE)) return 1;
    if (size < 4096 || size % 4096 || (size & (size - 1))) return 2;
    void *page = mmap(NULL, (size_t)size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);
    if (page == MAP_FAILED || mprotect(page, (size_t)size, PROT_READ)) return 3;
    return 0;
}
"""


def test_guest_getpagesize_reports_the_page_size_the_host_maps_in(tmp_path):
    exe = build_service(tmp_path, ['getpagesize'], PAGE_DRIVER)
    result = run(exe)
    assert result.returncode == 0, f"rc={result.returncode} out={result.stdout} err={result.stderr}"


MMAP_DRIVER = """
#include <fcntl.h>
#include <stdint.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

void *import_mmap64(void *, int64_t, int32_t, int32_t, int32_t, int64_t);
int32_t *import___errno_location(void);

#define L_PROT_READ 1
#define L_PROT_WRITE 2
#define L_MAP_SHARED 1
#define L_MAP_PRIVATE 2
#define L_MAP_FIXED 0x10
#define L_MAP_ANONYMOUS 0x20
#define L_MAP_NORESERVE 0x4000
#define L_MAP_FIXED_NOREPLACE 0x100000
#define L_EBADF 9
#define L_EINVAL 22

int main(int argc, char **argv) {
    const char *mode = argv[1];
    if (!strcmp(mode, "file")) {
        int fd = open(argv[2], O_RDONLY);
        char *map = import_mmap64(NULL, 5, L_PROT_READ, L_MAP_PRIVATE, fd, 0);
        if (map == MAP_FAILED || memcmp(map, "hello", 5)) return 1;
        munmap(map, 5);
        return 0;
    }
    if (!strcmp(mode, "anonymous")) {
        char *map = import_mmap64(NULL, 1 << 20, L_PROT_READ | L_PROT_WRITE, L_MAP_PRIVATE | L_MAP_ANONYMOUS | L_MAP_NORESERVE, -1, 0);
        if (map == MAP_FAILED) return 1;
        if (map[0] || map[(1 << 20) - 1]) return 2;
        map[100] = 7;
        char *again = import_mmap64(map, 1 << 20, L_PROT_READ | L_PROT_WRITE, L_MAP_PRIVATE | L_MAP_ANONYMOUS | L_MAP_FIXED, -1, 0);
        if (again != map || map[100]) return 3;
        munmap(map, 1 << 20);
        return 0;
    }
    if (!strcmp(mode, "errors")) {
        if (import_mmap64(NULL, 4096, L_PROT_READ, L_MAP_PRIVATE, 999, 0) != MAP_FAILED || *import___errno_location() != L_EBADF) return 1;
        if (import_mmap64(NULL, 0, L_PROT_READ, L_MAP_PRIVATE | L_MAP_ANONYMOUS, -1, 0) != MAP_FAILED || *import___errno_location() != L_EINVAL) return 2;
        if (import_mmap64(NULL, 4096, L_PROT_READ, L_MAP_PRIVATE | L_MAP_ANONYMOUS | L_MAP_FIXED_NOREPLACE, -1, 0) != MAP_FAILED || *import___errno_location() != L_EINVAL) return 3;
        return 0;
    }
    return 3;
}
"""


def build_mmap(tmp_path):
    exe = build_service(tmp_path, ['mmap64', '__errno_location'], MMAP_DRIVER)
    return exe


@pytest.fixture(scope="module")
def mmap_exe(tmp_path_factory):
    return build_mmap(tmp_path_factory.mktemp("mmap"))


@pytest.mark.parametrize("mode", ["file", "anonymous", "errors"])
def test_guest_mmap64_translates_flags_and_reports_linux_errno(mmap_exe, tmp_path, mode):
    target = tmp_path / "hello.bin"
    target.write_bytes(b"hello")
    result = subprocess.run([mmap_exe, mode, str(target)], capture_output=True, text=True, timeout=30)
    assert result.returncode == 0, f"{mode}: rc={result.returncode} out={result.stdout} err={result.stderr}"


CLOSE_DRIVER = """
#include <fcntl.h>
#include <stdint.h>
#include <unistd.h>

int32_t import_close(int32_t);
int32_t *import___errno_location(void);

#define L_EBADF 9

int main(int argc, char **argv) {
    int fd = open(argv[1], O_RDONLY);
    if (fd < 0 || import_close(fd) != 0) return 1;
    if (fcntl(fd, F_GETFD) != -1) return 2;
    if (import_close(fd) != -1 || *import___errno_location() != L_EBADF) return 3;
    return 0;
}
"""


def test_guest_close_releases_the_descriptor_and_reports_linux_errno(tmp_path):
    exe = build_service(tmp_path, ['close', '__errno_location'], CLOSE_DRIVER)
    target = tmp_path / "file.bin"
    target.write_bytes(b"x")
    result = subprocess.run([exe, str(target)], capture_output=True, text=True, timeout=30)
    assert result.returncode == 0, f"rc={result.returncode} out={result.stdout} err={result.stderr}"


CANCEL_DRIVER = """
#include <stdint.h>
#include <string.h>

int32_t import_pthread_setcancelstate(int32_t, int32_t *);

#define L_ENABLE 0
#define L_DISABLE 1
#define L_EINVAL 22

int main(int argc, char **argv) {
    int32_t old = -7;
    if (import_pthread_setcancelstate(L_DISABLE, &old) != 0 || old != L_ENABLE) return 1;
    if (import_pthread_setcancelstate(L_ENABLE, &old) != 0 || old != L_DISABLE) return 2;
    if (import_pthread_setcancelstate(L_ENABLE, NULL) != 0) return 3;
    old = -7;
    if (import_pthread_setcancelstate(2, &old) != L_EINVAL || old != -7) return 4;
    if (import_pthread_setcancelstate(-1, &old) != L_EINVAL) return 5;
    return 0;
}
"""


def test_guest_pthread_setcancelstate_uses_the_linux_state_numbers(tmp_path):
    exe = build_service(tmp_path, ['pthread_setcancelstate'], CANCEL_DRIVER)
    result = run(exe)
    assert result.returncode == 0, f"rc={result.returncode} out={result.stdout} err={result.stderr}"


CPUCLOCK_DRIVER = """
#include <stdint.h>
#include <time.h>

int64_t import_clock(void);

int main(int argc, char **argv) {
    if (CLOCKS_PER_SEC != 1000000) return 1;
    int64_t before = import_clock();
    if (before < 0) return 2;
    volatile long sink = 0;
    for (long i = 0; i < 50000000L; i++) sink += i;
    int64_t after = import_clock();
    return after > before && after - before < 60 * CLOCKS_PER_SEC ? 0 : 3;
}
"""


def test_guest_clock_counts_process_cpu_time_in_microseconds(tmp_path):
    exe = build_service(tmp_path, ['clock'], CPUCLOCK_DRIVER)
    result = run(exe)
    assert result.returncode == 0, f"rc={result.returncode} out={result.stdout} err={result.stderr}"


ATTR_DRIVER = """
#include <pthread.h>
#include <stdint.h>
#include <string.h>

int32_t import_pthread_attr_init(void *);
int32_t import_pthread_attr_destroy(void *);
int32_t import_pthread_getattr_np(void *, void *);
int32_t import_pthread_attr_getstack(void *, void **, uint64_t *);
void *import_pthread_self(void);

static int contains(void) {
    unsigned char attr[56];
    memset(attr, 0xAA, sizeof attr);
    int local;
    void *low = NULL;
    uint64_t size = 0;
    if (import_pthread_getattr_np(import_pthread_self(), attr)) return 1;
    if (import_pthread_attr_getstack(attr, &low, &size)) return 2;
    if (!low || size < 64 * 1024) return 3;
    uintptr_t at = (uintptr_t)&local;
    if (at < (uintptr_t)low || at >= (uintptr_t)low + size) return 4;
    return import_pthread_attr_destroy(attr) ? 5 : 0;
}

static void *thread_main(void *result) {
    *(int *)result = contains();
    return NULL;
}

int main(int argc, char **argv) {
    const char *mode = argv[1];
    if (!strcmp(mode, "main")) return contains();
    if (!strcmp(mode, "thread")) {
        pthread_attr_t host;
        pthread_attr_init(&host);
        pthread_attr_setstacksize(&host, 1 << 20);
        pthread_t thread;
        int result = -1;
        if (pthread_create(&thread, &host, thread_main, &result)) return 10;
        pthread_join(thread, NULL);
        return result;
    }
    if (!strcmp(mode, "init")) {
        unsigned char attr[56];
        memset(attr, 0xAA, sizeof attr);
        if (import_pthread_attr_init(attr)) return 1;
        return import_pthread_attr_destroy(attr);
    }
    return 3;
}
"""


@pytest.mark.parametrize("mode", ["main", "thread", "init"])
def test_guest_thread_attributes_report_the_calling_thread_stack(tmp_path, mode):
    exe = build_service(
        tmp_path,
        ['pthread_attr_init', 'pthread_attr_destroy', 'pthread_getattr_np', 'pthread_attr_getstack', 'pthread_self'],
        ATTR_DRIVER,
    )
    result = run(exe, mode)
    assert result.returncode == 0, f"{mode}: rc={result.returncode} out={result.stdout} err={result.stderr}"


SEM_DRIVER = """
#include <pthread.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

int32_t import_sem_init(void *, int32_t, int32_t);
int32_t import_sem_wait(void *);
int32_t import_sem_post(void *);
int32_t import_sem_timedwait(void *, void *);
int32_t import_sem_getvalue(void *, int32_t *);
int32_t *import___errno_location(void);

#define L_EINVAL 22
#define L_ETIMEDOUT 110

static unsigned char sem[32];

static void *poster(void *arg) {
    (void)arg;
    usleep(100000);
    import_sem_post(sem);
    return NULL;
}

static void deadline(int64_t *ts, long delay_ms) {
    struct timespec now;
    clock_gettime(CLOCK_REALTIME, &now);
    int64_t nsec = now.tv_nsec + delay_ms * 1000000L;
    ts[0] = now.tv_sec + nsec / 1000000000L;
    ts[1] = nsec % 1000000000L;
}

int main(int argc, char **argv) {
    const char *mode = argv[1];
    int32_t value = -1;
    if (!strcmp(mode, "count")) {
        memset(sem, 0xAA, sizeof sem);
        if (import_sem_init(sem, 0, 2)) return 1;
        if (import_sem_getvalue(sem, &value) || value != 2) return 2;
        if (import_sem_wait(sem) || import_sem_wait(sem)) return 3;
        if (import_sem_getvalue(sem, &value) || value != 0) return 4;
        if (import_sem_post(sem) || import_sem_getvalue(sem, &value) || value != 1) return 5;
        return 0;
    }
    if (!strcmp(mode, "block")) {
        if (import_sem_init(sem, 0, 0)) return 1;
        pthread_t thread;
        pthread_create(&thread, NULL, poster, NULL);
        struct timespec before, after;
        clock_gettime(CLOCK_MONOTONIC, &before);
        if (import_sem_wait(sem)) return 2;
        clock_gettime(CLOCK_MONOTONIC, &after);
        pthread_join(thread, NULL);
        long ms = (after.tv_sec - before.tv_sec) * 1000 + (after.tv_nsec - before.tv_nsec) / 1000000;
        return ms >= 50 && ms < 5000 ? 0 : 3;
    }
    if (!strcmp(mode, "timeout")) {
        int64_t ts[2];
        if (import_sem_init(sem, 0, 0)) return 1;
        deadline(ts, 50);
        if (import_sem_timedwait(sem, ts) != -1 || *import___errno_location() != L_ETIMEDOUT) return 2;
        import_sem_post(sem);
        deadline(ts, 50);
        if (import_sem_timedwait(sem, ts) != 0) return 3;
        ts[1] = 1000000000L;
        if (import_sem_timedwait(sem, ts) != -1 || *import___errno_location() != L_EINVAL) return 4;
        return 0;
    }
    if (!strcmp(mode, "invalid")) {
        if (import_sem_init(sem, 0, (int32_t)0x80000000u) != -1 || *import___errno_location() != L_EINVAL) return 1;
        return 0;
    }
    return 3;
}
"""


@pytest.mark.parametrize("mode", ["count", "block", "timeout", "invalid"])
def test_guest_semaphores_count_block_and_time_out_with_linux_errno(tmp_path_factory, mode):
    tmp_path = tmp_path_factory.mktemp("sem")
    exe = build_service(
        tmp_path, ['sem_init', 'sem_wait', 'sem_post', 'sem_timedwait', 'sem_getvalue', '__errno_location'], SEM_DRIVER
    )
    result = run(exe, mode)
    assert result.returncode == 0, f"{mode}: rc={result.returncode} out={result.stdout} err={result.stderr}"


SIGSET_DRIVER = """
#include <stdint.h>
#include <string.h>

int32_t import_sigemptyset(void *);
int32_t import_sigfillset(void *);
int32_t import_sigaddset(void *, int32_t);
int32_t import_sigdelset(void *, int32_t);
int32_t *import___errno_location(void);

#define L_EINVAL 22

static uint64_t word(const unsigned char *set) { uint64_t w; memcpy(&w, set, 8); return w; }

int main(int argc, char **argv) {
    const char *mode = argv[1];
    unsigned char set[128];
    memset(set, 0xAA, sizeof set);
    if (!strcmp(mode, "empty")) {
        if (import_sigemptyset(set)) return 1;
        for (int i = 0; i < 128; i++) if (set[i]) return 2;
        return 0;
    }
    if (!strcmp(mode, "fill")) {
        if (import_sigfillset(set)) return 1;
        if (word(set) != ~((1ULL << 31) | (1ULL << 32))) return 2;
        for (int i = 8; i < 128; i++) if (set[i] != 0xff) return 3;
        return 0;
    }
    if (!strcmp(mode, "bits")) {
        import_sigemptyset(set);
        if (import_sigaddset(set, 10) || import_sigaddset(set, 64) || import_sigaddset(set, 1)) return 1;
        if (word(set) != ((1ULL << 9) | (1ULL << 63) | 1ULL)) return 2;
        if (import_sigdelset(set, 10)) return 3;
        if (word(set) != ((1ULL << 63) | 1ULL)) return 4;
        if (import_sigdelset(set, 10)) return 5;
        return 0;
    }
    if (!strcmp(mode, "range")) {
        import_sigemptyset(set);
        int bad[] = {0, -1, 65, 1000};
        for (unsigned i = 0; i < 4; i++) {
            if (import_sigaddset(set, bad[i]) != -1 || *import___errno_location() != L_EINVAL) return 1 + (int)i;
            if (import_sigdelset(set, bad[i]) != -1 || *import___errno_location() != L_EINVAL) return 10 + (int)i;
        }
        return word(set) ? 20 : 0;
    }
    return 3;
}
"""


@pytest.mark.parametrize("mode", ["empty", "fill", "bits", "range"])
def test_guest_signal_sets_use_the_glibc_layout_and_linux_signal_numbers(tmp_path_factory, mode):
    tmp_path = tmp_path_factory.mktemp("sigset")
    exe = build_service(tmp_path, ['sigemptyset', 'sigfillset', 'sigaddset', 'sigdelset', '__errno_location'], SIGSET_DRIVER)
    result = run(exe, mode)
    assert result.returncode == 0, f"{mode}: rc={result.returncode} out={result.stdout} err={result.stderr}"
