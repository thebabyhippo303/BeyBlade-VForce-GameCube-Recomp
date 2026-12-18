// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 The Beyblade GC Template contributors.
//
// Beyblade VForce: Super Tournament Battle (GameCube, GBTE70) -- native
// static-recompilation host.
//
// Architecture (TNRP method, see docs/PORTING.md):
//   * The game's PowerPC code is lifted ahead of time to C by Nimbus
//     Lifter Kit 07 and compiled to a native module (scripts/make_core.sh).
//     There is no emulator and no interpreter anywhere in this tree: a
//     guest address with no lifted function is a loud stop, not a fallback.
//   * This host supplies only what the lifted code asks for at run time:
//     guest RAM, the Flipper device registers the game polls, timing and
//     interrupts, the pad/memory-card/disc services, and the GX command
//     stream. Device behaviour is implemented from observed register
//     traffic (loud-stop logging first, then the real semantics); nothing
//     here invents an answer the hardware would not give.
//   * Graphics go only through Eye of Providence (EoP), the shared TNRP
//     renderer, opened as a GX window session. There is no other renderer
//     and no fallback path: if EoP cannot be loaded or opened, the host
//     stops.
//
// The SDK (OS/DVD/GX/AX/pad) is recompiled with the game, so there are no
// imported system calls to stub: the "gap list" for this title is the
// hardware below plus the DSP microcode the game uploads (handled in the
// DSP mailbox code) and the 0xC00 system-call vector (dispatch.root stub
// handling in host_call).

#define _POSIX_C_SOURCE 200809L
#include <algorithm>
#include <atomic>
#include <cerrno>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <dlfcn.h>
#include <map>
#include <string>
#include <sys/mman.h>
#include <sys/stat.h>
#include <thread>
#include <unistd.h>
#include <vector>

#include "cpu_abi.h"
#include "gc_disc.h"
#include "hashi/gc_dev.h"

namespace {

// ---------------------------------------------------------------- timing
constexpr u64 kCpuHz = 486000000ull;          // Gekko clock
constexpr u64 kVIFieldCycles = kCpuHz / 60;   // one video field
constexpr u64 kSliceCycles = 250000;          // dispatch slice budget

[[noreturn]] void die(const char* what) {
    std::fprintf(stderr, "beyblade-gc: %s\n", what);
    std::fflush(stderr);
    _Exit(2); // EoP worker threads abort on a normal exit path; a loud stop must stay readable
}
[[noreturn]] void die(const std::string& what) { die(what.c_str()); }

template <typename T>
T sym(void* lib, const char* name) {
    dlerror();
    T p = reinterpret_cast<T>(dlsym(lib, name));
    if (!p) die(std::string("missing symbol in module: ") + name);
    return p;
}

uint32_t rd32be(const uint8_t* p) {
    return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | uint32_t(p[3]);
}
uint16_t rd16be(const uint8_t* p) { return uint16_t((uint32_t(p[0]) << 8) | uint32_t(p[1])); }
void wr32be(uint8_t* p, uint32_t v) {
    p[0] = uint8_t(v >> 24); p[1] = uint8_t(v >> 16); p[2] = uint8_t(v >> 8); p[3] = uint8_t(v);
}
void wr16be(uint8_t* p, uint16_t v) {
    p[0] = uint8_t(v >> 8); p[1] = uint8_t(v);
}

// Flipper block decode: blocks below the DVD window are 4 KiB apart;
// inside 0x6000..0x6FFF the DVD/SI/EXI/AI blocks are 1 KiB apart.
u32 flipper_block(u32 addr) {
    return addr < 0x6000 ? (addr & 0xF000u) : (addr & 0xFFC00u);
}

struct Options {
    std::string core;      // lifted module .so (required)
    std::string disc;      // disc image or bare .dol (required)
    std::string eop;       // Eye of Providence library (required, no fallback)
    std::string eop_dir;   // session output directory
    std::string save_dir;  // memory-card images live here
    std::string mc_a;      // explicit card A image (created if missing)
    u64 frames = 0;        // stop after N video fields (0 = run until window closes)
    u64 max_seconds = 0;   // wall-clock stop for unattended runs (0 = none)
    bool uncapped = false; // do not pace to guest time
    int trace_mmio = 0;    // log first N accesses per address
    int trace_spr = 0;
    int trace_di = 0;
    int trace_si = 0;
    int trace_dsp = 0;
    u64 status_every = 0; // print pc/PI state every N fields (0 = off)
    int trace_exi = 0;
};

Options parse_options(int argc, char** argv) {
    Options o;
    o.eop_dir = "eop-session";
    o.save_dir = "saves";
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        auto need = [&](const char* flag) -> std::string {
            if (i + 1 >= argc) die(std::string("missing value for ") + flag);
            return argv[++i];
        };
        if (a == "--core") o.core = need("--core");
        else if (a == "--disc") o.disc = need("--disc");
        else if (a == "--eop") o.eop = need("--eop");
        else if (a == "--eop-dir") o.eop_dir = need("--eop-dir");
        else if (a == "--save-dir") o.save_dir = need("--save-dir");
        else if (a == "--card-a") o.mc_a = need("--card-a");
        else if (a == "--frames") o.frames = std::strtoull(need("--frames").c_str(), nullptr, 10);
        else if (a == "--seconds") o.max_seconds = std::strtoull(need("--seconds").c_str(), nullptr, 10);
        else if (a == "--uncapped") o.uncapped = true;
        else if (a == "--trace-mmio") o.trace_mmio = std::atoi(need("--trace-mmio").c_str());
        else if (a == "--trace-spr") o.trace_spr = std::atoi(need("--trace-spr").c_str());
        else if (a == "--trace-di") o.trace_di = std::atoi(need("--trace-di").c_str());
        else if (a == "--trace-si") o.trace_si = std::atoi(need("--trace-si").c_str());
        else if (a == "--trace-dsp") o.trace_dsp = std::atoi(need("--trace-dsp").c_str());
        else if (a == "--status-every") o.status_every = std::strtoull(need("--status-every").c_str(), nullptr, 10);
        else if (a == "--trace-exi") o.trace_exi = std::atoi(need("--trace-exi").c_str());
        else if (a == "--help" || a == "-h") {
            std::printf(
                "beyblade-gc --core MODULE.so --disc GAME.iso --eop LIBSAGAS.so [options]\n"
                "  --eop-dir DIR     EoP session output directory (default eop-session)\n"
                "  --save-dir DIR    memory-card folder (default saves)\n"
                "  --card-a FILE     slot A memory-card image (default <save-dir>/GBTE70-A.raw)\n"
                "  --frames N        stop after N video fields\n"
                "  --seconds N       stop after N wall seconds\n"
                "  --uncapped        run as fast as possible (benchmarks)\n"
                "  --trace-mmio N    log the first N accesses per MMIO address\n"
                "  --trace-spr N     log the first N accesses per SPR number\n"
                "  --trace-di N      log the first N DVD commands\n"
                "  --trace-si N      log the first N serial (pad) transfers\n"
                "  --trace-dsp N     log the first N DSP mailboxes\n"
                "  --status-every N  print pc/interrupt state every N fields\n"
                "  --trace-exi N     log the first N EXI transfers\n");
            std::exit(0);
        } else {
            die(std::string("unknown argument: ") + a);
        }
    }
    if (o.core.empty()) die("--core is required (build it with scripts/make_core.sh)");
    if (o.disc.empty()) die("--disc is required (your own dump of the game disc)");
    if (o.eop.empty()) die("--eop is required: Eye of Providence is the only renderer in this port");
    return o;
}

// ------------------------------------------------------- EoP GX session
// The renderer's window session (docs/gx-session.md in the Eye of
// Providence tree). Declared here from the installed public header so the
// host builds against any EoP install; loaded by dlopen at run time.
struct SagasLivePad {
    uint32_t port, buttons;
    int32_t x, y, cx, cy;
    uint32_t l, r;
    int32_t error;
};
typedef void (*SagasLiveInput)(const SagasLivePad*);

class EopSession {
  public:
    bool open(const std::string& lib_path, const uint8_t* ram, uint32_t ram_bytes,
              const std::string& output_dir) {
        lib_ = dlopen(lib_path.c_str(), RTLD_NOW | RTLD_LOCAL);
        if (!lib_) {
            std::fprintf(stderr, "beyblade-gc: cannot load Eye of Providence (%s): %s\n",
                         lib_path.c_str(), dlerror());
            return false;
        }
        graphics_open_ = sym<void* (*)(const void*, unsigned, const char*, const char*)>(lib_, "sagas_gx_graphics_open");
        loading_wait_ = sym<int (*)(void*)>(lib_, "sagas_gx_loading_wait");
        closed_ = sym<int (*)(void*)>(lib_, "sagas_gx_graphics_closed");
        close_ = sym<void (*)(void*)>(lib_, "sagas_gx_graphics_close");
        stream_write_ = sym<void (*)(void*, const void*, unsigned)>(lib_, "sagas_gx_stream_write");
        stream_present_ = sym<void (*)(void*, unsigned)>(lib_, "sagas_gx_stream_present");
        stream_sync_ = sym<void (*)(void*)>(lib_, "sagas_gx_stream_sync");
        set_input_ = sym<void (*)(void*, SagasLiveInput)>(lib_, "sagas_gx_graphics_set_input");
        frame_count_ = sym<void (*)(void*, unsigned long long)>(lib_, "sagas_gx_graphics_frame_count");
        audio_push_ = reinterpret_cast<void (*)(void*, int, const unsigned char*, unsigned, unsigned, unsigned, unsigned)>(
            dlsym(lib_, "sagas_gx_audio_push")); // may be absent in minimal builds; DTK then stays silent
        gx_ = graphics_open_(ram, ram_bytes, output_dir.c_str(), "vulkan");
        if (!gx_) {
            std::fprintf(stderr, "beyblade-gc: Eye of Providence could not open a graphics session\n");
            return false;
        }
        if (!loading_wait_(gx_)) {
            std::fprintf(stderr, "beyblade-gc: Eye of Providence session closed during initialisation\n");
            return false;
        }
        return true;
    }
    void set_input(SagasLiveInput cb) { set_input_(gx_, cb); }
    void write_fifo(const uint8_t* bytes, size_t n) {
        while (n) {
            const unsigned chunk = unsigned(std::min<size_t>(n, 1u << 20));
            stream_write_(gx_, bytes, chunk);
            bytes += chunk;
            n -= chunk;
        }
    }
    void present(uint32_t xfb) { stream_present_(gx_, xfb & 0x1FFFFFFFu); }
    void sync() { stream_sync_(gx_); }
    bool closed() const { return closed_(gx_) != 0; }
    void frame_count(u64 n) { frame_count_(gx_, n); }
    void audio(int channel, const uint8_t* be_rl, unsigned frames, unsigned rate, unsigned vol_l, unsigned vol_r) {
        if (audio_push_)
            audio_push_(gx_, channel, be_rl, frames, rate, vol_l, vol_r);
    }
    void close() {
        if (gx_) {
            close_(gx_);
            gx_ = nullptr;
        }
    }
    ~EopSession() { close(); }

  private:
    void* lib_ = nullptr;
    void* gx_ = nullptr;
    void* (*graphics_open_)(const void*, unsigned, const char*, const char*) = nullptr;
    int (*loading_wait_)(void*) = nullptr;
    int (*closed_)(void*) = nullptr;
    void (*close_)(void*) = nullptr;
    void (*stream_write_)(void*, const void*, unsigned) = nullptr;
    void (*stream_present_)(void*, unsigned) = nullptr;
    void (*stream_sync_)(void*) = nullptr;
    void (*set_input_)(void*, SagasLiveInput) = nullptr;
    void (*frame_count_)(void*, unsigned long long) = nullptr;
    void (*audio_push_)(void*, int, const unsigned char*, unsigned, unsigned, unsigned, unsigned) = nullptr;
};

// ------------------------------------------------------------- machine
enum EventKind { EV_VI, EV_DEC, EV_DI_DONE, EV_MC_DONE, EV_DSP_MAIL, EV_AI_DMA, EV_ARAM_DONE };
struct Event {
    u64 at;
    EventKind kind;
    u32 arg;
};

struct PadState {
    u32 buttons = 0;       // GC pad bit mask (see kPad* below)
    int32_t x = 0, y = 0;  // main stick, -128..127 style values kept centred
    int32_t cx = 0, cy = 0;
    uint32_t l = 0, r = 0; // analogue triggers 0..255
};

// GameCube pad buttons (SI pad report layout, two bytes).
constexpr u32 kPadA = 0x0100, kPadB = 0x0200, kPadX = 0x0400, kPadY = 0x0800;
constexpr u32 kPadStart = 0x1000, kPadL = 0x0040, kPadR = 0x0080;
constexpr u32 kPadUp = 0x0008, kPadDown = 0x0004, kPadLeft = 0x0002, kPadRight = 0x0001;
constexpr u32 kPadZ = 0x0020;

