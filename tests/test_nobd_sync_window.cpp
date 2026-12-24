#include "nobd_sync_window.h"
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <random>

int main() {
    using M = NobdSyncWindow::Mask;
    constexpr M LP=1ull<<12, MP=1ull<<11, HP=1ull<<10, LK=1ull<<8;
    NobdSyncWindow w;
    // Three attacks separated by real 2ms gaps, no intermediate exposure.
    assert(w.step(LP,10000,5)==0);
    assert(w.step(LP|MP,12000,5)==0);
    assert(w.step(LP|MP|HP,14000,5)==0);
    assert(w.step(LP|MP|HP,14999,5)==0);
    assert(w.step(LP|MP|HP,15000,5)==(LP|MP|HP));
    assert(w.step(MP|HP,15001,5)==(MP|HP));
    assert(w.step(0,15002,5)==0);
    // Disabled mode is raw passthrough.
    assert(w.step(LP|LK,16000,0)==(LP|LK));
    // Brief tap released before window closes is intentionally dropped.
    assert(w.step(LP,17000,5)==0);
    assert(w.step(0,17500,5)==0);
    assert(w.step(0,22000,5)==0);
    // Simultaneous LP+MP, an already held HP, immediate releases.
    assert(w.step(HP,25000,5)==0);
    assert(w.step(HP,30000,5)==HP);
    assert(w.step(HP|LP|MP,31000,5)==HP);
    assert(w.step(HP|LP|MP,36000,5)==(HP|LP|MP));
    assert(w.step(LP|MP,36001,5)==(LP|MP));
    // 32-bit hardware timer rollover.
    w.reset();
    assert(w.step(LP,UINT32_MAX-2000u,5)==0);
    assert(w.step(LP|MP,0,5)==0);
    assert(w.step(LP|MP,2999,5)==(LP|MP));
    // Reset and time changes don't latch old state.
    w.reset();
    assert(w.step(0,0,5)==0);
    assert(w.step(LP,1,16)==0);
    assert(w.step(LP,16001,16)==LP);
    assert(w.step(0,16002,16)==0);
    // Random input, including a high GPIO and wrap. Output is always a subset of real inputs.
    std::mt19937 rng(2040);
    w.reset(); uint32_t now = UINT32_MAX-100;
    for(unsigned i=0;i<100000;++i) {
      now += rng()%800; M raw=(M(rng())|M(rng())<<32)&0x8000000000001f00ull;
      M out=w.step(raw,now,5);
      assert((out&~raw)==0);
    }
    puts("PASS: triple chord, basic timing, release, disabled, short tap, held inputs, timer wrap, reset, 100000 randomized input steps");
}
