import lift_startup as startup
import os
import pytest
import signal
import subprocess
import sys
import textwrap

NATIVE = pytest.mark.skipif(sys.platform != "darwin" or os.uname().machine != "arm64", reason="needs native macOS arm64")

HOOK = """
void %(name)s(unsigned char *reg) {
    fixture_trace[fixture_count++] = %(tag)s;
    unsigned long sp;
    memcpy(&sp, reg + 32, 8);
    sp += %(pop)s;
    memcpy(reg + 32, &sp, 8);
}
"""

PRELUDE = """
#include <stdlib.h>
#include <string.h>
int fixture_trace[16];
int fixture_count;
int fixture_ready;
__attribute__((constructor)) static void fixture_data_init(void) { fixture_ready = 1; }
"""


def build(tmp_path, hooks, bodies):
    source = tmp_path / "fixture.c"
    source.write_text(PRELUDE + "".join(bodies) + startup.source(hooks))
    dylib = tmp_path / "fixture.dylib"
    subprocess.run(["cc", "-dynamiclib", "-o", dylib, source], check=True, timeout=30)
    return dylib


def load(dylib, body):
    script = textwrap.dedent(
        f"""
        import ctypes
        image = ctypes.CDLL({str(dylib)!r})
        count = ctypes.c_int.in_dll(image, "fixture_count")
        trace = (ctypes.c_int * 16).in_dll(image, "fixture_trace")
        """
    ) + textwrap.dedent(body)
    return subprocess.run([sys.executable, "-I", "-c", script], capture_output=True, text=True, timeout=30)


def hook(name, tag, pop=8):
    return HOOK % {"name": name, "tag": tag, "pop": pop}


def test_source_declares_each_hook_once_and_keeps_slot_order():
    text = startup.source([0x1000, 0x2000, 0x1000])
    assert text.count("void sub_1000(unsigned char *);") == 1
    assert text.index("sub_1000, sub_2000, sub_1000") > 0


def test_source_requires_a_hook():
    with pytest.raises(ValueError, match="no startup hooks"):
        startup.source([])


@NATIVE
def test_hooks_run_in_slot_order_once_at_load_after_other_constructors(tmp_path):
    dylib = build(tmp_path, [0x1000, 0x2000, 0x1000], [hook("sub_1000", "1"), hook("sub_2000", "2")])
    result = load(dylib, "print(count.value, list(trace[:3]))")
    assert result.returncode == 0, result.stderr
    assert result.stdout.split() == ["3", "[1,", "2,", "1]"]


@NATIVE
def test_explicit_entry_is_idempotent(tmp_path):
    dylib = build(tmp_path, [0x1000], [hook("sub_1000", "fixture_ready")])
    result = load(dylib, 'image.lift_startup(); image.lift_startup(); print(count.value, trace[0])')
    assert result.returncode == 0, result.stderr
    assert result.stdout.split() == ["1", "1"]


@NATIVE
def test_unbalanced_hook_aborts_load_naming_the_hook(tmp_path):
    dylib = build(tmp_path, [0x1000, 0x2000], [hook("sub_1000", "1"), hook("sub_2000", "2", pop=0)])
    result = load(dylib, "print('loaded')")
    assert result.returncode == -signal.SIGABRT
    assert "lift_startup: guest stack imbalance in sub_2000" in result.stderr
    assert "loaded" not in result.stdout