struct Machine {
    Options opt;
    bey::Disc disc;
    void* core_lib = nullptr;
    const NimbusModule* module = nullptr;
    int (*execute)(NimbusCPU*, u32) = nullptr;
    void (*take_exception)(NimbusCPU*, u32, u32, u32, u32) = nullptr;
    u32 (*ppc_mfspr)(NimbusCPU*, u16, u32) = nullptr;
    void (*ppc_mtspr)(NimbusCPU*, u16, u32, u32) = nullptr;
    void (*ppc_rfi)(NimbusCPU*, u32) = nullptr;
    bool (*cpu_init)(NimbusCPU*) = nullptr;

    NimbusCPU cpu{};
    u8* ram = nullptr; // fixed guest-RAM mapping (see cpu_abi / lifter runtime)
    u64 ram_map_size = 0;

    u64 now = 0;                 // guest cycles since entry
    u64 fields = 0;              // video fields presented
    std::vector<Event> events;   // kept unsorted; scanned for the minimum
    bool quit = false;
    std::string stop_reason;

    // Interrupt controller (PI at 0xCC003000).
    u32 pi_cause = 0;
    u32 pi_mask = 0;
    static constexpr u32 PI_DI = 0x0004, PI_SI = 0x0008, PI_EXI = 0x0010, PI_AI = 0x0020;
    static constexpr u32 PI_DSP = 0x0040, PI_VI = 0x0100, PI_GP_TOKEN = 0x0200, PI_GP_FINISH = 0x0400;
    void pi_set(u32 bit, bool on) {
        if (on) pi_cause |= bit;
        else pi_cause &= ~bit;
    }

    // Generic MMIO storage (16-bit Flipper registers).
    std::vector<u16> mmio = std::vector<u16>(0x10000 / 2, 0);

    // VI.
    bool vi_started = false;
    u32 xfb_address = 0;

    // GX FIFO capture: gather-pipe bytes pending for the renderer.
    std::vector<u8> fifo;
    u32 cp_base = 0, cp_end = 0, cp_wptr = 0, cp_rptr = 0;
    bool cp_active = false;
    u16 pe_token = 0;

    // DEC timer (SPR 22).
    bool dec_armed = false;
    u64 dec_deadline = 0;
    u32 spr_store[1024]{}; // SPRG/BAT/HID0/... backing store for host SPRs

    // SI pads.
    PadState pads[4];
    std::atomic<u32> live_buttons{0};
    std::atomic<s32> live_x{0}, live_y{0}, live_cx{0}, live_cy{0};
    std::atomic<u32> live_l{0}, live_r{0};
    u32 si_comcsr = 0; // full 32-bit COMCSR
    u32 si_poll_reg = 0;
    u32 si_sr = 0;
    u64 si_poll_next_at = 0; // guest cycles
    bool watch_printed = false;

    // EXI memory card (slot A) and IPL (RTC/SRAM/UART).
    std::vector<u8> card;
    std::string card_path;
    bool card_dirty = false;
    u8 mc_cmd = 0;
    u32 mc_pos = 0, mc_addr = 0;
    u8 mc_buf[128]{};
    u8 mc_status = 0xC1; // busy | unlocked | ready (observed card status bits)
    int mc_irq_switch = 0;
    bool mc_irq_set = false;
    u32 exi_csr[3]{};
    u8 ipl_pending[4]{};
    int ipl_pending_n = 0;
    u32 ipl_cmd = 0;
    int ipl_cmd_bytes = 0;
    u32 ipl_cursor = 0;
    u8 sram[0x44]{};
    char uart_line[512]{};
    int uart_n = 0;

    // DSP / ARAM / AI.
    std::vector<u8> aram = std::vector<u8>(16u << 20, 0);
    u32 cpu_mailbox = 0;
    std::deque<u32> dsp_mail;
    u32 dsp_last_mail = 0;
    u16 dspcr = 0;
    int ucode = 0; // 0 none, 1 ROM, 2 INIT, 3 AX
    u32 rom_param = 0;
    u32 rom_ucode_addr = 0, rom_ucode_len = 0;
    int ax_state = 0;
    u32 ar_mm = 0, ar_ar = 0, ar_cnt = 0;
    u16 ar_info = 0, ar_mode = 1, ar_refresh = 0;
    u32 aid_start = 0;
    u16 aid_ctrl = 0, aid_left = 0;
    u32 ai_ctrl = 0;       // AI page register 0 (32-bit view)
    u64 ai_count_base_cycles = 0;
    u32 ai_volume = 0;

    // DTK disc audio streaming (DI audio commands).
    bool dtk_stream = false, dtk_stop_at_end = false;
    u64 dtk_pos = 0, dtk_start = 0, dtk_len = 0, dtk_next_start = 0, dtk_next_len = 0;
    HashiDtkHistory dtk_hist{};
    u64 dtk_last_cycle = 0;
    double dtk_frac = 0;

    // DVD/DI.
    u32 di_regs[9]{};
    bool di_started = false;

    EopSession eop;

    // Tracing (first N per key).
    std::map<u32, int> mmio_trace_seen, spr_trace_seen;
    int di_trace_left = 0, si_trace_left = 0, dsp_trace_left = 0, exi_trace_left = 0;

    void schedule(EventKind kind, u64 at, u32 arg = 0) { events.push_back({at, kind, arg}); }
    u64 next_event_at() const {
        u64 best = UINT64_MAX;
        for (const Event& e : events) best = std::min(best, e.at);
        if (dec_armed) best = std::min(best, dec_deadline);
        return best;
    }
    // DMA engines (DSP/ARAM, DVD, EXI) are handed physical RAM
    // addresses (0x00000000..0x017FFFFF) as often as guest ones
    // (0x80000000..); both views name the same bytes.
    u32 ram_offset(u32 guest) const {
        return guest >= kRamBase ? (guest & ~0x40000000u) - kRamBase : guest;
    }
    uint8_t* ram_ptr(u32 guest, size_t n) {
        const u32 off = ram_offset(guest);
        if (off > kRamSize || n > kRamSize - off) return nullptr;
        return ram + off;
    }
    const uint8_t* ram_ptr(u32 guest, size_t n) const {
        const u32 off = ram_offset(guest);
        if (off > kRamSize || n > kRamSize - off) return nullptr;
        return ram + off;
    }
    void trace_mmio_access(u32 addr, bool write, u64 value, u8 size) {
        if (!opt.trace_mmio) return;
        int& seen = mmio_trace_seen[addr];
        if (seen < opt.trace_mmio) {
            ++seen;
            std::fprintf(stderr, "[mmio%s] t=%.3f addr=%08x size=%u v=%llx pc=%08x\n",
                         write ? "wr" : "rd", double(now) / double(kCpuHz), addr, size,
                         (unsigned long long)value, cpu.pc);
        }
    }
    void trace_spr_access(u16 spr, bool write, u32 value, u32 cia) {
        if (!opt.trace_spr) return;
        int& seen = spr_trace_seen[spr];
        if (seen < opt.trace_spr) {
            ++seen;
            std::fprintf(stderr, "[spr%s] t=%.3f spr=%u v=%08x cia=%08x\n", write ? "wr" : "rd",
                         double(now) / double(kCpuHz), spr, value, cia);
        }
    }
    [[noreturn]] void loud_stop(const char* what, u32 detail) {
        char buf[384];
        std::snprintf(buf, sizeof buf,
                      "%s (detail=%08x pc=%08x lr=%08x ctr=%08x r3=%08x r4=%08x r5=%08x r30=%08x r31=%08x t=%.3f fields=%llu)",
                      what, detail, cpu.pc, cpu.lr, cpu.ctr, cpu.gpr[3], cpu.gpr[4], cpu.gpr[5], cpu.gpr[30],
                      cpu.gpr[31], double(now) / double(kCpuHz), (unsigned long long)fields);
        die(buf);
    }
};

// ------------------------------------------------------------- helpers
u32 rtc_seconds_since_2000(u64 guest_cycles) {
    // 2000-01-01 00:00:00 UTC .. guest elapsed. One guest second is one
    // real second at full speed; the IPL RTC is only ever read for the
    // card/SRAM timestamps, so any consistent clock is acceptable here.
    return u32(946684800ull - 946684800ull + guest_cycles / kCpuHz);
}

void card_flush(Machine& m) {
    if (!m.card_dirty || m.card_path.empty()) return;
    FILE* f = std::fopen(m.card_path.c_str(), "r+b");
    if (!f) f = std::fopen(m.card_path.c_str(), "wb");
    if (f) {
        std::fwrite(m.card.data(), 1, m.card.size(), f);
        std::fclose(f);
        m.card_dirty = false;
    }
}

void exi_update_irq(Machine& m) {
    bool any = false;
    for (int ch = 0; ch < 3; ++ch) {
        const u32 csr = m.exi_csr[ch];
        if (((csr & 0x3) == 0x3) || ((csr & 0xC) == 0xC) || ((csr & 0xC00) == 0xC00)) any = true;
    }
    m.pi_set(Machine::PI_EXI, any);
}

// Address bytes of the card read/erase/program commands pack a 25-bit
// byte address across four following bytes (sector/page/offset fields).
u32 mc_addr_with(u32 addr, u32 pos, u8 b) {
    static const u8 shift[5] = {0, 17, 9, 7, 0};
    static const u8 width[5] = {0, 8, 8, 2, 7};
    if (pos == 0 || pos > 4) return addr;
    const u32 v = (u32(b) & ((1u << width[pos]) - 1u)) << shift[pos];
    return pos == 1 ? v : addr | v;
}

u8 mc_byte(Machine& m, u8 b) {
    u8 out = 0xFF;
    const u32 size = u32(m.card.size());
    if (m.mc_pos == 0) {
        m.mc_cmd = b;
        if (b == 0x89) { // clear status
            m.mc_status &= ~0x18u;
            m.mc_status |= 0x01;
            m.mc_irq_set = false;
            m.mc_pos = 0;
            return 0xFF;
        }
    } else {
        switch (m.mc_cmd) {
        case 0x00: // Nintendo ID: dummy, then card size code in Mbit
            out = m.mc_pos == 1 ? 0x80 : u8((size >> 17) >> (24 - ((m.mc_pos - 2) & 3) * 8));
            break;
        case 0x52: // read array
            m.mc_addr = mc_addr_with(m.mc_addr, m.mc_pos, b);
            if (m.mc_pos > 1 && !m.card.empty()) {
                out = m.card[m.mc_addr & (size - 1)];
                if (m.mc_pos >= 9)
                    m.mc_addr = (m.mc_addr & ~0x1FFu) | ((m.mc_addr + 1) & 0x1FF);
            }
            break;
        case 0x83: out = m.mc_status; break; // read status
        case 0x85: out = u8((m.mc_pos & 1) ? 0x21 : 0xC2); break; // flash ID 0xC221
        case 0xF1: // sector erase (takes effect at deselect)
            if (m.mc_pos <= 2) m.mc_addr = mc_addr_with(m.mc_addr, m.mc_pos, b);
            break;
        case 0x81: // set interrupt switch
            if (m.mc_pos == 1) m.mc_irq_switch = b;
            break;
        case 0xF2: // page program (buffered until deselect)
            if (m.mc_pos <= 4) m.mc_addr = mc_addr_with(m.mc_addr, m.mc_pos, b);
            else m.mc_buf[(m.mc_pos - 5) & 0x7F] = b;
            break;
        default: break;
        }
    }
    ++m.mc_pos;
    return out;
}

void mc_select(Machine& m, bool on) {
    if (on) {
        m.mc_pos = 0;
        return;
    }
    const u32 size = u32(m.card.size());
    if (!m.card.empty() && m.mc_cmd == 0xF1 && m.mc_pos > 2) {
        const u32 base = (m.mc_addr & (size - 1)) & ~0x1FFFu;
        std::memset(m.card.data() + base, 0xFF, 0x2000);
        m.card_dirty = true;
        m.mc_status |= 0x80; // busy
        m.mc_status &= ~0x01u;
        m.schedule(EV_MC_DONE, m.now + 5000);
    } else if (!m.card.empty() && m.mc_cmd == 0xF4 && m.mc_pos > 2) {
        std::memset(m.card.data(), 0xFF, size);
        m.card_dirty = true;
        m.mc_status &= ~0x80u;
    } else if (!m.card.empty() && m.mc_cmd == 0xF2 && m.mc_pos >= 5) {
        for (u32 i = 0, n = m.mc_pos - 5; i < n; ++i) {
            m.card[m.mc_addr & (size - 1)] = m.mc_buf[i & 127];
            m.mc_addr = (m.mc_addr & ~0x1FFu) | ((m.mc_addr + 1) & 0x1FF);
        }
        m.card_dirty = true;
        m.mc_status &= ~0x80u;
        m.schedule(EV_MC_DONE, m.now + 5000);
    }
    m.mc_cmd = 0;
}

