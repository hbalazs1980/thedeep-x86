/* THE DEEP x86 - career award and the service record (career.asm): after a
   successful career patrol the tonnage and ships add up, promotions and
   decorations come at fixed missions (mention in despatches for double the
   tonnage goal), then the jacket with its sleeve lace and medals. */
#include <string.h>
#include "game.h"
#include "plat.h"
#include "gen/pics.h"

static const u8 promo_at[5] = {2, 7, 16, 26, NMIS};
static const u8 medal_at[7] = {3, 9, 5, 13, 20, 29, NMIS};     /* bits 0..6 */
static u8 new_rank, new_medals, new_bmed;

static void give(int bit) { car_medals |= bit; new_medals |= bit; }

static void award(void)
{
    int i, c;
    int b = bonus_idx(), old = bonus_medals(car_bonus);
    car_tons += score_t;
    car_ships += score_n;
    new_rank = new_medals = 0;
    if (b >= 0 && bn_st == 3) car_bonus |= 1 << b;       /* the bonus task counts only for a won mission */
    new_bmed = bonus_medals(car_bonus) & ~old;
    c = ++mis_no;
    for (i = 0; i < 5; i++) if (promo_at[i] == c && car_rank < 5) { car_rank++; new_rank = 1; }
    for (i = 0; i < 7; i++) if (medal_at[i] == c) give(1 << i);
    if (!(car_medals & 0x80)) {                 /* mention in despatches */
        if ((mis_rec[MR_TYPE] == MT_TONS && score_t >= mis_rec[MR_GOAL] * 20) || c >= 23) give(0x80);
    }
}

static void blit_patch(const u16 *box, const u8 *src, int dx, int y0, int transparent)
{
    int x = box[0] + dx, y = box[1] + y0, w = box[2], h = box[3], r, k;
    for (r = 0; r < h; r++) {
        u8 *d = fb + (y + r) * SCR_W + x;
        const u8 *s = src + r * w;
        if (!transparent) memcpy(d, s, w);
        else for (k = 0; k < w; k++) if (s[k]) d[k] = s[k];
    }
    gfx_dirty(y, y + h);
}

/* order of precedence: medal bit, bar bit (a second award) */
static const u8 med_bits[5][2] = {{0x40, 0}, {0x10, 0x20}, {0x04, 0x08}, {0x01, 0x80}, {0x02, 0}};

void uniform_page(void)
{
    char b[64];
    int i, slot = 0, y;
    page_open();
    pic_show(PIC_UNIFORM, 0);
    pal_set(C_PAGEBG, 10, 14, 34);
    for (y = PIC_H; y < 480; y++) hline(0, 639, y, C_PAGEBG);
    hline(0, 639, PIC_H, C_BRASS + 2);
    rect(1, 1, 638, 478, C_BRASS + 4);
    blit_patch(uni_rank_box[car_rank > 5 ? 5 : car_rank], uni_rank[car_rank > 5 ? 5 : car_rank], 0, 0, 0);
    for (i = 0; i < 5; i++) {
        if (!(car_medals & med_bits[i][0])) continue;
        blit_patch(uni_med_box[i], uni_med[i], slot * UNI_STEP, 0, 1);
        if (med_bits[i][1] && (car_medals & med_bits[i][1])) {      /* bar / oak leaf on the ribbon */
            int bx = uni_med_box[i][0] + slot * UNI_STEP + 9, by = uni_med_box[i][1] + 4;
            rectfill(bx - 1, by, 5, 3, UNI_GOLD);
            if (i == 1 && (bonus_medals(car_bonus) & 32)) rectfill(bx - 1, by + 5, 5, 3, UNI_GOLD);   /* second bar to the DSO */
        }
        slot++;
    }
    {   /* the bonus-only decorations: rows 3-4 under the regular ribbons and medals, each medal on its own ribbon */
        static const u8 show[5] = {4, 0, 1, 2, 3};     /* OBE first, then the foreign ones (EP 228) */
        int bm = bonus_medals(car_bonus), j, k, n = 0;
        for (j = 0; j < 5; j++)
            if (bm & (1 << (k = show[j]))) {
                blit_patch(uni_med2_box[k], uni_med2[k], n * UNI_STEP, 0, 1);
                n++;
            }
    }
    y = 312;
    {
        const char *rk = str_tab[lang][S_r_0 + (car_rank > 5 ? 5 : car_rank)];
        text_sh(320 - text_w(rk, 2) / 2, y, rk, C_YELLOW, C_BLACK, 2);
    }
    y += 24;
    if (car_cap[0]) { text_sh(320 - text_w(car_cap, 2) / 2, y, car_cap, C_CREAM, C_BLACK, 2); y += 24; }
    sprintf(b, "%s %d", S(s_umis), mis_no);
    text(70, y, b, C_WHITE, 2);
    sprintf(b, "%s %ld", S(s_utons), (long)car_tons * 100);
    text(570 - text_w(b, 2), y, b, C_WHITE, 2);
    y += 24;
    if (bonus_count(car_bonus)) {        /* only once there is one (EP 227) */
        sprintf(b, "%s%d/%d", S(b_cnt), bonus_count(car_bonus), NBONUS);
        text(70, y, b, C_WHITE, 2);
    }
    sprintf(b, "%s%s", S(cr_lbl), crew_name());     /* the crew's experience (EP 298) */
    text(570 - text_w(b, 2), y, b, C_WHITE, 2);
    y += 28;
    if (new_rank) { sprintf(b, "%s %s", S(s_promo), str_tab[lang][S_r_0 + car_rank]); text(70, y, b, C_YELLOW, 2); y += 22; }
    for (i = 0; i < 8 && y < 462; i++)
        if (new_medals & (1 << i)) {
            sprintf(b, "%s %s", S(s_award), str_tab[lang][S_d_0 + i]);
            text(70, y, b, C_YELLOW, 2);
            y += 22;
        }
    for (i = 0; i < 6 && y < 462; i++)
        if (new_bmed & (1 << i)) {
            sprintf(b, "%s %s", S(s_award), SI(S_bm_0 + i));
            text(70, y, b, C_YELLOW, 2);
            y += 22;
        }
    text_sh(622 - text_w(S(s_space), 2), 282, S(s_space), C_YELLOW, C_BLACK, 2);
    scr_wait();
}

/* main menu ZUBBONYOM: the jacket as it is now, nothing new to announce */
void uniform_view(void)
{
    new_rank = 0; new_medals = 0; new_bmed = 0;
    uniform_page();
}

void career_award(void)
{
    award();
    uniform_page();
}

/* THEDEEP_UNIFORM="rank medals" test */
void uniform_test(const char *a)
{
    int r = 0, m = 0;
    int bb = 0;
    sscanf(a, "%d %d %d", &r, &m, &bb);
    car_rank = r; car_medals = m; mis_no = 12; car_tons = 742; car_bonus = bb;
    strcpy(car_cap, "J. ASHDOWN");
    new_rank = 1; new_medals = m & 0x14; new_bmed = bonus_medals(bb) & 3;
    uniform_page();
}
