/* THE DEEP x86 - DOS platform layer (DJGPP, 32-bit protected mode)
 * Video: VESA 640x480x256 (VBE 2.0 linear frame buffer if present, else banked window).
 * Sound: Sound Blaster 16 / AWE32 / AWE64: 16-bit stereo auto-init DMA, 22050 Hz;
 *        older SB / SB Pro: 8-bit mono auto-init DMA.  The buffer is refilled by polling
 *        the DMA position from the main loop (no mixing inside the interrupt).
 * Keyboard: own IRQ1 handler (scan code set 1, extended keys = 0x80|code). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <dpmi.h>
#include <go32.h>
#include <pc.h>
#include <dos.h>
#include <time.h>
#include <sys/nearptr.h>
#include <sys/farptr.h>
#include <sys/movedata.h>
#include <crt0.h>
#include "plat.h"

int _crt0_startup_flags = _CRT0_FLAG_NEARPTR | _CRT0_FLAG_NONMOVE_SBRK;

volatile uint8_t key_down[256];
int snd_rate;
char plat_info[256];

/* ---------------- keyboard ---------------- */
static volatile uint8_t kq[64];
static volatile int kq_h, kq_t;
static volatile int k_ext;
static _go32_dpmi_seginfo old_kbd, new_kbd;

static void kbd_isr(void)
{
    uint8_t c = inportb(0x60);
    if (c == 0xE0) { k_ext = 1; }
    else if (c == 0xE1) { k_ext = 0; }
    else {
        int code = (c & 0x7F) | (k_ext ? 0x80 : 0);
        k_ext = 0;
        if (code != 0xAA && code != 0xB6) {      /* fake shifts of extended keys */
            if (c & 0x80) key_down[code] = 0;
            else {
                if (!key_down[code]) {
                    int n = (kq_h + 1) & 63;
                    if (n != kq_t) { kq[kq_h] = code; kq_h = n; }
                }
                key_down[code] = 1;
            }
        }
    }
    outportb(0x20, 0x20);
}
static void kbd_isr_end(void) {}

void plat_inject(int c) { int n = (kq_h + 1) & 63; if (n != kq_t) { kq[kq_h] = c; kq_h = n; } }
int plat_getkey(void)
{
    int c;
    if (kq_t == kq_h) return 0;
    c = kq[kq_t];
    kq_t = (kq_t + 1) & 63;
    return c;
}

/* ---------------- timer ---------------- */
static uclock_t t0;
uint32_t plat_ms(void) { return (uint32_t)((uclock() - t0) / (UCLOCKS_PER_SEC / 1000)); }
uint32_t plat_us(void) { return (uint32_t)((uclock() - t0) * 1000000.0 / UCLOCKS_PER_SEC); }
void plat_idle(void) { plat_audio_pump(); }

/* ---------------- VESA video ---------------- */
static int vmode = -1, lfb = 0, bank_gran = 64, pitch = 640, win_seg = 0xA000;
static uint8_t *lfb_ptr;
static int cur_bank = -1;

static void set_bank(int b)
{
    __dpmi_regs r;
    if (b == cur_bank) return;
    memset(&r, 0, sizeof r);
    r.x.ax = 0x4F05; r.x.bx = 0; r.x.dx = b * (64 / bank_gran);
    __dpmi_int(0x10, &r);
    cur_bank = b;
}