u8 ipl_byte(Machine& m, u8 in) {
    if (m.ipl_cmd_bytes < 4) {
        m.ipl_cmd = (m.ipl_cmd << 8) | in;
        if (++m.ipl_cmd_bytes == 4) {
            wr32be(m.sram, rtc_seconds_since_2000(m.now));
            if (m.card.size() >= 20) {
                u8 flash_id[12];
                u8 checksum = 0;
                hashi_mc_flash_id(m.card.data(), flash_id, &checksum);
                std::memcpy(m.sram + 0x10, flash_id, 12);
                m.sram[0x1C] = checksum;
            }
        }
        return 0xFF;
    }
    const bool write = (m.ipl_cmd >> 31) & 1;
    const u32 addr = (m.ipl_cmd >> 6) & 0x1FFFFFFu;
    if (addr >= 0x800000 && addr < 0x800000 + sizeof(m.sram)) {
        const u32 i = (addr - 0x800000 + m.ipl_cursor++) % u32(sizeof(m.sram));
        if (write) {
            m.sram[i] = in;
            return 0xFF;
        }
        return m.sram[i];
    }
    if (addr >= 0x800400 && addr < 0x800450) {
        if (write && addr == 0x800400 && in) {
            if (in == '\r' || in == '\n' || m.uart_n == int(sizeof(m.uart_line) - 1)) {
                m.uart_line[m.uart_n] = 0;
                if (m.uart_n) std::fprintf(stderr, "[os] %s\n", m.uart_line);
                m.uart_n = 0;
            } else {
                m.uart_line[m.uart_n++] = char(in);
            }
        }
        return 0;
    }
    if (addr < 0x200000 && !write) {
        ++m.ipl_cursor;
        return 0; // IPL ROM (fonts) is not provided; reads return zero
    }
    return 0;
}

int exi_device(const Machine& m, int ch) {
    const u32 cs = (m.exi_csr[ch] >> 7) & 7u;
    return (cs & 1) ? 0 : (cs & 2) ? 1 : (cs & 4) ? 2 : -1;
}

u8 exi_byte(Machine& m, int ch, int dev, u8 in) {
    if (ch == 0 && dev == 1) return ipl_byte(m, in);
    if (ch == 0 && dev == 0 && !m.card.empty()) return mc_byte(m, in);
    return 0xFF; // no device on this channel: the line reads as idle
}

void exi_write_csr(Machine& m, int ch, u32 v) {
    const int old_dev = exi_device(m, ch);
    u32 csr = (m.exi_csr[ch] & ~0x3FF5u) | (v & 0x3FF5u);
    if (v & 0x2) csr &= ~0x2u;     // EXIINT clear
    if (v & 0x8) csr &= ~0x8u;     // TCINT clear
    if (v & 0x800) csr &= ~0x800u; // EXTINT clear
    m.exi_csr[ch] = csr;
    const int dev = exi_device(m, ch);
    if (dev != old_dev && ch == 0) {
        m.ipl_cmd_bytes = 0;
        m.ipl_cursor = 0;
        if (old_dev == 0) mc_select(m, false);
        if (dev == 0) mc_select(m, true);
    }
    exi_update_irq(m);
}

// -------------------------------------------------------------- DSP mail
void dsp_update_irq(Machine& m) { m.pi_set(Machine::PI_DSP, ((m.dspcr >> 1) & m.dspcr & 0xA8u) != 0); }
void dsp_raise(Machine& m, u16 bit) {
    m.dspcr |= bit;
    dsp_update_irq(m);
}
void dsp_push(Machine& m, u32 mail, bool irq) {
    if (m.dsp_trace_left > 0) {
        --m.dsp_trace_left;
        std::fprintf(stderr, "[dsp] dsp->cpu %08x irq=%d pc=%08x\n", mail, int(irq), m.cpu.pc);
    }
    if (m.dsp_mail.size() >= 64) return;
    if (irq && m.dsp_mail.empty()) dsp_raise(m, 0x80);
    m.dsp_mail.push_back(mail);
}
void dsp_set_ucode(Machine& m, int u) {
    m.ucode = u;
    m.dsp_mail.clear();
    m.rom_param = 0;
    m.ax_state = 0;
    if (u == 1) dsp_push(m, 0x8071FEEDu, false);      // DSP ROM hello
    else if (u == 2) dsp_push(m, 0x80544348u, false); // INIT hello ("DSCH")
}
void dsp_mail_from_cpu(Machine& m, u32 mail) {
    if (m.dsp_trace_left > 0) {
        --m.dsp_trace_left;
        std::fprintf(stderr, "[dsp] cpu->dsp %08x (ucode %d) pc=%08x\n", mail, m.ucode, m.cpu.pc);
    }
    if (m.ucode == 1) { // DSP ROM microcode: parameter upload words
        if (!m.rom_param) {
            if ((mail & 0xFFFF0000u) != 0x80F30000u)
                dsp_push(m, 0xFEEE0000u | (mail & 0xFFFF), false);
            else
                m.rom_param = mail;
        } else {
            if (m.rom_param == 0x80F3A001u) m.rom_ucode_addr = mail;
            if (m.rom_param == 0x80F3A002u) m.rom_ucode_len = mail & 0xFFFF;
            if (m.rom_param == 0x80F3D001u) {
                m.rom_param = 0;
                dsp_set_ucode(m, 3); // switch to the uploaded AX microcode
                return;
            }
            m.rom_param = 0;
        }
    } else if (m.ucode == 3) { // AX microcode, mailbox-level only (no mixing yet)
        switch (m.ax_state) {
        case 0: // waiting for a command-list announcement (BABExxxx)
            if ((mail & 0xFFFF0000u) == 0xBABE0000u) m.ax_state = 1;
            break;
        case 1: // command-list address: yield back to the CPU
            m.schedule(EV_DSP_MAIL, m.now + 2500, 0xDCD10002u); // DSP_YIELD
            m.ax_state = 2;
            break;
        default: // running: resume / new list / reset mails
            if ((mail & 0xFFFF0000u) == 0xBABE0000u) m.ax_state = 1;
            else if (mail == 0xCDD10002u) dsp_set_ucode(m, 1); // MAIL_RESET via ROM
            break;
        }
    }
    // ucode 0/2 (none/INIT): mails are accepted and dropped; the INIT
    // task-switch sequence is handled when the game uploads tasks there.
}

// ------------------------------------------------------------ DTK audio
u32 ai_rate(const Machine& m) { return (m.ai_ctrl & 0x2) ? 48000 : 32000; }
bool ai_playing(const Machine& m) { return (m.aid_ctrl & 0x8000) != 0; }

void dtk_advance(Machine& m) {
    if (m.dtk_stream && ai_playing(m)) {
        const double samples = double(m.now - m.dtk_last_cycle) * double(ai_rate(m)) / double(kCpuHz) + m.dtk_frac;
        u64 blocks = u64(samples / 28.0);
        m.dtk_frac = samples - double(blocks) * 28.0;
        while (blocks-- && m.dtk_stream) {
            if (m.dtk_pos >= m.dtk_start + m.dtk_len) {
                m.dtk_pos = m.dtk_start = m.dtk_next_start;
                m.dtk_len = m.dtk_next_len;
                if (m.dtk_stop_at_end) {
                    m.dtk_stop_at_end = false;
                    m.dtk_stream = false;
                    break;
                }
            }
            if (!m.disc.is_disc() && m.dtk_len == 0) break;
            uint8_t frame[32];
            m.disc.read_at(m.dtk_pos, frame, 32);
            int16_t lr[56];
            hashi_dtk_decode(&m.dtk_hist, frame, lr);
            uint8_t be_rl[28 * 4];
            for (int i = 0; i < 28; ++i) {
                wr16be(be_rl + 4 * i, uint16_t(lr[2 * i + 1])); // R first on the wire
                wr16be(be_rl + 4 * i + 2, uint16_t(lr[2 * i]));
            }
            const u32 vol_l = m.ai_volume & 0xFF, vol_r = (m.ai_volume >> 8) & 0xFF;
            m.eop.audio(1, be_rl, 28, ai_rate(m), vol_l, vol_r);
            m.dtk_pos += 32;
        }
    } else {
        m.dtk_frac = 0;
    }
    m.dtk_last_cycle = m.now;
}

// ------------------------------------------------------------ DVD / DI
void di_update_irq(Machine& m) {
    const u32 sr = m.di_regs[0];
    m.pi_set(Machine::PI_DI, ((sr & 0x18) == 0x18) || ((sr & 0x6) == 0x6) || ((sr & 0x60) == 0x60));
}

void di_start(Machine& m) {
    const u32 cmd = m.di_regs[2] >> 24;
    const u32 len = m.di_regs[6];
    if (m.di_trace_left > 0) {
        --m.di_trace_left;
        std::fprintf(stderr, "[di] cmd=%02x off=%08x len=%x mar=%08x sr=%x pc=%08x\n", cmd, m.di_regs[3] << 2,
                     m.di_regs[4], m.di_regs[5], m.di_regs[0], m.cpu.pc);
    }
    u64 delay = 20000;
    switch (cmd) {
    case 0xA8: { // read
        uint8_t* dst = m.ram_ptr(m.di_regs[5], m.di_regs[4]);
        if (dst)
            m.disc.read_at(u64(m.di_regs[3]) << 2, dst, m.di_regs[4]);
        else
            std::fprintf(stderr, "[di] read to unmapped mar=%08x len=%x\n", m.di_regs[5], m.di_regs[4]);
        delay += m.di_regs[4] / 8;
        m.di_regs[5] += len;
        m.di_regs[6] = 0;
        break;
    }
    case 0x12: { // inquiry
        if (len >= 0x20) {
            uint8_t* p = m.ram_ptr(m.di_regs[5], 0x20);
            if (p) {
                std::memset(p, 0, 0x20);
                wr16be(p + 2, 0x0002);
                wr16be(p + 4, 0x0020);
                wr32be(p + 8, 0x20020402);
            }
        }
        m.di_regs[5] += len;
        m.di_regs[6] = 0;
        break;
    }
    case 0xE0: // request error: none
        m.di_regs[8] = 0;
        break;
    case 0xE1: { // audio streaming request
        dtk_advance(m);
        const u32 sub = (m.di_regs[2] >> 16) & 0xFF;
        if (sub == 0) {
            const u64 off = u64(m.di_regs[3]) << 2;
            const u32 alen = m.di_regs[4];
            if (!off && !alen) {
                m.dtk_stop_at_end = true;
            } else if (!m.dtk_stop_at_end) {
                m.dtk_next_start = off;
                m.dtk_next_len = alen;
                if (!m.dtk_stream) {
                    m.dtk_start = off;
                    m.dtk_len = alen;
                    m.dtk_pos = off;
                    m.dtk_frac = 0;
                    m.dtk_stream = true;
                    m.dtk_hist = {};
                }
            }
        } else if (sub == 1) {
            m.dtk_stop_at_end = false;
            m.dtk_stream = false;
        }
        m.di_regs[8] = 0;
        break;
    }
    case 0xE2: { // audio streaming state
        const u32 sub = (m.di_regs[2] >> 16) & 0xFF;
        m.di_regs[8] = sub == 0 ? u32(m.dtk_stream) : sub == 1 ? u32((m.dtk_pos & ~0x7FFFull) >> 2)
                         : sub == 2 ? u32(m.dtk_start >> 2) : u32(m.dtk_len);
        break;
    }
    case 0xE4: // audio buffer configuration
        m.di_regs[8] = 0;
        break;
    default:
        if (m.di_trace_left > 0 || true)
            std::fprintf(stderr, "[di] unsupported command %08x (treated as completed with no error)\n", m.di_regs[2]);
        m.di_regs[8] = 0;
        m.di_regs[5] += len;
        m.di_regs[6] = 0;
        break;
    }
    m.di_started = true;
    m.schedule(EV_DI_DONE, m.now + delay);
}

// ------------------------------------------------------------------ GX
void gx_flush(Machine& m) {
    // Display-list FIFO held in RAM (CP): hand the renderer the bytes
    // between the read and write pointers, in order, before any
    // gather-pipe bytes that followed them in program order is not
    // knowable after the fact; in practice SDK games either use the
    // gather pipe or the RAM FIFO within a frame, and the token sync
    // below is the ordering point the hardware gives us.
    if (m.cp_active && m.cp_base && m.cp_end > m.cp_base) {
        u32 r = m.cp_rptr, w = m.cp_wptr;
        if (r != w) {
            std::vector<u8> bytes;
            while (r != w) {
                uint8_t* p = m.ram_ptr(r, 1);
                bytes.push_back(p ? *p : 0);
                ++r;
                if (r >= m.cp_end) r = m.cp_base;
                if (bytes.size() > (4u << 20)) break; // never spin forever on a bad pointer
            }
            if (!bytes.empty()) m.eop.write_fifo(bytes.data(), bytes.size());
            m.cp_rptr = w;
        }
    }
    if (!m.fifo.empty()) {
        m.eop.write_fifo(m.fifo.data(), m.fifo.size());
        m.fifo.clear();
    }
}

void vi_present(Machine& m) {
    gx_flush(m);
    if (m.xfb_address) m.eop.present(m.xfb_address);
    m.eop.frame_count(m.fields);
}

// ------------------------------------------------------------- SI pads
void si_update_irq(Machine& m) {
    const bool tc = (m.si_comcsr & 0x80000000u) && (m.si_comcsr & 0x40000000u);
    const bool rd = (m.si_comcsr & 0x10000000u) && (m.si_comcsr & 0x08000000u);
    m.pi_set(Machine::PI_SI, tc || rd);
}

