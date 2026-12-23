/* inflate.h: raw deflate decoder for INSTALL.EXE */
void crc_init(void);
int inflate_file(FILE *in, unsigned long csize, FILE *out, unsigned long *pcrc, void (*prog)(unsigned long));