static int vesa_init(void)
{
    __dpmi_regs r;
    uint8_t info[512], mi[256];
    unsigned long list;
    int ver, i;
    memset(&r, 0, sizeof r);
    memcpy(info, "VBE2", 4);
    dosmemput(info, 4, __tb);
    r.x.ax = 0x4F00; r.x.es = __tb >> 4; r.x.di = __tb & 15;
    __dpmi_int(0x10, &r);
    if (r.x.ax != 0x004F) return -1;
    dosmemget(__tb, 512, info);
    if (memcmp(info, "VESA", 4)) return -1;
    ver = info[4] | (info[5] << 8);
    list = ((unsigned long)(info[16] | (info[17] << 8)) << 4) + (info[14] | (info[15] << 8));
    for (i = 0; i < 256; i++) {
        int m = _farpeekw(_dos_ds, list + i * 2);
        if (m == 0xFFFF) break;
        memset(&r, 0, sizeof r);
        r.x.ax = 0x4F01; r.x.cx = m; r.x.es = __tb >> 4; r.x.di = __tb & 15;
        __dpmi_int(0x10, &r);
        if (r.x.ax != 0x004F) continue;
        dosmemget(__tb, 256, mi);
        if ((mi[18] | (mi[19] << 8)) == 640 && (mi[20] | (mi[21] << 8)) == 480 && mi[25] == 8 &&
            (mi[0] & 0x19) == 0x19) { vmode = m; break; }
    }
    if (vmode < 0) {          /* list missing/odd: try the standard number */
        memset(&r, 0, sizeof r);
        r.x.ax = 0x4F01; r.x.cx = 0x101; r.x.es = __tb >> 4; r.x.di = __tb & 15;
        __dpmi_int(0x10, &r);
        if (r.x.ax != 0x004F) return -1;
        dosmemget(__tb, 256, mi);
        vmode = 0x101;
    }
    pitch = mi[16] | (mi[17] << 8);
    if (pitch < 640) pitch = 640;
    bank_gran = mi[4] | (mi[5] << 8);
    if (bank_gran <= 0 || bank_gran > 64) bank_gran = 64;
    win_seg = mi[8] | (mi[9] << 8);
    if (!win_seg) win_seg = 0xA000;
    lfb = 0;
    if (ver >= 0x200 && (mi[0] & 0x80) && !getenv("THEDEEP_NOLFB")) {
        unsigned long phys = mi[40] | (mi[41] << 8) | ((unsigned long)mi[42] << 16) | ((unsigned long)mi[43] << 24);
        __dpmi_meminfo mm;
        if (ver >= 0x300 && (mi[50] | (mi[51] << 8))) pitch = mi[50] | (mi[51] << 8);
        mm.address = phys; mm.size = pitch * 480 + 4096;
        if (phys && __dpmi_physical_address_mapping(&mm) == 0) {
            lfb_ptr = (uint8_t *)(mm.address + __djgpp_conventional_base);
            lfb = 1;
        }
    }
    memset(&r, 0, sizeof r);
    r.x.ax = 0x4F02; r.x.bx = vmode | (lfb ? 0x4000 : 0);
    __dpmi_int(0x10, &r);
    if (r.x.ax != 0x004F) {
        if (!lfb) return -1;
        lfb = 0;
        memset(&r, 0, sizeof r);
        r.x.ax = 0x4F02; r.x.bx = vmode;
        __dpmi_int(0x10, &r);
        if (r.x.ax != 0x004F) return -1;
    }
    if (!lfb && pitch != 640) {   /* ask for a 640-byte line so the banked copy stays simple */
        memset(&r, 0, sizeof r);
        r.x.ax = 0x4F06; r.h.bl = 2; r.x.cx = 640;
        __dpmi_int(0x10, &r);
        if (r.x.ax == 0x004F) pitch = r.x.bx;
    }
    sprintf(plat_info, "VESA %d.%d mode %Xh %s, pitch %d", ver >> 8, ver & 255, vmode,
            lfb ? "linear (LFB)" : "banked", pitch);
    return 0;
}

void plat_setpal(const uint8_t *rgb, int first, int n)
{
    int i;
    outportb(0x3C8, first);
    for (i = 0; i < n * 3; i++) outportb(0x3C9, rgb[i] >> 2);
}

void plat_present(const uint8_t *fb, const uint8_t *dirty)
{
    int y;
    if (lfb) {
        for (y = 0; y < SCR_H; y++) {
            int y1;
            if (!dirty[y]) continue;
            for (y1 = y; y1 < SCR_H && dirty[y1]; y1++) ;
            if (pitch == SCR_W) memcpy(lfb_ptr + y * SCR_W, fb + y * SCR_W, (y1 - y) * SCR_W);
            else { int k; for (k = y; k < y1; k++) memcpy(lfb_ptr + k * pitch, fb + k * SCR_W, SCR_W); }
            y = y1 - 1;
        }
        return;
    }
    {
        uint8_t *win = (uint8_t *)(win_seg * 16 + __djgpp_conventional_base);
        for (y = 0; y < SCR_H; y++) {
            unsigned long off, x;
            if (!dirty[y]) continue;
            off = (unsigned long)y * pitch;
            x = 0;
            while (x < SCR_W) {
                int b = (off + x) >> 16;
                unsigned long o = (off + x) & 0xFFFF;
                unsigned long n = 0x10000 - o;
                if (n > SCR_W - x) n = SCR_W - x;
                set_bank(b);
                memcpy(win + o, fb + y * SCR_W + x, n);
                x += n;
            }
        }
    }
}