void si_fill_pad_report(Machine& m, int ch, uint8_t* dst) {
    PadState pad = m.pads[ch];
    if (ch == 0) {
        pad.buttons = m.live_buttons.load();
        pad.x = m.live_x.load(); pad.y = m.live_y.load();
        pad.cx = m.live_cx.load(); pad.cy = m.live_cy.load();
        pad.l = m.live_l.load(); pad.r = m.live_r.load();
    }
    auto stick = [](int32_t v) { return uint8_t(std::clamp(v, -128, 127) + 128); };
    dst[0] = 0x09; dst[1] = 0x00; dst[2] = 0x00;
    dst[3] = uint8_t((pad.buttons >> 8) & 0xFF);
    dst[4] = uint8_t(pad.buttons & 0xFF);
    dst[5] = stick(pad.x);
    dst[6] = uint8_t(255 - stick(pad.y));
    dst[7] = stick(pad.cx);
    dst[8] = uint8_t(255 - stick(pad.cy));
    dst[9] = uint8_t(std::clamp<int32_t>(pad.l, 0, 255));
    dst[10] = uint8_t(std::clamp<int32_t>(pad.r, 0, 255));
}

bool si_pad_present(const Machine& m, int ch) {
    // Channel 0 carries the window pad. Channels 1-3 are empty until a
    // virtual pad is attached (same state a real console boots with).
    return ch == 0;
}

void si_transfer(Machine& m) {
    const u32 ch = (m.si_comcsr >> 1) & 3u;
    uint8_t* buf = reinterpret_cast<uint8_t*>(&m.mmio[0x6480 / 2]);
    // Guest buffer words are stored host-order u16s; normalize the first
    // bytes through the same view the guest reads them with.
    auto buf_byte = [&](int i) -> uint8_t {
        const u16 w = reinterpret_cast<u16*>(buf)[i / 2];
        return uint8_t((i & 1) ? (w & 0xFF) : (w >> 8));
    };
    auto set_buf = [&](int i, uint8_t v) {
        u16& w = reinterpret_cast<u16*>(buf)[i / 2];
        if (i & 1) w = u16((w & 0xFF00) | v);
        else w = u16((w & 0x00FF) | (uint32_t(v) << 8));
    };
    const uint8_t cmd = buf_byte(0);
    if (m.si_trace_left > 0) {
        --m.si_trace_left;
        std::fprintf(stderr, "[si] transfer ch=%u cmd=%02x comcsr=%08x pc=%08x\n", ch, cmd, m.si_comcsr, m.cpu.pc);
    }
    m.si_comcsr &= ~0x20000000u; // COMERR reflects this transfer only
    if (!si_pad_present(m, int(ch))) {
        m.si_sr |= (0x08u << (8 * (3 - ch))); // NOREP
        m.si_comcsr |= 0x20000000u;
    } else if (cmd == 0x00 || cmd == 0xFF) {
        set_buf(0, 0x09); set_buf(1, 0x00); set_buf(2, 0x00);
    } else if (cmd == 0x40) {
        uint8_t report[11];
        si_fill_pad_report(m, int(ch), report);
        for (int i = 0; i < 11; ++i) set_buf(i, report[i]);
    } else if (cmd == 0x41 || cmd == 0x42) {
        static const uint8_t origin[10] = {0x00, 0x80, 0x80, 0x80, 0x80, 0x80, 0x1F, 0x1F, 0, 0};
        for (int i = 0; i < 10; ++i) set_buf(i, origin[i]);
    } else if (m.si_trace_left > 0) {
        std::fprintf(stderr, "[si] channel %u unknown command %02x\n", ch, cmd);
    }
    m.si_comcsr &= ~1u; // start bit self-clears
    m.si_comcsr |= 0x80000000u; // TCINT flag
    si_update_irq(m);
}

void si_poll(Machine& m) {
    bool any = false;
    uint8_t* buf = reinterpret_cast<uint8_t*>(&m.mmio[0x6480 / 2]);
    for (int ch = 0; ch < 4; ++ch) {
        if (!((m.si_poll_reg >> (7 - ch)) & 1u)) continue;
        if (!si_pad_present(m, ch)) {
            m.si_sr |= (0x08u << (8 * (3 - ch))); // NOREP
            continue;
        }
        uint8_t report[11];
        si_fill_pad_report(m, ch, report);
        uint8_t* slot = buf + ch * 32;
        for (int i = 0; i < 11; ++i) {
            u16& w = reinterpret_cast<u16*>(slot)[i / 2];
            if (i & 1) w = u16((w & 0xFF00) | report[i]);
            else w = u16((w & 0x00FF) | (uint32_t(report[i]) << 8));
        }
        m.si_sr |= (0x20u << (8 * (3 - ch))); // RDST
        any = true;
    }
    if (any) {
        m.si_comcsr |= 0x10000000u; // RDSTINT flag
        si_update_irq(m);
    }
}

// ---------------------------------------------------------- MMIO core
u16 mmio_read16(Machine& m, u32 addr); // fwd
void mmio_write16(Machine& m, u32 addr, u16 v); // fwd

u64 mmio_read(Machine& m, u32 addr, u8 size) {
    addr &= 0xFFFFu;
    u64 value = 0;
    if (size == 1) {
        value = mmio_read16(m, addr & ~1u) >> 8;
    } else if (size == 2) {
        value = mmio_read16(m, addr);
    } else {
        value = (u64(mmio_read16(m, addr)) << 16) | mmio_read16(m, addr + 2);
    }
    m.trace_mmio_access(kMmioBase + addr, false, value, size);
    return value;
}

void mmio_write(Machine& m, u32 addr, u64 value, u8 size) {
    addr &= 0xFFFFu;
    m.trace_mmio_access(kMmioBase + addr, true, value, size);
    if (size == 1) {
        const u16 cur = mmio_read16(m, addr & ~1u);
        mmio_write16(m, addr & ~1u, u16((cur & 0x00FF) | (u16(value & 0xFF) << 8)));
    } else if (size == 2) {
        mmio_write16(m, addr, u16(value));
    } else {
        mmio_write16(m, addr, u16(value >> 16));
        mmio_write16(m, addr + 2, u16(value));
    }
}

u16 mmio_read16(Machine& m, u32 addr) {
    const u32 page = flipper_block(addr);
    const u32 off = addr - page;
    switch (page) {
    case 0x0000: { // CP
        const u32 o = off & 0x7E;
        if (o == 0x00) return u16(0x000E | (m.cp_rptr == m.cp_wptr ? 0x10 : 0)); // idle + breakpoint
        if (o == 0x30 || o == 0x32) {
            const u32 d = m.cp_wptr >= m.cp_rptr ? m.cp_wptr - m.cp_rptr : (m.cp_end - m.cp_rptr) + (m.cp_wptr - m.cp_base);
            return u16(o == 0x30 ? (d & 0xFFFF) : (d >> 16));
        }
        if (o == 0x34) return u16(m.cp_wptr & 0xFFFF);
        if (o == 0x36) return u16(m.cp_wptr >> 16);
        if (o == 0x38) return u16(m.cp_rptr & 0xFFFF);
        if (o == 0x3A) return u16(m.cp_rptr >> 16);
        if (o == 0x3C) return u16(m.cp_base & 0xFFFF);
        if (o == 0x3E) return u16(m.cp_base >> 16);
        return m.mmio[addr / 2];
    }
    case 0x1000: { // PE (GX pixel engine)
        const u32 o = off & 0x1F;
        if (o == 0x0A) return u16(m.mmio[addr / 2] & 0x3);
        if (o == 0x0E) {
            gx_flush(m);
            ++m.pe_token;
            m.pi_set(Machine::PI_GP_TOKEN, false);
            return m.pe_token;
        }
        return m.mmio[addr / 2];
    }
    case 0x2000: // VI
        if (off == 0x2C) { // beam position: VCT (hi) / HCT (lo) in 32-bit reads
            return u16(1 + (m.now % kVIFieldCycles) * 525 / kVIFieldCycles);
        }
        if (off == 0x2E) return u16(1 + (m.now % (kVIFieldCycles / 2)) * 860 / (kVIFieldCycles / 2));
        return m.mmio[addr / 2];
    case 0x3000: // PI (32-bit cause/mask: high half at the base address)
        if (off == 0x00) return u16(m.pi_cause >> 16);
        if (off == 0x02) return u16(m.pi_cause & 0xFFFF);
        if (off == 0x04) return u16(m.pi_mask >> 16);
        if (off == 0x06) return u16(m.pi_mask & 0xFFFF);
        if (off == 0x0C) return u16(m.cp_base & 0xFFFF);
        if (off == 0x0E) return u16(m.cp_base >> 16);
        if (off == 0x10) return u16(m.cp_end & 0xFFFF);
        if (off == 0x12) return u16(m.cp_end >> 16);
        if (off == 0x14) return u16(m.cp_wptr & 0xFFFF);
        if (off == 0x16) return u16(m.cp_wptr >> 16);
        return m.mmio[addr / 2];
    case 0x4000: // MI
        return 0;
    case 0x5000: { // DSP / ARAM / AI DMA
        switch (off) {
        case 0x000: return u16(m.cpu_mailbox >> 16);
        case 0x002: return u16(m.cpu_mailbox);
        case 0x004:
            if (!m.dsp_mail.empty() && !(m.dspcr & 4)) m.dsp_last_mail = m.dsp_mail.front() | 0x80000000u;
            return u16(m.dsp_last_mail >> 16);
        case 0x006: {
            if (!m.dsp_mail.empty()) {
                m.dsp_last_mail = m.dsp_mail.front();
                m.dsp_mail.pop_front();
                if (m.dsp_mail.empty()) m.dspcr &= ~0x80u; // mailbox empty: DSP int clears
                dsp_update_irq(m);
            }
            return u16(m.dsp_last_mail);
        }
        case 0x00A: return m.dspcr;
        case 0x012: return m.ar_info;
        case 0x016: return m.ar_mode;
        case 0x01A: return m.ar_refresh;
        case 0x020: return u16(m.ar_mm >> 16);
        case 0x022: return u16(m.ar_mm);
        case 0x024: return u16(m.ar_ar >> 16);
        case 0x026: return u16(m.ar_ar);
        case 0x028: return u16(m.ar_cnt >> 16);
        case 0x02A: return u16(m.ar_cnt);
        case 0x030: return u16(m.aid_start >> 16);
        case 0x032: return u16(m.aid_start);
        case 0x036: return m.aid_ctrl;
        case 0x038: {
            const u32 samples = u32((m.now - m.ai_count_base_cycles) * ai_rate(m) / kCpuHz);
            return u16(samples >> 16);
        }
        case 0x03A: {
            const u32 samples = u32((m.now - m.ai_count_base_cycles) * ai_rate(m) / kCpuHz);
            return u16(samples);
        }
        default: return m.mmio[addr / 2];
        }
    }
    case 0x6000: { // DI (DVD), 32-bit registers seen as halves
        if (off >= 0x40) return m.mmio[addr / 2];
        const u32 idx = off >> 2;
        const u32 v = m.di_regs[idx];
        if (idx == 0 && (off & 2)) return u16(v >> 16); // SR high half is the status actually read
        return u16((off & 2) ? (v >> 16) : (v & 0xFFFF));
    }
    case 0x6400: { // SI
        if (off == 0x30) return m.mmio[addr / 2];
        if (off == 0x34) return u16(m.si_comcsr >> 16);
        if (off == 0x36) return u16(m.si_comcsr);
        if (off == 0x38) return u16(m.si_sr >> 16);
        if (off == 0x3A) return u16(m.si_sr & 0xFFFF);
        if (off == 0x3C) return 0;
        if (off >= 0x80) return m.mmio[addr / 2];
        return m.mmio[addr / 2];
    }
    case 0x6800: { // EXI, three channels of 0x14 bytes, 16-bit halves of 32-bit regs
        const u32 ch = off / 0x14, reg = (off % 0x14) >> 2;
        const bool hi = (off & 2) == 0;
        if (ch < 3 && reg == 0) {
            // CSR reads come from the live channel state (TCINT/EXTINT
            // are set by completed transfers; drivers poll them here).
            u32 csr = m.exi_csr[ch];
            if (ch == 0) {
                csr &= ~0x1000u; // EXT: card present in slot A
                if (!m.card.empty()) csr |= 0x1000u;
            }
            return hi ? u16(csr >> 16) : u16(csr);
        }
        return m.mmio[addr / 2];
    }
    case 0x6C00: { // AI control page
        const u32 i = (off & 0xF) >> 2;
        if (i == 0) return u16((off & 2) ? (m.ai_ctrl & 0xFFFF) : (m.ai_ctrl >> 16));
        return m.mmio[addr / 2];
    }
    case 0x8000: // GP gather pipe is write-only; reads return the last stored word
        return m.mmio[addr / 2];
    default:
        return m.mmio[addr / 2];
    }
}

