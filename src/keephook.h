// Keeps a hook that another DLL takes away. weirdperformance.dll removes its own hooks at every logout by writing back the bytes it found, and as it hooks
// CM2Model::Animate before we do, that takes our hook off too: until the client restarts, everything of ours then hung on point 35, the right hand.
#pragma once
#include <windows.h>
#include <cstdint>
#include <cstring>

struct KeepHook {
  uint8_t *at = nullptr, *way = nullptr; uint8_t mine[5] = {}, code[16] = {}; int size = 0, returned = 0;
  // After hooking: remembers what it looks like. code: the function's own first instructions, whole ones, at least 5 bytes and nothing that depends on its address.
  void start(uintptr_t function, const uint8_t* first, int n) { at = reinterpret_cast<uint8_t*>(function); size = n; memcpy(code, first, n); memcpy(mine, at, 5); }
  // Puts it back if the function's own code is there again; original then leads there. Another DLL's hook is left alone: it may well call ours, and then they would call each other for ever.
  bool check(void** original) {
    if (!at || !memcmp(at, mine, 5) || memcmp(at, code, size)) return false;
    if (!way) {
      way = static_cast<uint8_t*>(VirtualAlloc(nullptr, 32, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE)); if (!way) { at = nullptr; return false; }
      memcpy(way, code, size); way[size] = 0xE9; const int32_t to = static_cast<int32_t>((at + size) - (way + size + 5)); memcpy(way + size + 1, &to, 4); FlushInstructionCache(GetCurrentProcess(), way, 32);
    }
    DWORD was; if (!VirtualProtect(at, 5, PAGE_EXECUTE_READWRITE, &was)) return false;
    *original = way; memcpy(at, mine, 5); VirtualProtect(at, 5, was, &was); FlushInstructionCache(GetCurrentProcess(), at, 5); ++returned; return true;
  }
};