/* ---------------- joystick (game port) ---------------- */
static int joy_ok, joy_cx, joy_cy;
static void joy_read(int *x, int *y)
{
    int n = 0;
    *x = *y = 0;
    disable();
    outportb(0x201, 0);
    while (n < 20000) {
        int v = inportb(0x201);
        if (v & 1) (*x)++;
        if (v & 2) (*y)++;
        if (!(v & 3)) break;
        n++;
    }
    enable();
    if (n >= 20000) *x = *y = -1;
}
int plat_joy(void)
{
    int x, y, b, r = 0;
    if (!joy_ok) return 0;
    joy_read(&x, &y);
    if (x < 0) return 0;
    b = inportb(0x201);
    if (y < joy_cy * 2 / 3) r |= 1;
    if (y > joy_cy * 3 / 2) r |= 2;
    if (x < joy_cx * 2 / 3) r |= 4;
    if (x > joy_cx * 3 / 2) r |= 8;
    if (!(b & 0x10)) r |= 16;
    return r;
}

/* ---------------- Sound Blaster ---------------- */
static int sb_base, sb_irq = 5, sb_dma = 1, sb_hdma = 5, sb_16;
static int dma_ch;
static unsigned long dma_phys;
static int dma_sel, dma_frames;    /* buffer length in frames */
static int wr_pos;
static _go32_dpmi_seginfo old_sb, new_sb;
static int sb_vec;
static uint8_t pic_mask_old;

static int dsp_write(int v) { int t = 65535; while ((inportb(sb_base + 0xC) & 0x80) && --t) ; outportb(sb_base + 0xC, v); return t; }
static int dsp_read(void) { int t = 65535; while (!(inportb(sb_base + 0xE) & 0x80) && --t) ; return inportb(sb_base + 0xA); }

static void sb_isr(void)
{
    if (sb_16) inportb(sb_base + 0xF); else inportb(sb_base + 0xE);
    if (sb_irq >= 8) outportb(0xA0, 0x20);
    outportb(0x20, 0x20);
}
static void sb_isr_end(void) {}

static int dma_pos(void)   /* current frame the DSP plays */
{
    int lo, hi, cnt, cnt2;
    if (dma_ch >= 4) {
        int cport = 0xC6 + (dma_ch - 5) * 4;
        do {
            outportb(0xD8, 0); lo = inportb(cport); hi = inportb(cport); cnt = lo | (hi << 8);
            outportb(0xD8, 0); lo = inportb(cport); hi = inportb(cport); cnt2 = lo | (hi << 8);
        } while (abs(cnt - cnt2) > 4);
        /* count is in 16-bit words, 2 words per stereo frame */
        return (dma_frames * 2 - 1 - cnt) / 2;
    } else {
        static const int cp[4] = {1, 3, 5, 7};
        do {
            outportb(0x0C, 0); lo = inportb(cp[dma_ch]); hi = inportb(cp[dma_ch]); cnt = lo | (hi << 8);
            outportb(0x0C, 0); lo = inportb(cp[dma_ch]); hi = inportb(cp[dma_ch]); cnt2 = lo | (hi << 8);
        } while (abs(cnt - cnt2) > 4);
        return dma_frames - 1 - cnt;     /* 8-bit mono: 1 byte per frame */
    }
}