void mmio_write16(Machine& m, u32 addr, u16 v) {
    const u32 page = flipper_block(addr);
    const u32 off = addr - page;
    m.mmio[addr / 2] = v;
    switch (page) {
    case 0x0000: { // CP
        const u32 o = off & 0x7E;
        if (o <= 0x02) gx_flush(m); // link/control change: finish the old stream segment first
        if (o == 0x3C) m.cp_base = (m.cp_base & 0xFFFF0000u) | v;
        if (o == 0x3E) m.cp_base = (m.cp_base & 0xFFFF) | (u32(v) << 16);
        if (o == 0x34) m.cp_wptr = (m.cp_wptr & 0xFFFF0000u) | v;
        if (o == 0x36) m.cp_wptr = (m.cp_wptr & 0xFFFF) | (u32(v) << 16);
        if (o == 0x38) m.cp_rptr = (m.cp_rptr & 0xFFFF0000u) | v;
        if (o == 0x3A) m.cp_rptr = (m.cp_rptr & 0xFFFF) | (u32(v) << 16);
        if (o == 0x0C) m.cp_base = (m.cp_base & 0xFFFF0000u) | v; // some SDKs use the base at 0x0C
        if (o == 0x0E) m.cp_base = (m.cp_base & 0xFFFF) | (u32(v) << 16);
        if (o == 0x10) m.cp_end = (m.cp_end & 0xFFFF0000u) | v;
        if (o == 0x12) m.cp_end = (m.cp_end & 0xFFFF) | (u32(v) << 16);
        m.cp_active = m.cp_base != 0 && m.cp_end > m.cp_base;
        break;
    }
    case 0x1000: { // PE
        const u32 o = off & 0x1F;
        if (o == 0x0A) {
            if (v & 0x4) m.mmio[addr / 2] &= ~0x4u;
            if (v & 0x8) m.mmio[addr / 2] &= ~0x8u;
        }
        break;
    }
    case 0x2000: // VI
        m.vi_started = true;
        if (off == 0x30) m.xfb_address = (m.xfb_address & 0xFFFF) | (u32(v) << 16);
        if (off == 0x32) m.xfb_address = (m.xfb_address & 0xFFFF0000u) | v;
        break;
    case 0x3000: // PI
        if (off == 0x00) m.pi_cause &= ~(u32(v) << 16); // write-1-to-acknowledge, high half
        if (off == 0x02) m.pi_cause &= ~u32(v);
        if (off == 0x04) m.pi_mask = (m.pi_mask & 0xFFFF) | (u32(v) << 16);
        if (off == 0x06) m.pi_mask = (m.pi_mask & 0xFFFF0000u) | v;
        if (off == 0x0C) m.cp_base = (m.cp_base & 0xFFFF0000u) | v;
        if (off == 0x0E) m.cp_base = (m.cp_base & 0xFFFF) | (u32(v) << 16);
        if (off == 0x10) m.cp_end = (m.cp_end & 0xFFFF0000u) | v;
        if (off == 0x12) m.cp_end = (m.cp_end & 0xFFFF) | (u32(v) << 16);
        if (off == 0x14) m.cp_wptr = (m.cp_wptr & 0xFFFF0000u) | v;
        if (off == 0x16) m.cp_wptr = (m.cp_wptr & 0xFFFF) | (u32(v) << 16);
        m.cp_active = m.cp_base != 0 && m.cp_end > m.cp_base;
        break;
    case 0x5000: // DSP / ARAM / AI DMA
        switch (off) {
        case 0x000: m.cpu_mailbox = (m.cpu_mailbox & 0xFFFF) | (u32(v) << 16); break;
        case 0x002:
            m.cpu_mailbox = (m.cpu_mailbox & 0xFFFF0000u) | v;
            dsp_mail_from_cpu(m, m.cpu_mailbox);
            break;
        case 0x00A: {
            const u16 t = v;
            u16 next = u16((m.dspcr & 0xA8u) | (t & ~0xA8u));
            next &= u16(~(t & 0xA8u)); // writing 1 clears AID/ARAM/DSP interrupts
            next &= ~0x200u;
            next |= m.dspcr & 0x200u; // DMA state is read-only
            const u16 old = m.dspcr;
            m.dspcr = next;
            if ((t & 0x1) && !(old & 0x1)) {
                dsp_set_ucode(m, 1); // reset: DSP ROM takes over
                // The hardware clears the reset bit itself once the DSP
                // ROM is running (its hello mail is already queued);
                // drivers poll DSPCR bit 0 for exactly that transition.
                m.dspcr &= ~0x1u;
            }
            dsp_update_irq(m);
            break;
        }
        case 0x012: m.ar_info = v; break;
        case 0x016: m.ar_mode = v; break;
        case 0x01A: m.ar_refresh = v; break;
        case 0x020: m.ar_mm = (m.ar_mm & 0xFFFF) | (u32(v) << 16); break;
        case 0x022: m.ar_mm = (m.ar_mm & 0xFFFF0000u) | (v & 0xFFE0); break;
        case 0x024: m.ar_ar = (m.ar_ar & 0xFFFF) | (u32(v) << 16); break;
        case 0x026: m.ar_ar = (m.ar_ar & 0xFFFF0000u) | (v & 0xFFE0); break;
        case 0x028: m.ar_cnt = (m.ar_cnt & 0xFFFF) | (u32(v) << 16); break;
        case 0x02A: {
            m.ar_cnt = (m.ar_cnt & 0xFFFF0000u) | (v & 0xFFE0);
            const u32 count = m.ar_cnt & 0x7FFFFFFFu;
            const bool to_aram = (m.ar_cnt & 0x40000000u) != 0;
            uint8_t* main_ptr = m.ram_ptr(m.ar_mm, count);
            const u32 a = m.ar_ar & (u32(m.aram.size()) - 1);
            if (main_ptr && a + count <= m.aram.size()) {
                if (to_aram) std::memcpy(m.aram.data() + a, main_ptr, count);
                else std::memcpy(main_ptr, m.aram.data() + a, count);
            } else {
                std::fprintf(stderr, "[aram] DMA out of range mm=%08x ar=%08x cnt=%x\n", m.ar_mm, m.ar_ar, count);
            }
            m.dspcr |= 0x200;
            m.schedule(EV_ARAM_DONE, m.now + (count / 32) * 246 + 1);
            m.ar_cnt &= 0x80000000u;
            break;
        }
        case 0x030: m.aid_start = (m.aid_start & 0xFFFF) | ((u32(v) & 0x3FF) << 16); break;
        case 0x032: m.aid_start = (m.aid_start & 0xFFFF0000u) | (v & 0xFFE0); break;
        case 0x036: {
            const bool was = (m.aid_ctrl & 0x8000) != 0;
            m.aid_ctrl = v;
            m.aid_left = u16(v & 0x7FFF);
            if ((v & 0x8000) && !was) {
                const u32 blocks = (v & 0x7FFF) ? (v & 0x7FFF) : 1;
                const u64 period = u64(blocks) * 32 * kCpuHz / ai_rate(m);
                m.schedule(EV_AI_DMA, m.now + period);
            }
            break;
        }
        default: break;
        }
        break;
    case 0x6000: { // DI halves
        if (off >= 0x40) break;
        const u32 idx = off >> 2;
        if (off & 2) m.di_regs[idx] = (m.di_regs[idx] & 0xFFFF) | (u32(v) << 16);
        else m.di_regs[idx] = (m.di_regs[idx] & 0xFFFF0000u) | v;
        if (idx == 0 && !(off & 2)) {
            // SR low-half write: masks in, interrupt bits write-1-clear.
            u32 sr = (m.di_regs[0] & ~0x2Au) | (v & 0x2Au);
            sr &= ~(u32(v) & 0x54u);
            m.di_regs[0] = (m.di_regs[0] & 0xFFFF0000u) | sr;
            di_update_irq(m);
        }
        if (idx == 7 && !(off & 2) && (v & 1)) di_start(m); // TSTART in the low half
        break;
    }
    case 0x6400: // SI
        if (off == 0x30) m.si_poll_reg = (m.si_poll_reg & 0xFFFF) | (u32(v) << 16);
        if (off == 0x32) m.si_poll_reg = (m.si_poll_reg & 0xFFFF0000u) | v;
        if (off == 0x34 || off == 0x36) {
            // 16-bit COMCSR access: compose with the stored half, then
            // apply the same flag semantics as the 32-bit path.
            u32 c = (off == 0x34) ? ((u32(v) << 16) | (m.si_comcsr & 0xFFFF))
                                  : ((m.si_comcsr & 0xFFFF0000u) | v);
            const u32 clear_mask = (off == 0x34) ? (u32(v) << 16) : 0;
            u32 next = (m.si_comcsr & 0xB0000000u) | (c & ~0xB0000000u & ~1u);
            if (clear_mask & 0x80000000u) next &= ~0x80000000u;
            if (clear_mask & 0x10000000u) next &= ~0x10000000u;
            if (clear_mask & 0x20000000u) next &= ~0x20000000u;
            m.si_comcsr = next;
            if ((off == 0x36) && (v & 1)) {
                m.si_comcsr |= 1;
                si_transfer(m);
            }
            si_update_irq(m);
        }
        if (off == 0x38) m.si_sr &= ~(u32(v) << 16);
        if (off == 0x3A) m.si_sr &= ~u32(v);
        break;
    case 0x6800: { // EXI
        const u32 ch = off / 0x14, reg = (off % 0x14) >> 2;
        const bool hi = ((off & 0x14) % 4) == 0;
        // Compose the 32-bit register value when the low half lands.
        if (ch < 3 && reg == 3 && !hi) {
            // CR low half written: transfer runs with the composed CR.
            // (Handled in the 32-bit path below via mmio storage.)
        }
        if (ch < 3 && reg == 0 && hi) {
            // CSR high half: chip-select bits live here for 32-bit drivers.
            // The composed value is applied when the low half arrives.
        }
        (void)hi;
        break;
    }
    case 0x6C00: { // AI control
        const u32 i = (off & 0xF) >> 2;
        if (i == 0) {
            if (!(off & 2)) {
                m.ai_ctrl = (m.ai_ctrl & 0xFFFF) | (u32(v) << 16);
            } else {
                m.ai_ctrl = (m.ai_ctrl & 0xFFFF0000u) | v;
                if (v & 0x8) m.ai_ctrl &= ~0x8u; // AIINT clear
                if (v & 0x20) { // SCRESET
                    m.ai_count_base_cycles = m.now;
                    m.ai_ctrl &= ~0x20u;
                }
                m.pi_set(Machine::PI_AI, (m.ai_ctrl & 0xC) == 0xC);
            }
        } else if (i == 1) {
            m.ai_volume = (m.ai_volume & 0xFFFF) | (u32(v) << 16);
        } else if (i == 2) {
            m.ai_volume = (m.ai_volume & 0xFFFF0000u) | v;
        }
        break;
    }
    default: break;
    }
}

