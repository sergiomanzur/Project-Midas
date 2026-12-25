"""Test Android SDL3 audio lifecycle and settings flush using a deterministic mock.

These tests exercise the real portAndroidAudioQueueEvent/HandleEvent helpers
from port/src/audio_pc.c without needing SDL3 or a real audio device.
"""
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]

MOCK = r'''
#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
typedef int32_t s32;
typedef struct { int value; } SDL_AtomicInt;
typedef struct { unsigned type; } SDL_Event;
enum {
    SDL_EVENT_WILL_ENTER_BACKGROUND = 1,
    SDL_EVENT_DID_ENTER_BACKGROUND,
    SDL_EVENT_DID_ENTER_FOREGROUND,
    SDL_EVENT_TERMINATING,
    SDL_EVENT_USER
};
static void SDL_SetAtomicInt(SDL_AtomicInt *a, int v) { a->value = v; }
static int SDL_GetAtomicInt(SDL_AtomicInt *a) { return a->value; }
static unsigned flushes;
void portVideoFlushSettings(void) { ++flushes; }
'''

CASES = r'''
int main(int argc, char **argv) {
    SDL_Event event = {0};
    assert(argc == 2);
    if (!strcmp(argv[1], "pause")) {
        assert(SDL_GetAtomicInt(&s_AndroidWantPaused) == 0 && flushes == 0);
        event.type = SDL_EVENT_WILL_ENTER_BACKGROUND;
        portAndroidAudioHandleEvent(&event);
        assert(SDL_GetAtomicInt(&s_AndroidWantPaused) == 1 && flushes == 1);
        event.type = SDL_EVENT_DID_ENTER_FOREGROUND;
        portAndroidAudioHandleEvent(&event);
        assert(SDL_GetAtomicInt(&s_AndroidWantPaused) == 0 && flushes == 1);
        event.type = SDL_EVENT_TERMINATING;
        portAndroidAudioHandleEvent(&event);
        assert(SDL_GetAtomicInt(&s_AndroidWantPaused) == 1 && flushes == 2);
    } else if (!strcmp(argv[1], "queue")) {
        event.type = SDL_EVENT_WILL_ENTER_BACKGROUND;
        portAndroidAudioQueueEvent(&event);
        assert(SDL_GetAtomicInt(&s_AndroidWantPaused) == 1 && flushes == 0);
        event.type = SDL_EVENT_DID_ENTER_FOREGROUND;
        portAndroidAudioQueueEvent(&event);
        assert(SDL_GetAtomicInt(&s_AndroidWantPaused) == 0 && flushes == 0);
        event.type = SDL_EVENT_USER;
        portAndroidAudioQueueEvent(&event);
        assert(SDL_GetAtomicInt(&s_AndroidWantPaused) == 0);
    } else {
        return 2;
    }
    return 0;
}
'''


class AndroidAudioTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        compiler = os.environ.get("CC") or shutil.which("clang") or shutil.which("gcc")
        if not compiler:
            raise unittest.SkipTest("A host C compiler is required")
        source = (ROOT / "port/src/audio_pc.c").read_text(encoding="utf-8")
        start = source.index("#ifdef __ANDROID__\nstatic SDL_AtomicInt s_AndroidWantPaused;")
        end = source.index("#endif", start) + len("#endif")
        cls.tmp = tempfile.TemporaryDirectory(prefix="midas-audio-")
        cls.addClassCleanup(cls.tmp.cleanup)
        directory = Path(cls.tmp.name)
        code = directory / "audio.c"
        code.write_text(MOCK + "\n#define __ANDROID__ 1\n" + source[start:end] + "\n" + CASES,
                        encoding="utf-8")
        cls.binary = directory / ("audio.exe" if os.name == "nt" else "audio")
        subprocess.run([compiler, "-std=c11", str(code), "-o", str(cls.binary)], check=True)

    def test_background_pauses_flushes_and_foreground_resumes(self):
        subprocess.run([str(self.binary), "pause"], check=True)

    def test_event_watch_queue_does_not_flush_on_watch_thread(self):
        subprocess.run([str(self.binary), "queue"], check=True)


if __name__ == "__main__":
    unittest.main()