static int sb_init(void)
{
    const char *b = getenv("BLASTER");

    int seg, sel, ver, i, bytes;
    if (!b || getenv("THEDEEP_NOSOUND")) return -1;
    for (; *b; b++) {
        int c = toupper((unsigned char)*b);
        if (c == 'A') sb_base = strtol(b + 1, NULL, 16);
        else if (c == 'I') sb_irq = strtol(b + 1, NULL, 10);
        else if (c == 'D') sb_dma = strtol(b + 1, NULL, 10);
        else if (c == 'H') sb_hdma = strtol(b + 1, NULL, 10);
    }
    if (!sb_base) return -1;
    outportb(sb_base + 6, 1); for (i = 0; i < 1000; i++) inportb(sb_base + 6); outportb(sb_base + 6, 0);
    for (i = 0; i < 1000 && !(inportb(sb_base + 0xE) & 0x80); i++) { delay(1); }
    if (inportb(sb_base + 0xA) != 0xAA) return -1;
    dsp_write(0xE1); ver = dsp_read() << 8; ver |= dsp_read();
    sb_16 = (ver >= 0x400) && sb_hdma >= 5 && sb_hdma <= 7;
    snd_rate = sb_16 ? 22050 : 11025;
    if (sb_16 && getenv("THEDEEP_RATE")) snd_rate = atoi(getenv("THEDEEP_RATE"));   /* test: output rate */
    dma_frames = sb_16 ? 2048 : 2048;
    bytes = sb_16 ? dma_frames * 4 : dma_frames;
    /* DOS memory, 2x so that one half does not cross a 64K/128K DMA page */
    seg = __dpmi_allocate_dos_memory((bytes * 2 + 15) >> 4, &sel);
    if (seg < 0) return -1;
    dma_sel = sel;
    dma_phys = (unsigned long)seg << 4;
    if ((dma_phys >> 16) != ((dma_phys + bytes - 1) >> 16)) dma_phys = (dma_phys + 0xFFFF) & ~0xFFFFUL;
    {   /* silence */
        uint8_t z[256];
        memset(z, sb_16 ? 0 : 0x80, 256);
        for (i = 0; i < bytes; i += 256) dosmemput(z, 256, dma_phys + i);
    }
    /* IRQ handler (acknowledge only) */
    sb_vec = sb_irq < 8 ? 8 + sb_irq : 0x70 + sb_irq - 8;
    _go32_dpmi_lock_code(sb_isr, (char *)sb_isr_end - (char *)sb_isr);
    _go32_dpmi_get_protected_mode_interrupt_vector(sb_vec, &old_sb);
    new_sb.pm_offset = (unsigned long)sb_isr;
    new_sb.pm_selector = _go32_my_cs();
    _go32_dpmi_allocate_iret_wrapper(&new_sb);
    _go32_dpmi_set_protected_mode_interrupt_vector(sb_vec, &new_sb);
    if (sb_irq < 8) { pic_mask_old = inportb(0x21); outportb(0x21, pic_mask_old & ~(1 << sb_irq)); }
    else { pic_mask_old = inportb(0xA1); outportb(0xA1, pic_mask_old & ~(1 << (sb_irq - 8))); outportb(0x21, inportb(0x21) & ~4); }
    dsp_write(0xD1);   /* speaker on */
    if (sb_16) {
        int ch = sb_hdma, n = dma_frames * 2 - 1;      /* words */
        static const int ap[3] = {0xC4, 0xC8, 0xCC}, pp[3] = {0x8B, 0x89, 0x8A};
        unsigned long w = dma_phys >> 1;
        dma_ch = ch;
        outportb(0xD4, 4 | (ch - 4));
        outportb(0xD8, 0);
        outportb(0xD6, 0x58 | (ch - 4));   /* single, auto-init, read */
        outportb(ap[ch - 5], w & 0xFF); outportb(ap[ch - 5], (w >> 8) & 0xFF);
        outportb(pp[ch - 5], (dma_phys >> 16) & 0xFE);
        outportb(ap[ch - 5] + 2, n & 0xFF); outportb(ap[ch - 5] + 2, n >> 8);
        outportb(0xD4, ch - 4);
        dsp_write(0x41); dsp_write(snd_rate >> 8); dsp_write(snd_rate & 0xFF);
        n = dma_frames * 2 / 2 - 1;       /* block = half buffer, in samples (words) */
        dsp_write(0xB6); dsp_write(0x30);  /* 16-bit, auto-init, FIFO; signed stereo */
        dsp_write(n & 0xFF); dsp_write(n >> 8);
    } else {
        int ch = sb_dma, n = dma_frames - 1;
        static const int ap[4] = {0, 2, 4, 6}, pp[4] = {0x87, 0x83, 0x81, 0x82};
        dma_ch = ch;
        outportb(0x0A, 4 | ch);
        outportb(0x0C, 0);
        outportb(0x0B, 0x58 | ch);
        outportb(ap[ch], dma_phys & 0xFF); outportb(ap[ch], (dma_phys >> 8) & 0xFF);
        outportb(pp[ch], (dma_phys >> 16) & 0xFF);
        outportb(ap[ch] + 1, n & 0xFF); outportb(ap[ch] + 1, n >> 8);
        outportb(0x0A, ch);
        dsp_write(0x40); dsp_write(256 - 1000000 / snd_rate);
        n = dma_frames / 2 - 1;
        dsp_write(0x48); dsp_write(n & 0xFF); dsp_write(n >> 8);
        dsp_write(0x1C);
    }
    wr_pos = dma_frames / 2;
    sprintf(plat_info + strlen(plat_info), ", Sound Blaster DSP %d.%02d at %Xh IRQ %d DMA %d (%s %d Hz)",
            ver >> 8, ver & 255, sb_base, sb_irq, dma_ch, sb_16 ? "16-bit stereo" : "8-bit mono", snd_rate);
    return 0;
}