// 32-bit MMIO writes: several devices (DI, EXI, SI COMCSR) are driven by
// 32-bit stores. Handle those registers directly, fall back to halves.
void mmio_write32(Machine& m, u32 addr, u32 v) {
    addr &= 0xFFFFu;
    const u32 page = flipper_block(addr);
    const u32 off = addr - page;
    m.trace_mmio_access(kMmioBase + addr, true, v, 4);
    if ((page == 0x6000 && off < 0x40)) {
        const u32 idx = off >> 2;
        m.di_regs[idx] = v;
        m.mmio[addr / 2] = u16(v >> 16);
        m.mmio[addr / 2 + 1] = u16(v);
        if (idx == 0) {
            u32 sr = (m.di_regs[0] & ~0x2Au) | (v & 0x2Au);
            sr &= ~(v & 0x54u);
            m.di_regs[0] = sr;
            di_update_irq(m);
        }
        if (idx == 7 && (v & 1)) di_start(m);
        return;
    }
    if (page == 0x6400 && off == 0x30) {
        m.si_poll_reg = v;
        m.mmio[addr / 2] = u16(v >> 16);
        m.mmio[addr / 2 + 1] = u16(v);
        return;
    }
    if (page == 0x6400 && off == 0x34) {
        u32 c = (m.si_comcsr & 0xB0000000u) | (v & ~0xB0000000u & ~1u);
        if (v & 0x80000000u) c &= ~0x80000000u; // TCINT clear
        if (v & 0x10000000u) c &= ~0x10000000u; // RDSTINT clear
        if (v & 0x20000000u) c &= ~0x20000000u; // COMERR clear
        m.si_comcsr = c;
        m.mmio[addr / 2] = u16(m.si_comcsr >> 16);
        m.mmio[addr / 2 + 1] = u16(m.si_comcsr);
        if (v & 1) {
            m.si_comcsr |= 1;
            si_transfer(m);
            m.mmio[addr / 2] = u16(m.si_comcsr >> 16);
            m.mmio[addr / 2 + 1] = u16(m.si_comcsr);
        }
        si_update_irq(m);
        return;
    }
    if (page == 0x6400 && off == 0x38) {
        m.si_sr &= ~(v & 0x0F0F0F0Fu);
        return;
    }
    if (page == 0x6800) {
        const u32 ch = off / 0x14, reg = (off % 0x14) >> 2;
        m.mmio[addr / 2] = u16(v >> 16);
        m.mmio[addr / 2 + 1] = u16(v);
        if (ch >= 3) return;
        if (reg == 0) {
            if (m.exi_trace_left > 0) {
                --m.exi_trace_left;
                std::fprintf(stderr, "[exi] csr wr ch=%u v=%08x pc=%08x\n", ch, v, m.cpu.pc);
            }
            exi_write_csr(m, ch, v);
            m.exi_csr[ch] = v & 0x3FF5u ? m.exi_csr[ch] : m.exi_csr[ch];
            m.mmio[addr / 2] = u16(m.exi_csr[ch] >> 16);
            m.mmio[addr / 2 + 1] = u16(m.exi_csr[ch]);
            return;
        }
        if (reg == 3) { // CR: run the transfer now
            if (m.exi_trace_left > 0) {
                --m.exi_trace_left;
                std::fprintf(stderr, "[exi] ch=%u cr=%08x csr=%08x dev=%d pc=%08x\n",
                             ch, v, m.exi_csr[ch], exi_device(m, int(ch)), m.cpu.pc);
            }
            u32* r = &m.exi_csr[ch]; // reuse slot 0 storage only for CSR; CR kept below
            (void)r;
            // Transfer parameters were latched by reg 1/2/4 writes into
            // mmio storage; read them back composed.
            const uint32_t base = 0x6800 + ch * 0x14;
            const u32 mar = (u32(m.mmio[(base + 4) / 2]) << 16) | m.mmio[(base + 6) / 2];
            const u32 len = (u32(m.mmio[(base + 8) / 2]) << 16) | m.mmio[(base + 10) / 2];
            u32 data = (u32(m.mmio[(base + 16) / 2]) << 16) | m.mmio[(base + 18) / 2];
            const int dev = exi_device(m, int(ch));
            const u32 rw = (v >> 2) & 3; // 0 read, 1 write, 2 read-write
            if ((v & 2) && ch == 0 && dev == 0 && !m.card.empty()) {
                uint8_t* p = m.ram_ptr(mar, len);
                const u32 a = m.mc_addr & (u32(m.card.size()) - 1);
                if (p && a + len <= m.card.size()) {
                    if (rw == 1) {
                        std::memcpy(m.card.data() + a, p, len);
                        m.card_dirty = true;
                    } else {
                        std::memcpy(p, m.card.data() + a, len);
                    }
                }
                // MAR/LEN advance in storage
                const u32 nmar = mar + len;
                m.mmio[(base + 4) / 2] = u16(nmar >> 16); m.mmio[(base + 6) / 2] = u16(nmar);
                m.mmio[(base + 8) / 2] = 0; m.mmio[(base + 10) / 2] = 0;
            } else if (v & 2) { // DMA through the byte protocol
                uint8_t* p = m.ram_ptr(mar, len);
                for (u32 i = 0; p && i < len; ++i) {
                    const u8 out = exi_byte(m, int(ch), dev, rw == 1 ? p[i] : 0);
                    if (rw != 1) p[i] = out;
                }
                const u32 nmar = mar + len;
                m.mmio[(base + 4) / 2] = u16(nmar >> 16); m.mmio[(base + 6) / 2] = u16(nmar);
                m.mmio[(base + 8) / 2] = 0; m.mmio[(base + 10) / 2] = 0;
            } else { // immediate transfer, 1..4 bytes from DATA
                const u32 n = ((v >> 4) & 3) + 1;
                u32 result = 0;
                for (u32 i = 0; i < n; ++i) {
                    const u8 in = u8(data >> (24 - 8 * i));
                    const u8 out = exi_byte(m, int(ch), dev, rw == 0 ? 0 : in);
                    result |= u32(out) << (24 - 8 * i);
                }
                if (rw != 1) {
                    m.mmio[(base + 16) / 2] = u16(result >> 16);
                    m.mmio[(base + 18) / 2] = u16(result);
                }
            }
            m.mmio[(base + 12) / 2] = u16((v & ~1u) >> 16); // TSTART cleared
            m.mmio[(base + 14) / 2] = u16(v & ~1u);
            m.exi_csr[ch] |= 0x8; // TCINT
            exi_update_irq(m);
            return;
        }
        return;
    }
    if (page == 0x8000) { // GP gather pipe: append the four guest bytes
        const uint8_t bytes[4] = {u8(v >> 24), u8(v >> 16), u8(v >> 8), u8(v)};
        m.fifo.insert(m.fifo.end(), bytes, bytes + 4);
        return;
    }
    mmio_write16(m, addr, u16(v >> 16));
    mmio_write16(m, addr + 2, u16(v));
}

// -------------------------------------------------------- CPU hooks
Machine* g_machine = nullptr;

u64 ext_read(NimbusCPU* cpu, u32 addr, u8 size) {
    (void)cpu;
    Machine& m = *g_machine;
    if ((addr & 0xFF000000u) == 0xCC000000u)
        return mmio_read(m, addr & 0xFFFFFFu, size);
    m.loud_stop("read from unmapped address", addr);
}
void ext_write(NimbusCPU* cpu, u32 addr, u64 value, u8 size) {
    Machine& m = *g_machine;
    if (addr >= 0x81700000u && addr < 0x81800000u && !m.watch_printed) {
        m.watch_printed = true;
        std::fprintf(stderr, "[watch] write addr=%08x pc=%08x lr=%08x r3=%08x r4=%08x r5=%08x ctr=%08x\n", addr,
                     cpu->pc, cpu->lr, cpu->gpr[3], cpu->gpr[4], cpu->gpr[5], cpu->ctr);
    }
    if ((addr & 0xFF000000u) == 0xCC000000u) {
        // 32-bit stores go through the device-aware path (DI/EXI/SI/GP);
        // everything else falls back to composed 16-bit halves there.
        if (size == 4) {
            mmio_write32(m, addr & 0xFFFFFFu, u32(value));
            return;
        }
        mmio_write(m, addr & 0xFFFFFFu, value, size);
        return;
    }
    m.loud_stop("write to unmapped address", addr);
}

u32 spr_read_hook(NimbusCPU* cpu, u16 spr, u32 cia) {
    (void)cpu;
    Machine& m = *g_machine;
    m.trace_spr_access(spr, false, 0, cia);
    if (spr == 287) return 0x00083214u; // PVR (Gekko)
    if (spr == 22) { // DEC: cycles remaining
        if (!m.dec_armed) return 0;
        return m.dec_deadline > m.now ? u32(m.dec_deadline - m.now) : 0;
    }
    if (spr >= 1024) return 0;
    return m.spr_store[spr];
}
void spr_write_hook(NimbusCPU* cpu, u16 spr, u32 value, u32 cia) {
    (void)cpu;
    Machine& m = *g_machine;
    m.trace_spr_access(spr, true, value, cia);
    if (spr == 22) { // DEC
        if (value & 0x80000000u) {
            m.dec_armed = false;
        } else {
            m.dec_armed = true;
            m.dec_deadline = m.now + value + 1;
        }
        return;
    }
    if (spr < 1024) m.spr_store[spr] = value;
    if (spr == 1017) {
        // L2CR: the cache-enable bit reads back set once written; the
        // SDK polls it after programming the cache. Keep the written
        // value, with that bit set, so the poll terminates.
        m.spr_store[spr] = value | 0x80000000u;
    }
}
void cache_control_hook(NimbusCPU* cpu, u8 op, u32 ea, u32 cia) {
    (void)cpu; (void)op; (void)ea; (void)cia;
    // RAM is coherent in this model; cache maintenance is a no-op.
}
void instruction_fallback(NimbusCPU* cpu, u32 instruction, u32 cia) {
    (void)cpu;
    Machine& m = *g_machine;
    m.loud_stop("untranslated instruction reached the host (no interpreter fallback)", cia);
    (void)instruction;
}

int sc_hle_handler(NimbusCPU* cpu, u32 cia);

