/* inflate.c: raw deflate decoder (RFC 1951) for the 16-bit DOS installer.
 * Written for THE DEEP's INSTALL.EXE: reads the packed stream from a FILE,
 * writes the result to another FILE through a 32 KB window, CRC-32 on the way.
 * Huffman decoding: a 9-bit lookup table for the short codes, the canonical
 * count/symbol walk (as in zlib's puff.c) for the longer ones. */
#include <stdio.h>
#include <string.h>
#include "inflate.h"

#define MAXBITS 15
#define FASTB 9

typedef struct {
    short count[MAXBITS + 1];
    short symbol[320];
    unsigned char flen[1 << FASTB];     /* 0: not in the table */
    short fsym[1 << FASTB];
} huff;

static FILE *fin, *fout;
static unsigned long inleft;            /* packed bytes not yet read */
static unsigned char __far ibuf[4096];
static unsigned ipos, ilen;
static unsigned long bitbuf;
static int bitcnt;
static unsigned char __far win[32768U];
static unsigned wpos;
static unsigned long outcnt, crc;
static unsigned long __far crctab[256];
static int err;
static void (*progress)(unsigned long);

static huff __far lencode, __far distcode;

void crc_init(void)
{
    unsigned long c;
    int n, k;
    for (n = 0; n < 256; n++) {
        c = (unsigned long)n;
        for (k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320UL ^ (c >> 1) : c >> 1;
        crctab[n] = c;
    }
}

static int getbyte(void)
{
    if (ipos == ilen) {
        unsigned n = inleft > sizeof ibuf ? sizeof ibuf : (unsigned)inleft;
        if (!n) return -1;
        ilen = fread(ibuf, 1, n, fin);
        if (ilen != n) { err = 1; return -1; }
        inleft -= n; ipos = 0;
    }
    return ibuf[ipos++];
}

static void need(int n)
{
    while (bitcnt < n) {
        int b = getbyte();
        if (b < 0) b = 0;                 /* past the end: zeros (a sane stream ends before) */
        bitbuf |= (unsigned long)b << bitcnt;
        bitcnt += 8;
    }
}

static unsigned bits(int n)
{
    unsigned v;
    need(n);
    v = (unsigned)(bitbuf & ((1UL << n) - 1));
    bitbuf >>= n; bitcnt -= n;
    return v;
}

static void flush_win(void)
{
    unsigned i;
    unsigned long c = crc;
    for (i = 0; i < wpos; i++) c = crctab[(unsigned char)(c ^ win[i])] ^ (c >> 8);
    crc = c;
    if (wpos && fwrite(win, 1, wpos, fout) != wpos) err = 2;
    outcnt += wpos;
    wpos = 0;
    if (progress) progress(outcnt);
}

static void put(unsigned char b)
{
    win[wpos++] = b;
    if (wpos == 32768U) flush_win();
}

static int build(huff __far *h, const unsigned char *len, int n)
{
    short offs[MAXBITS + 1];
    unsigned code, next[MAXBITS + 1];
    int s, l, left;
    for (l = 0; l <= MAXBITS; l++) h->count[l] = 0;
    for (s = 0; s < n; s++) h->count[len[s]]++;
    if (h->count[0] == n) return 0;
    left = 1;
    for (l = 1; l <= MAXBITS; l++) { left <<= 1; left -= h->count[l]; if (left < 0) return -1; }
    offs[1] = 0;
    for (l = 1; l < MAXBITS; l++) offs[l + 1] = offs[l] + h->count[l];
    for (s = 0; s < n; s++) if (len[s]) h->symbol[offs[len[s]]++] = (short)s;
    /* fast table: canonical codes, bit-reversed (deflate sends them MSB first) */
    _fmemset(h->flen, 0, sizeof h->flen);
    code = 0;
    for (l = 1; l <= MAXBITS; l++) { next[l] = code; code = (code + h->count[l]) << 1; }
    for (s = 0; s < n; s++) {
        unsigned c, r = 0, i;
        int k;
        l = len[s];
        if (!l) continue;
        c = next[l]++;
        if (l > FASTB) continue;
        for (k = 0; k < l; k++) { r = (r << 1) | (c & 1); c >>= 1; }
        for (i = r; i < (1U << FASTB); i += 1U << l) { h->flen[i] = (unsigned char)l; h->fsym[i] = (short)s; }
    }
    return left;
}

static int decode(huff __far *h)
{
    int code, first, index, count, l;
    unsigned i;
    need(FASTB);
    i = (unsigned)(bitbuf & ((1U << FASTB) - 1));
    if (h->flen[i]) { l = h->flen[i]; bitbuf >>= l; bitcnt -= l; return h->fsym[i]; }
    code = first = index = 0;
    for (l = 1; l <= MAXBITS; l++) {
        code |= bits(1);
        count = h->count[l];
        if (code - count < first) return h->symbol[index + (code - first)];
        index += count; first += count; first <<= 1; code <<= 1;
    }
    return -10;
}

static const short lbase[29] = {3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258};
static const short lext[29] = {0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0};
static const short dbase[30] = {1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577};
static const short dext[30] = {0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13};

static int codes(void)
{
    int sym;
    unsigned len, dist, from;
    for (;;) {
        if (err) return -1;
        sym = decode(&lencode);
        if (sym < 0) return -2;
        if (sym < 256) put((unsigned char)sym);
        else if (sym == 256) return 0;
        else {
            sym -= 257;
            if (sym >= 29) return -3;
            len = lbase[sym] + bits(lext[sym]);
            sym = decode(&distcode);
            if (sym < 0 || sym >= 30) return -4;
            dist = dbase[sym] + bits(dext[sym]);
            if ((unsigned long)dist > outcnt + wpos) return -5;
            from = (wpos - dist) & 32767U;
            while (len--) { put(win[from]); from = (from + 1) & 32767U; }
        }
    }
}

static int fixed(void)
{
    static int done = 0;
    static huff __far fl, __far fd;
    if (!done) {
        unsigned char l[288];
        int s;
        for (s = 0; s < 144; s++) l[s] = 8;
        for (; s < 256; s++) l[s] = 9;
        for (; s < 280; s++) l[s] = 7;
        for (; s < 288; s++) l[s] = 8;
        build(&fl, l, 288);
        for (s = 0; s < 30; s++) l[s] = 5;
        build(&fd, l, 30);
        done = 1;
    }
    _fmemcpy(&lencode, &fl, sizeof fl);
    _fmemcpy(&distcode, &fd, sizeof fd);
    return codes();
}

static int dynamic(void)
{
    static const unsigned char ord[19] = {16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15};
    unsigned char l[320];
    int nlen, ndist, ncode, i, sym, rep, len;
    nlen = bits(5) + 257; ndist = bits(5) + 1; ncode = bits(4) + 4;
    if (nlen > 286 || ndist > 30) return -6;
    for (i = 0; i < 19; i++) l[i] = 0;
    for (i = 0; i < ncode; i++) l[ord[i]] = (unsigned char)bits(3);
    if (build(&lencode, l, 19) != 0) return -7;
    i = 0;
    while (i < nlen + ndist) {
        sym = decode(&lencode);
        if (sym < 0) return -8;
        if (sym < 16) l[i++] = (unsigned char)sym;
        else {
            len = 0;
            if (sym == 16) { if (!i) return -9; len = l[i - 1]; rep = 3 + bits(2); }
            else if (sym == 17) rep = 3 + bits(3);
            else rep = 11 + bits(7);
            if (i + rep > nlen + ndist) return -9;
            while (rep--) l[i++] = (unsigned char)len;
        }
    }
    if (l[256] == 0) return -9;
    if (build(&lencode, l, nlen) < 0) return -9;
    if (build(&distcode, l + nlen, ndist) < 0) return -9;
    return codes();
}

static int stored(void)
{
    unsigned len, nlen;
    bitbuf >>= bitcnt & 7; bitcnt -= bitcnt & 7;     /* to the byte boundary */
    len = bits(8); len |= bits(8) << 8;
    nlen = bits(8); nlen |= bits(8) << 8;
    if ((len ^ nlen) != 0xFFFFU) return -11;
    while (len && bitcnt >= 8) { put((unsigned char)bits(8)); len--; }   /* whole bytes already buffered */
    while (len--) { int b = getbyte(); if (b < 0) return -12; put((unsigned char)b); }
    return 0;
}

int inflate_file(FILE *in, unsigned long csize, FILE *out, unsigned long *pcrc, void (*prog)(unsigned long))
{
    int last, type, r = 0;
    fin = in; fout = out; inleft = csize; ipos = ilen = 0;
    bitbuf = 0; bitcnt = 0; wpos = 0; outcnt = 0; crc = 0xFFFFFFFFUL; err = 0; progress = prog;
    do {
        last = bits(1);
        type = bits(2);
        r = type == 0 ? stored() : type == 1 ? fixed() : type == 2 ? dynamic() : -13;
        if (r) break;
    } while (!last);
    if (!r) flush_win();
    if (err) r = err == 2 ? -20 : -21;
    *pcrc = crc ^ 0xFFFFFFFFUL;
    return r;
}