void plat_audio_pump(void)
{
    static int16_t tmp[2048 * 2];
    static uint8_t t8[2048];
    int play, avail, i;
    if (!snd_rate) return;
    play = dma_pos();
    /* write up to 3/4 buffer ahead of the play position */
    avail = (play + dma_frames * 3 / 4 - wr_pos + dma_frames * 2) % dma_frames;
    if (avail > dma_frames * 3 / 4) return;    /* writer is ahead (wrapped) */
    while (avail > 0) {
        int n = avail, seg = dma_frames - wr_pos;
        if (n > seg) n = seg;
        if (n > 1024) n = 1024;
        mix_render(tmp, n);
        if (sb_16) dosmemput(tmp, n * 4, dma_phys + wr_pos * 4);
        else {
            for (i = 0; i < n; i++) t8[i] = (uint8_t)(((tmp[2 * i] + tmp[2 * i + 1]) >> 9) + 128);
            dosmemput(t8, n, dma_phys + wr_pos);
        }
        wr_pos = (wr_pos + n) % dma_frames;
        avail -= n;
    }
}

static void sb_shutdown(void)
{
    if (!snd_rate) return;
    if (sb_16) dsp_write(0xD9); else dsp_write(0xDA);
    dsp_write(0xD3);
    if (dma_ch >= 4) outportb(0xD4, 4 | (dma_ch - 4)); else outportb(0x0A, 4 | dma_ch);
    if (sb_irq < 8) outportb(0x21, pic_mask_old); else outportb(0xA1, pic_mask_old);
    _go32_dpmi_set_protected_mode_interrupt_vector(sb_vec, &old_sb);
    _go32_dpmi_free_iret_wrapper(&new_sb);
    __dpmi_free_dos_memory(dma_sel);
    snd_rate = 0;
}

/* ---------------- init / shutdown ---------------- */
int plat_init(void)
{
    t0 = uclock();
    if (vesa_init()) {
        printf("THE DEEP: no VESA 640x480x256 mode found.\n"
               "A VESA (VBE) SVGA card or driver (e.g. UniVBE) is needed.\n");
        return -1;
    }
    _go32_dpmi_lock_data((void *)key_down, sizeof key_down);
    _go32_dpmi_lock_data((void *)kq, sizeof kq);
    _go32_dpmi_lock_data((void *)&kq_h, sizeof kq_h);
    _go32_dpmi_lock_data((void *)&kq_t, sizeof kq_t);
    _go32_dpmi_lock_data((void *)&k_ext, sizeof k_ext);
    _go32_dpmi_lock_code(kbd_isr, (char *)kbd_isr_end - (char *)kbd_isr);
    _go32_dpmi_get_protected_mode_interrupt_vector(9, &old_kbd);
    new_kbd.pm_offset = (unsigned long)kbd_isr;
    new_kbd.pm_selector = _go32_my_cs();
    _go32_dpmi_allocate_iret_wrapper(&new_kbd);
    _go32_dpmi_set_protected_mode_interrupt_vector(9, &new_kbd);
    if (!getenv("THEDEEP_NOJOY")) {
        int x, y;
        joy_read(&x, &y);
        if (x > 0 && y > 0 && x < 20000) { joy_ok = 1; joy_cx = x; joy_cy = y; }
    }
    if (sb_init()) { snd_rate = 0; strcat(plat_info, ", no Sound Blaster (BLASTER not set)"); }
    return 0;
}

void plat_shutdown(void)
{
    __dpmi_regs r;
    sb_shutdown();
    _go32_dpmi_set_protected_mode_interrupt_vector(9, &old_kbd);
    _go32_dpmi_free_iret_wrapper(&new_kbd);
    memset(&r, 0, sizeof r);
    r.x.ax = 0x0003;
    __dpmi_int(0x10, &r);
}

const char *plat_name(void) { return plat_info; }
/* largest free DPMI block in bytes (memory test) */
unsigned long plat_free(void)
{
    __dpmi_free_mem_info fi;
    if (__dpmi_get_free_memory_information(&fi) != 0) return 0;
    return fi.largest_available_free_block_in_bytes;
}