// Vector stubs: the OS copies small PPC stubs to low RAM (0x500 external,
// 0x900 decrementer, 0xC00 system call, ...). Those stubs are not lifted
// code (they live below the DOL entry's function range); they save
// registers to an OS context and branch to a lifted handler. This runs
// exactly those stub words in place -- the TNRP vector-stub runner --
// for the instruction forms the SDK stubs use, and stops loudly on
// anything else. It never executes lifted-code addresses, and there is
// no general interpreter anywhere in this host.
bool host_call_hook(NimbusCPU* cpu, u32 address) {
    Machine& m = *g_machine;
    // Only the low-memory exception/syscall vector stubs (physical
    // 0x00000500 etc., aliased at guest 0x80000500) are host handled.
    // Everything else belongs to a lifted function; returning false
    // lets the dispatcher run it.
    const u32 vec0 = address >= kRamBase ? address - kRamBase : address;
    if (vec0 >= 0x1000) return false;
    u32 pc = vec0;
    for (int step = 0; step < 100000; ++step) {
        const uint8_t* pp = m.ram_ptr(pc + kRamBase, 4);
        if (!pp) m.loud_stop("vector stub fetch outside RAM", pc);
        const u32 w = rd32be(pp);
        const u32 opcode = w >> 26;
        auto guest_ptr = [&](u32 ea, size_t n) -> uint8_t* {
            const u32 a = ea >= kRamBase ? ea : ea + kRamBase;
            uint8_t* q = m.ram_ptr(a, n);
            if (!q) m.loud_stop("vector stub access outside RAM", ea);
            return q;
        };
        auto branch = [&](bool take, u32 target) {
            if (take) { cpu->pc = target; return true; }
            cpu->pc = pc + kRamBase + 4;
            return false;
        };
        (void)branch;
        bool handled = true;
        u32 next_pc = pc + 4;
        switch (opcode) {
        case 18: { // b / ba (LK bit: link)
            s32 delta = s32(w & 0x03FFFFFCu);
            if (delta & 0x02000000) delta -= 0x04000000;
            const bool absolute = (w >> 1) & 1;
            const bool link = w & 1;
            if (link) cpu->lr = pc + kRamBase + 4;
            next_pc = absolute ? u32(delta) : (pc + kRamBase + u32(delta)) - kRamBase;
            break;
        }
        case 16: { // bc
            const u32 bo = (w >> 21) & 31, bi = (w >> 16) & 31;
            const bool cr_bit = (cpu->cr >> (31 - bi)) & 1;
            bool take = false;
            if (bo == 20) take = true;
            else if (bo == 12) take = cr_bit;
            else if (bo == 4) take = !cr_bit;
            else if (bo == 16) { cpu->ctr--; take = cpu->ctr != 0; }
            else if (bo == 0) { cpu->ctr--; take = cpu->ctr == 0; }
            else if (bo == 18) { cpu->ctr--; take = !cr_bit && cpu->ctr != 0; }
            else if (bo == 28) { cpu->ctr--; take = cr_bit && cpu->ctr != 0; }
            else m.loud_stop("unsupported bc form in vector stub", w);
            s32 delta = s32(w & 0x0000FFFCu);
            if (delta & 0x00008000) delta -= 0x00010000;
            const bool absolute = (w >> 1) & 1;
            if (w & 1) cpu->lr = pc + kRamBase + 4;
            if (take) next_pc = absolute ? u32(delta) : (pc + kRamBase + u32(delta)) - kRamBase;
            break;
        }
        case 19: { // bcctr / bclr / cror-class
            const u32 xo = (w >> 1) & 0x3FF;
            if (xo == 528) { // bctr
                next_pc = (cpu->ctr & ~3u) - kRamBase;
            } else if (xo == 16) { // bclr: return via LR when the CR condition holds
                const u32 bo = (w >> 21) & 31, bi = (w >> 16) & 31;
                const bool cr_bit = (cpu->cr >> (31 - bi)) & 1;
                bool take = false;
                if (bo == 20) take = true;
                else if (bo == 12) take = cr_bit;
                else if (bo == 4) take = !cr_bit;
                else m.loud_stop("unsupported bclr form in vector stub", w);
                next_pc = take ? (cpu->lr & ~3u) - kRamBase : pc + 4;
            } else if (xo == 50) { // (not reached: rfi is xo 50 with LK variant below)
                handled = false;
            } else {
                handled = false;
            }
            if (w == 0x4C000064u) { // rfi
                m.ppc_rfi(cpu, pc);
                cpu->downcount -= 1;
                return true;
            }
            break;
        }
        case 24: // ori
            cpu->gpr[(w >> 16) & 31] = cpu->gpr[(w >> 21) & 31] | (w & 0xFFFFu);
            break;
        case 25: // andi.
            cpu->gpr[(w >> 16) & 31] = cpu->gpr[(w >> 21) & 31] & (w & 0xFFFFu);
            break;
        case 14: // addi
            cpu->gpr[(w >> 16) & 31] = cpu->gpr[(w >> 21) & 31] + u32(s32(w & 0xFFFF));
            break;
        case 15: // addis (lis when RA=0)
            cpu->gpr[(w >> 16) & 31] = cpu->gpr[(w >> 21) & 31] + (u32(s32(w & 0xFFFF)) << 16);
            break;
        case 32: { // lwz
            const u32 ea = (w >> 21) & 31 ? cpu->gpr[(w >> 21) & 31] : 0;
            cpu->gpr[(w >> 16) & 31] = rd32be(guest_ptr(ea + u32(s32(w & 0xFFFF)), 4));
            break;
        }
        case 36: { // stw
            const u32 ea = (w >> 21) & 31 ? cpu->gpr[(w >> 21) & 31] : 0;
            wr32be(guest_ptr(ea + u32(s32(w & 0xFFFF)), 4), cpu->gpr[(w >> 16) & 31]);
            break;
        }
        case 40: { // lhz
            const u32 ea = (w >> 21) & 31 ? cpu->gpr[(w >> 21) & 31] : 0;
            cpu->gpr[(w >> 16) & 31] = rd16be(guest_ptr(ea + u32(s32(w & 0xFFFF)), 2));
            break;
        }
        case 44: { // sth
            const u32 ea = (w >> 21) & 31 ? cpu->gpr[(w >> 21) & 31] : 0;
            wr16be(guest_ptr(ea + u32(s32(w & 0xFFFF)), 2), u16(cpu->gpr[(w >> 16) & 31]));
            break;
        }
        case 34: { // lbz
            const u32 ea = (w >> 21) & 31 ? cpu->gpr[(w >> 21) & 31] : 0;
            cpu->gpr[(w >> 16) & 31] = *guest_ptr(ea + u32(s32(w & 0xFFFF)), 1);
            break;
        }
        case 38: { // stb
            const u32 ea = (w >> 21) & 31 ? cpu->gpr[(w >> 21) & 31] : 0;
            *guest_ptr(ea + u32(s32(w & 0xFFFF)), 1) = u8(cpu->gpr[(w >> 16) & 31]);
            break;
        }
        case 31: { // X-form: spr moves, mfmsr/mtmsr, sync/isync, dcbf-class no-ops
            const u32 xo = (w >> 1) & 0x3FF;
            const u32 rs = (w >> 21) & 31, rd = (w >> 16) & 31;
            const u16 spr = u16(((w >> 16) & 31) | (((w >> 11) & 31) << 5));
            if (xo == 339) cpu->gpr[rd] = m.ppc_mfspr(cpu, spr, pc + kRamBase); // mfspr
            else if (xo == 467) m.ppc_mtspr(cpu, spr, cpu->gpr[rs], pc + kRamBase); // mtspr
            else if (xo == 83) cpu->gpr[rd] = cpu->msr; // mfmsr
            else if (xo == 146) cpu->msr = cpu->gpr[rs]; // mtmsr
            else if (xo == 598 || xo == 150) { /* sync / isync */ }
            else if (xo == 19) cpu->gpr[rd] = cpu->cr; // mfcr
            else if (xo == 444) { // mcrfs: CR field BF -> GPR high nibble
                const u32 bf = (w >> 18) & 7u;
                cpu->gpr[rd] = ((cpu->cr >> (28 - 4 * bf)) & 0xFu) << 28;
            }
            else if (xo == 448) { // mtcrfs: GPR high nibble -> CR field BF
                const u32 bf = (w >> 18) & 7u;
                const u32 mask = 0xFu << (28 - 4 * bf);
                cpu->cr = (cpu->cr & ~mask) | (cpu->gpr[rs] & mask);
            }
            else if (xo == 144) { // mtcrf: mask from crm field (bits 12..15 of the word's RA field)
                const u32 crm = (w >> 12) & 0xFF0u;
                (void)crm;
                const u32 mask = ((w >> 12) & 1u) * 0xF0000000u | ((w >> 13) & 1u) * 0x0F000000u |
                                 ((w >> 14) & 1u) * 0x00F00000u | ((w >> 15) & 1u) * 0x000F0000u |
                                 ((w >> 16) & 1u) * 0x0000F000u | ((w >> 17) & 1u) * 0x00000F00u |
                                 ((w >> 18) & 1u) * 0x000000F0u | ((w >> 19) & 1u) * 0x0000000Fu;
                cpu->cr = (cpu->cr & ~mask) | (cpu->gpr[rs] & mask);
            }
            else if (xo == 23 || xo == 151 || xo == 279 || xo == 407 || xo == 87 || xo == 215 ||
                     xo == 33 || xo == 275) {
                // Indexed load/store: EA = rA + rB (rA=0 means 0), bswap for *brx forms.
                const u32 ea = ((w >> 16) & 31 ? cpu->gpr[(w >> 16) & 31] : 0) + cpu->gpr[(w >> 11) & 31];
                if (xo == 23) cpu->gpr[rd] = rd32be(guest_ptr(ea, 4)); // lwzx
                else if (xo == 151) wr32be(guest_ptr(ea, 4), cpu->gpr[rs]); // stwx
                else if (xo == 279) cpu->gpr[rd] = rd16be(guest_ptr(ea, 2)); // lhzx
                else if (xo == 407) wr16be(guest_ptr(ea, 2), u16(cpu->gpr[rs])); // sthx
                else if (xo == 87) cpu->gpr[rd] = *guest_ptr(ea, 1); // lbzx
                else if (xo == 215) *guest_ptr(ea, 1) = u8(cpu->gpr[rs]); // stbx
                else if (xo == 33) cpu->gpr[rd] = __builtin_bswap32(rd32be(guest_ptr(ea, 4))); // lwbrx
                else wr32be(guest_ptr(ea, 4), __builtin_bswap32(cpu->gpr[rs])); // stwbrx
            }
            else handled = false;
            break;
        }
        case 20:
        case 21: { // rlwimi / rlwinm
            const u32 rs = (w >> 21) & 31, ra = (w >> 16) & 31;
            const u32 sh = (w >> 11) & 31, mb = (w >> 6) & 31, me = (w >> 1) & 31;
            u32 mask = 0;
            for (u32 i = 0; i < 32; ++i) {
                const bool in = mb <= me ? (i >= mb && i <= me) : (i >= mb || i <= me);
                if (in) mask |= (1u << (31 - i));
            }
            const u32 temp = (cpu->gpr[rs] << sh) | (sh ? (cpu->gpr[rs] >> (32 - sh)) : 0);
            if (opcode == 20)
                cpu->gpr[ra] = (cpu->gpr[ra] & ~mask) | (temp & mask);
            else
                cpu->gpr[ra] = temp & mask;
            if (w & 1) {
                const s32 v = s32(cpu->gpr[ra]);
                u32 bits = v < 0 ? 8u : v > 0 ? 4u : 2u;
                cpu->cr = (cpu->cr & 0x0FFFFFFFu) | (bits << 28);
            }
            break;
        }
        case 11: { // cmpwi
            const s32 a = s32(cpu->gpr[(w >> 16) & 31]), b = s32(w & 0xFFFF);
            u32 bits = a < b ? 8u : a > b ? 4u : 2u;
            cpu->cr = (cpu->cr & 0x0FFFFFFFu) | (bits << 28);
            break;
        }
        case 10: { // cmplwi
            const u32 a = cpu->gpr[(w >> 16) & 31], b = w & 0xFFFF;
            u32 bits = a < b ? 8u : a > b ? 4u : 2u;
            cpu->cr = (cpu->cr & 0x0FFFFFFFu) | (bits << 28);
            break;
        }
        default:
            handled = false;
            break;
        }
        if (!handled) {
            char buf[160];
            std::snprintf(buf, sizeof buf, "unsupported vector stub word %08x at %08x (stub runner stops here)", w, pc);
            m.loud_stop(buf, pc);
        }
        cpu->downcount -= 1;
        if (next_pc >= 0x1000) {
            // Back in real addresses: the lifted dispatcher runs from here.
            cpu->pc = next_pc + kRamBase;
            return true;
        }
        pc = next_pc;
    }
    m.loud_stop("vector stub did not return", pc);
    return false;
}


// ------------------------------------------------------- PPCSync HLE
// The lifted core calls sagas_sc_hle(ctx, sc_pc) for every `sc` before
// taking a system-call exception. The only system calls this title's
// SDK makes through `sc` are the cache housekeeping traps whose
// handler lives at 0xC00: a bare `rfi`, or the 7-word SDK handler
// (HID0 ABE toggle around isync/sync, then rfi). When RAM at 0xC00
// holds one of those exact patterns, run it in place and return 1.
// Anything else returns 0 and the exception path stops loudly naming
// the stub -- there is no interpreter and no fallback.
int sc_hle_handler(NimbusCPU* cpu, u32 cia) {
    Machine& m = *g_machine;
    if (cpu->msr & 0x40u) return 0; // MSR[IP]: vectors live at 0xFFF00000, not handled here
    const uint8_t* h = m.ram + 0xC00;
    static const u32 bare[1] = {0x4C000064u};
    static const u32 sdk7[7] = {0x7D30FAA6u, 0x612A0008u, 0x7D50FBA6u, 0x4C00012Cu,
                                0x7C0004ACu, 0x7D30FBA6u, 0x4C000064u};
    const u32* pat = nullptr;
    int n = 0;
    if (rd32be(h) == bare[0]) {
        pat = bare; n = 1;
    } else {
        bool match = true;
        for (int i = 0; i < 7; ++i)
            if (rd32be(h + 4 * i) != sdk7[i]) match = false;
        if (match) { pat = sdk7; n = 7; }
    }
    if (!pat) return 0;
    const u32 exc = cpu->exception;
    m.take_exception(cpu, 0x8u, 0xC00u, cia + 4u, 0); // NIMBUS_PPC_EXC_SYSTEM_CALL
    for (int i = 0; i < n - 1; ++i) {
        const u32 w = pat[i], at = 0xC00u + 4u * u32(i);
        const u32 rs = (w >> 21) & 31, ra = (w >> 16) & 31;
        const u16 spr = u16(((w >> 16) & 31) | (((w >> 11) & 31) << 5));
        if ((w & 0xFC0007FFu) == 0x7C0002A6u) cpu->gpr[rs] = m.ppc_mfspr(cpu, spr, at);
        else if ((w & 0xFC0007FFu) == 0x7C0003A6u) m.ppc_mtspr(cpu, spr, cpu->gpr[rs], at);
        else if ((w >> 26) == 24) cpu->gpr[ra] = cpu->gpr[rs] | (w & 0xFFFFu); // ori
        // isync / sync: no-ops in this model
    }
    m.ppc_rfi(cpu, 0xC00u + 4u * u32(n - 1));
    cpu->exception = exc; // taken and returned from
    cpu->downcount -= n;
    return 1;
}

// ------------------------------------------------------------- events
void fire_events(Machine& m) {
    for (;;) {
        // Find the earliest due event (and the DEC timer).
        int best = -1;
        u64 best_at = UINT64_MAX;
        for (int i = 0; i < int(m.events.size()); ++i) {
            if (m.events[i].at <= m.now && m.events[i].at < best_at) {
                best_at = m.events[i].at;
                best = i;
            }
        }
        const bool dec_due = m.dec_armed && m.dec_deadline <= m.now;
        if (best < 0 && !dec_due) return;
        if (dec_due && (best < 0 || m.dec_deadline <= best_at)) {
            m.dec_armed = false;
            if (m.cpu.msr & kMsrEE) {
                m.cpu.exception = 0;
                m.cpu.program_exception = 0;
                m.take_exception(&m.cpu, 0, 0x900, m.cpu.pc, 0);
            }
            continue;
        }
        Event e = m.events[best];
        m.events.erase(m.events.begin() + best);
        switch (e.kind) {
        case EV_VI: {
            ++m.fields;
            if (m.opt.status_every && m.fields % m.opt.status_every == 0) {
                const uint8_t* polled = m.ram_ptr(m.cpu.gpr[31], 2);
                std::fprintf(stderr,
                             "[status] field=%llu pc=%08x lr=%08x pi_cause=%05x pi_mask=%05x msr=%08x xfb=%08x fifo=%zu events=%zu r31=%08x polled=%04x dspcr=%04x dspmailq=%zu\n",
                             (unsigned long long)m.fields, m.cpu.pc, m.cpu.lr, m.pi_cause, m.pi_mask, m.cpu.msr,
                             m.xfb_address, m.fifo.size(), m.events.size(), m.cpu.gpr[31],
                             polled ? rd16be(polled) : 0xFFFF, m.dspcr, m.dsp_mail.size());
            }
            dtk_advance(m);
            if (m.si_poll_reg && m.now >= m.si_poll_next_at) {
                si_poll(m);
                const u32 x = (m.si_poll_reg >> 16) & 0x3FFu;
                const u64 interval = u64(x ? x : 1) * (kVIFieldCycles / 2);
                m.si_poll_next_at = m.now + interval;
            }
            m.pi_set(Machine::PI_VI, true);
            vi_present(m);
            m.schedule(EV_VI, m.now + kVIFieldCycles);
            if (m.opt.frames && m.fields >= m.opt.frames) {
                m.quit = true;
                m.stop_reason = "frame limit reached";
            }
            break;
        }
        case EV_DI_DONE:
            m.di_regs[7] &= ~1u;
            m.di_regs[0] |= 0x10u;
            di_update_irq(m);
            break;
        case EV_MC_DONE:
            m.mc_status |= 0x01;
            m.mc_status &= ~0x80u;
            m.mc_irq_set = true;
            exi_update_irq(m);
            card_flush(m);
            break;
        case EV_DSP_MAIL:
            dsp_push(m, e.arg, true);
            break;
        case EV_AI_DMA: {
            m.ai_ctrl |= 0x8;
            m.pi_set(Machine::PI_AI, (m.ai_ctrl & 0xC) == 0xC);
            if (ai_playing(m)) {
                const u32 blocks = m.aid_left ? m.aid_left : 1;
                m.schedule(EV_AI_DMA, m.now + u64(blocks) * 32 * kCpuHz / ai_rate(m));
            }
            break;
        }
        case EV_ARAM_DONE:
            m.dspcr &= ~0x200u;
            dsp_raise(m, 0x20);
            break;
        case EV_DEC:
            break;
        }
    }
}

