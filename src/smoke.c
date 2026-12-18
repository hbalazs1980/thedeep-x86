#include <stdio.h>
#include <stdlib.h>
#include "gfx.h"
void mix_render(int16_t *o, int n) { int i; static unsigned ph; for (i = 0; i < n; i++) { ph += 440 * 65536 / (snd_rate ? snd_rate : 22050); o[2*i] = o[2*i+1] = (ph & 0x8000) ? 2000 : -2000; } }
static void bmp(const char *fn) {
    FILE *f = fopen(fn, "wb"); int y, i; unsigned char h[54] = {'B','M'};
    unsigned sz = 54 + 1024 + 640*480;
    h[2]=sz; h[3]=sz>>8; h[4]=sz>>16; h[10]=(54+1024)&255; h[11]=(54+1024)>>8; h[14]=40; h[18]=640&255; h[19]=640>>8; h[22]=480&255; h[23]=480>>8; h[26]=1; h[28]=8;
    fwrite(h,1,54,f);
    for (i=0;i<256;i++){ unsigned char q[4]={palette[i*3+2],palette[i*3+1],palette[i*3],0}; fwrite(q,1,4,f);} 
    for (y=479;y>=0;y--) fwrite(fb+y*640,1,640,f);
    fclose(f);
}
int main(int argc, char **argv) {
    int i, n = 0, auto_n = argc > 1 ? atoi(argv[1]) : 0;
    if (plat_init()) return 1;
    pal_ramp(0, 64, 0,0,0, 255,255,255); pal_ramp(64, 64, 10,30,90, 140,200,255); pal_ramp(128,64, 0,60,70, 0,10,30); pal_set(255,255,220,0);
    pal_apply();
    for (i = 0; i < 240; i++) hline(0, 639, i, 64 + i * 64 / 240);
    for (i = 240; i < 480; i++) hline(0, 639, i, 128 + (i-240) * 64 / 240);
    text_sh(40, 40, "THE DEEP - TENGERALATTJÁRÓ-SZIMULÁTOR", 255, 0, 2);
    text_sh(40, 80, "ÁRVÍZTŰRŐ TÜKÖRFÚRÓGÉP 0123456789 °▲▼◄►", 63, 0, 2);
    text(40, 120, plat_name(), 63, 1);
    disc(320, 300, 80, 255); ring(320,300,90,100,40);
    for (;;) {
        int k = plat_getkey();
        plat_audio_pump();
        gfx_present();
        n++;
        if (k == SC_ESC) break;
        if (auto_n && n >= auto_n) { bmp("SMOKE.BMP"); break; }
    }
    plat_shutdown();
    printf("%s\n", plat_name());
    return 0;
}