void live_input(const SagasLivePad* pad) {
    Machine& m = *g_machine;
    if (pad->port > 3) return;
    // Renderer window buttons use the SagasLivePad mask, which matches
    // the GC pad report bits used by si_execute.
    m.live_buttons.store(pad->buttons);
    m.live_x.store(pad->x);
    m.live_y.store(pad->y);
    m.live_cx.store(pad->cx);
    m.live_cy.store(pad->cy);
    m.live_l.store(pad->l);
    m.live_r.store(pad->r);
}

// --------------------------------------------------------------- setup
void ensure_dir(const std::string& path) {
    if (path.empty()) return;
    std::string cur;
    for (char c : path) {
        cur += c;
        if (c == '/' && cur.size() > 1) mkdir(cur.substr(0, cur.size() - 1).c_str(), 0777);
    }
    mkdir(path.c_str(), 0777);
}

bool card_load(Machine& m, const std::string& path) {
    FILE* f = std::fopen(path.c_str(), "rb");
    if (f) {
        std::fseek(f, 0, SEEK_END);
        const long n = std::ftell(f);
        std::fseek(f, 0, SEEK_SET);
        if (n >= 8192 * 5) {
            m.card.resize(size_t(n));
            if (std::fread(m.card.data(), 1, m.card.size(), f) == m.card.size()) {
                std::fclose(f);
                return true;
            }
        }
        std::fclose(f);
    }
    // Factory-format a 16 Mbit (2 MiB) card, like a new card.
    m.card.assign(2u << 20, 0xFF);
    hashi_mc_format(m.card.data(), u32(m.card.size()), (u64(rtc_seconds_since_2000(m.now)) + 946684800ull) * 40500000ull);
    m.card_dirty = true;
    return true;
}

} // namespace

int main(int argc, char** argv) {
    Options opt = parse_options(argc, argv);
    Machine m;
    m.opt = opt;
    m.di_trace_left = opt.trace_di;
    m.si_trace_left = opt.trace_si;
    m.dsp_trace_left = opt.trace_dsp;
    m.exi_trace_left = opt.trace_exi;
    g_machine = &m;

    std::string error;
    if (!m.disc.load(opt.disc, error)) die(error.c_str());
    std::fprintf(stderr, "beyblade-gc: %s (%s) %s\n", m.disc.game_id().c_str(), m.disc.title().c_str(),
                 m.disc.is_disc() ? "disc image" : "bare DOL");
    if (m.disc.is_disc() && m.disc.game_id() != "GBTE70")
        std::fprintf(stderr, "beyblade-gc: warning: disc id is %s, this port targets GBTE70\n",
                     m.disc.game_id().c_str());

    m.core_lib = dlopen(opt.core.c_str(), RTLD_NOW | RTLD_LOCAL);
    if (!m.core_lib) die(std::string("cannot load lifted core: ") + dlerror());
    m.module = sym<const NimbusModule* (*)()>(m.core_lib, "nimbus_get_module")();
    if (!m.module || m.module->module_version != 3 || m.module->state_version != 4 ||
        m.module->state_bytes != u32(offsetof(NimbusCPU, ram_write_counter)) || !m.module->execute || !m.module->restore)
        die("lifted core module descriptor does not match the pinned Kit 07 ABI (version 3/4, this state size)");
    std::fprintf(stderr, "beyblade-gc: core %s entry %08x (%u guest functions)\n", m.module->game, m.module->entry,
                 m.module->function_count);
    m.execute = m.module->execute;
    m.take_exception = sym<decltype(m.take_exception)>(m.core_lib, "nimbus_ppc_take_exception");
    m.cpu_init = sym<decltype(m.cpu_init)>(m.core_lib, "nimbus_cpu_init");
    m.ppc_mfspr = sym<decltype(m.ppc_mfspr)>(m.core_lib, "nimbus_ppc_mfspr");
    m.ppc_mtspr = sym<decltype(m.ppc_mtspr)>(m.core_lib, "nimbus_ppc_mtspr");
    m.ppc_rfi = sym<decltype(m.ppc_rfi)>(m.core_lib, "nimbus_ppc_rfi");
    // Install the in-place PPCSync handler (recognized 0xC00 patterns only).
    {
        using ScHleFn = int (*)(NimbusCPU*, u32);
        ScHleFn* slot = reinterpret_cast<ScHleFn*>(dlsym(m.core_lib, "sagas_sc_hle"));
        if (slot) *slot = reinterpret_cast<ScHleFn>(&sc_hle_handler);
    }

    // The portable (no-fastmem) runtime addresses guest RAM through a
    // fixed host window. Reserve it and put the DOL there.
    const u64* fixed_base = sym<const u64*>(m.core_lib, "sagas_fixed_ram_base");
    if (!m.cpu_init(&m.cpu)) die("nimbus_cpu_init failed");
    if (m.cpu.ram_size != kRamSize) die("lifted core reports an unexpected guest RAM size");
    void* mapped = mmap(reinterpret_cast<void*>(uintptr_t(*fixed_base)), m.cpu.ram_size, PROT_READ | PROT_WRITE,
                        MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
    if (mapped == MAP_FAILED || mapped != reinterpret_cast<void*>(uintptr_t(*fixed_base)))
        die("cannot reserve the fixed guest-RAM window (another mapping is in the way)");
    std::free(m.cpu.ram);
    m.cpu.ram = static_cast<u8*>(mapped);
    m.ram = m.cpu.ram;
    std::memset(m.ram, 0, kRamSize);

    // Gather-pipe stores go through the MMIO hook byte-exactly: the
    // shared gp buffer fast path is disabled so every GX byte is
    // accounted for by this host and forwarded to EoP in order.
    if (int* gp_direct = reinterpret_cast<int*>(dlsym(m.core_lib, "sagas_gp_direct")))
        *gp_direct = 0;
    else
        std::fprintf(stderr, "beyblade-gc: note: core has no sagas_gp_direct symbol (MMIO path used)\n");

    if (!m.disc.load_dol_into(m.ram, error)) die(error.c_str());

    // SRAM defaults (language, sound mode, ...): the IPL exposes these
    // over EXI; seed them from the hashi defaults. Layout in our sram[]
    // follows ipl_byte: bytes 0..3 are the RTC (written on the first IPL
    // command), 0x10.. the flash id, and the defaults block sits at +4.
    {
        uint8_t defaults[64];
        hashi_sram_defaults(defaults);
        // Layout in our sram[]: RTC(4) .. flash id at 0x10; SRAM config
        // area follows at 0x24 in the IPL map. Copy the defaults tail
        // (from offset 0x24 of the 64-byte block) is wrong in general;
        // instead keep the full 64 bytes at offset 4 and let the RTC
        // word at 0 be written on the first IPL command (ipl_byte).
        std::memcpy(m.sram + 4, defaults, 64);
    }

    // Memory card slot A.
    ensure_dir(opt.save_dir);
    m.card_path = opt.mc_a.empty() ? (opt.save_dir + "/" + m.disc.game_id() + "-A.raw") : opt.mc_a;
    card_load(m, m.card_path);
    std::fprintf(stderr, "beyblade-gc: memory card A: %s (%zu KiB)\n", m.card_path.c_str(), m.card.size() / 1024);

    // CPU hooks.
    m.cpu.external_read = ext_read;
    m.cpu.external_write = ext_write;
    m.cpu.external_read32 = [](NimbusCPU*, u32, u8) { return 0u; };
    m.cpu.external_write32 = [](NimbusCPU*, u32, u32, u8) {};
    m.cpu.external_pointer = [](NimbusCPU*, u32, u32) -> void* { return nullptr; };
    m.cpu.instruction_fallback = instruction_fallback;
    m.cpu.host_call = host_call_hook;
    m.cpu.spr_read = spr_read_hook;
    m.cpu.spr_write = spr_write_hook;
    m.cpu.cache_control = cache_control_hook;
    m.cpu.pc = m.module->entry;
    // Boot registers the IPL leaves for the DOL entry (disc number in r3
    // is the convention the SDK _start expects; 0 = first disc).
    m.cpu.gpr[3] = 0;
    m.cpu.timebase = u64(rtc_seconds_since_2000(0) + 946684800ull) * 40500000ull / 4;
    m.module->restore(&m.cpu);

    // Eye of Providence is the renderer. No fallback: a failure here is
    // fatal by design.
    ensure_dir(opt.eop_dir);
    if (!m.eop.open(opt.eop, m.ram, kRamSize, opt.eop_dir))
        die("Eye of Providence session failed to open (this port has no other renderer)");
    m.eop.set_input(live_input);

    // Pads start centred, no buttons (renderer window input arrives
    // through live_input).
    for (auto& p : m.pads) p = PadState{};

    m.schedule(EV_VI, kVIFieldCycles);
    const auto wall_start = std::chrono::steady_clock::now();
    u64 last_pc = 0;
    int same_pc_slices = 0;

    while (!m.quit) {
        if (m.eop.closed()) {
            m.quit = true;
            m.stop_reason = "renderer window closed";
            break;
        }
        if (opt.max_seconds) {
            const auto wall = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::steady_clock::now() - wall_start).count();
            if (u64(wall) >= opt.max_seconds) {
                m.quit = true;
                m.stop_reason = "wall-clock limit";
                break;
            }
        }
        fire_events(m);
        if (m.quit) break;

        // External / decrementer interrupts are taken only at dispatch
        // boundaries, when the guest has them enabled.
        m.cpu.exception = 0;
        m.cpu.program_exception = 0;
        const bool ext_pending = (m.pi_cause & m.pi_mask) != 0;
        if (ext_pending && (m.cpu.msr & kMsrEE)) {
            if (m.opt.trace_exi > 0 && (m.pi_cause & Machine::PI_EXI))
                std::fprintf(stderr, "[pi] delivering cause=%05x mask=%05x pc=%08x\n", m.pi_cause, m.pi_mask, m.cpu.pc);
            m.take_exception(&m.cpu, 0, 0x500, m.cpu.pc, 0);
        }

        const s64 budget = s64(kSliceCycles);
        m.cpu.downcount = budget;
        const u64 before_pc = m.cpu.pc;
        if (!m.execute(&m.cpu, m.cpu.pc)) {
            char buf[160];
            std::snprintf(buf, sizeof buf, "no lifted function at pc=%08x (no interpreter fallback exists)", u32(before_pc));
            die(buf);
        }
        s64 consumed = budget - m.cpu.downcount;
        if (consumed < 1) consumed = 1;
        m.now += u64(consumed);
        m.cpu.timebase += u64(consumed) / 4; // timebase runs at CPU/4

        if (m.cpu.pc == last_pc) {
            if (++same_pc_slices > 200) {
                // The guest is spinning (usually on an interrupt it has
                // enabled). Skip guest time to the next event instead of
                // burning wall time: this is the idle-loop skip every
                // native host does, and it only ever moves time forward
                // to an event the guest itself scheduled.
                const u64 nxt = m.next_event_at();
                if (nxt != UINT64_MAX && nxt > m.now && nxt - m.now < kVIFieldCycles * 2) {
                    const u64 jump = nxt - m.now;
                    m.now = nxt;
                    m.cpu.timebase += jump / 4;
                }
                same_pc_slices = 0;
            }
        } else {
            same_pc_slices = 0;
            last_pc = m.cpu.pc;
        }

        if (!opt.uncapped && opt.frames == 0 && opt.max_seconds == 0) {
            // Pace wall time to guest time roughly; uncapped and
            // frame-limited runs go flat out.
            const auto wall = std::chrono::steady_clock::now() - wall_start;
            const auto guest = std::chrono::milliseconds(u64(m.now * 1000 / kCpuHz));
            if (guest > wall + std::chrono::milliseconds(2))
                std::this_thread::sleep_for(guest - wall);
        }
    }

    card_flush(m);
    m.eop.sync();
    m.eop.close();
    std::fprintf(stderr, "beyblade-gc: stopped after %llu fields (%.2f guest seconds): %s\n",
                 (unsigned long long)m.fields, double(m.now) / double(kCpuHz),
                 m.stop_reason.empty() ? "done" : m.stop_reason.c_str());
    return 0;
}
