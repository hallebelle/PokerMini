/* Poker Mini - pure game logic (no SDL). Rules, betting, her AI, match + bank rules, save file.
   Kept separate so tests/test_logic.c can exercise it on its own. */
#ifndef PQ_LOGIC_H
#define PQ_LOGIC_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include <time.h>

/* ---------- table constants (fixed-limit heads-up) ---------- */
#define STACK      100     /* every hand starts from equal stacks */
#define SB_AMT     2
#define BB_AMT     4
#define SMALL_BET  4       /* preflop + flop */
#define BIG_BET    8       /* turn + river */
#define MAX_BETS   4       /* bet + 3 raises per round (preflop: the big blind counts as the first bet) */
#define TEST_BANK 300     /* TESTING: bank money of a NEW game (withdraw it at the ATM for the $300 shirt debt); set to 0 for the final build */
#define DEBUG_MODE 1       /* TESTING: 1 = the computer's online store has an X DEBUG panel (skip the Sophia match, +$50,000, new day, fill the romance bar); set to 0 for the final build (together with TEST_BANK) */
#define DEBUG_CASH 50000   /* what one press of "+$50,000" gives (cash) */
#define START_CASH 100     /* in your pocket when you arrive at the condominium */
#define DEBT 300           /* what Sophia wants for her stained shirt: paid in cash at her door before the first match */
#define MONEY_CAP  999999999   /* v13.15: cash and bank each stop at $999,999,999 (was $999,999); every sum of money is done in 64 bits (long is 32 bits on the Miyoo) */
/* energy (percent), drinks and the store. Energy is spent when a match STARTS (so walking out never dodges the cost) and only drinks restore it. */
#define ENERGY_MAX   100
#define LIFE_N       5      /* v13.30: LIFESTYLE tab of the online store: five energy bar upgrades */
#define LIFE_STEP    20     /* each one adds this much to the largest energy you can have (100 -> 120 -> ... -> 200) */
#define STOR_N       5      /* v13.33: LIFESTYLE tab: five fridge upgrades */
#define FRIDGE_BASE  20     /* v13.33: the base fridge holds this many sodas + energy drinks together (the baby bottle has no limit) */
#define BP_CAP       10     /* v13.33: the backpack (SELECT) carries this many cans, sodas and energy drinks together */
#define PRICE_SODA   10    /* v13.25: doubled (v12.4: 5) */
#define PRICE_MONSTER 20   /* v13.25: doubled (v12.4: 10) */
#define REST_SODA    5     /* v13.25: was 20 */
#define REST_MONSTER 10   /* v13.25: was 50 */
#define REST_SOFA    10   /* v13.25: resting on the sofa (morning / evening) gives this much energy; sleeping at night gives all of it */
#define INV_CAP      999999999   /* v13.15: the items in your room have no real limit any more (was 99; the store sells one at a time) */

enum { A_FOLD, A_CALL, A_RAISE };
enum { BN_STRAIGHT, BN_FLUSH, BN_FULL, BN_QUADS, BN_SFLUSH, BN_ROYAL, BN_N };
static const int BONUS_AMT[BN_N] = {20, 40, 80, 400, 1000, 2500};
static const char *const BONUS_NAME[BN_N] = {"STRAIGHT", "FLUSH", "FULL HOUSE", "QUADS", "STR FLUSH", "ROYAL FLUSH"};

/* ---------- hand evaluation (best 5 of 7) ---------- */
static inline int eval5(const int *c) {
    int r[5], i, j, t, fl = 1, cnt[13] = {0}, n4 = 0, n3 = 0, n2 = 0, d = 1, hi = -1, cat, k[5] = {0,0,0,0,0}, nk = 0, cn, rk;
    for (i = 0; i < 5; i++) { r[i] = c[i] % 13; cnt[r[i]]++; if (c[i]/13 != c[0]/13) fl = 0; }
    for (i = 0; i < 5; i++) for (j = i+1; j < 5; j++) if (r[j] > r[i]) { t = r[i]; r[i] = r[j]; r[j] = t; }
    for (i = 0; i < 13; i++) { if (cnt[i] > 1) d = 0; if (cnt[i] == 4) n4++; else if (cnt[i] == 3) n3++; else if (cnt[i] == 2) n2++; }
    if (d) { if (r[0] - r[4] == 4) hi = r[0]; else if (r[0] == 12 && r[1] == 3) hi = 3; }
    cat = (hi >= 0 && fl) ? 8 : n4 ? 7 : (n3 && n2) ? 6 : fl ? 5 : hi >= 0 ? 4 : n3 ? 3 : n2 == 2 ? 2 : n2 ? 1 : 0;
    for (cn = 4; cn >= 1; cn--) for (rk = 12; rk >= 0; rk--) if (cnt[rk] == cn) k[nk++] = rk;
    if (hi >= 0 && (cat == 4 || cat == 8)) { k[0] = hi; k[1] = k[2] = k[3] = k[4] = 0; }
    return (cat << 20) | (k[0] << 16) | (k[1] << 12) | (k[2] << 8) | (k[3] << 4) | k[4];
}
static inline int best7(const int *c) {
    int a, b, i, n, best = 0, h[5];
    for (a = 0; a < 7; a++) for (b = a+1; b < 7; b++) {
        for (i = 0, n = 0; i < 7; i++) if (i != a && i != b) h[n++] = c[i];
        i = eval5(h); if (i > best) best = i;
    }
    return best;
}
/* like best7, but also tells which 5 of the 7 cards make the best hand (bit i of *mask = card i), for the gold outline */
static inline int best7_pick(const int *c, int *mask) {
    int a, b, i, n, best = 0, h[5], ix[5];
    *mask = 0;
    for (a = 0; a < 7; a++) for (b = a+1; b < 7; b++) {
        for (i = 0, n = 0; i < 7; i++) if (i != a && i != b) { ix[n] = i; h[n++] = c[i]; }
        i = eval5(h);
        if (i > best) { best = i; *mask = (1<<ix[0]) | (1<<ix[1]) | (1<<ix[2]) | (1<<ix[3]) | (1<<ix[4]); }
    }
    return best;
}
/* which card bonus (if any) does a hand score pay? -1 = none (pair, two pair and trips pay nothing) */
static inline int bonus_kind(int score) {
    int cat = score >> 20;
    if (cat == 4) return BN_STRAIGHT;
    if (cat == 5) return BN_FLUSH;
    if (cat == 6) return BN_FULL;
    if (cat == 7) return BN_QUADS;
    if (cat == 8) return ((score >> 16) & 15) == 12 ? BN_ROYAL : BN_SFLUSH;
    return -1;
}

/* ---------- v7.8: stocks (online store tab STOCKS) ---------- */
enum { STK_NVIDIA, STK_GOOGLE, STK_OPENAI, STK_APPLE, STK_SONY, STK_SPACEX, STK_N };   /* v8.1: SONY and SPACEX added at the END (shares are saved by index) */
#define STK_CAP 999999999   /* shares per company: no real limit any more (was 99) */

/* ---------- the whole saved state ---------- */
#define SW_GOAL 20   /* v10.0: wins over Sophia that open the black market (and so the ring) */
#define AL_LOG 30     /* v13.23: how many payouts the ATM history log remembers (the oldest is forgotten first) */
#define MRW_N 8        /* v10.5: how many market reshuffles a career remembers (the oldest is forgotten first) */
typedef struct {
    int magic, ver, size;
    /* profile */
    int cash, bank, keyst, fee;                             /* keyst: Sophia's key card (0 not found yet, 1 you kept it, 2 you gave it back to the clerk); fee: buy-in of the match in progress (100/500/1000) */
    int m_played, m_won, m_lost, m_tied, best_net;
    int event, ex_played, ex_won, ex_big;                  /* event center unlocked, exhibition counters; ex_big = you have won the $1000 Exhibition once (the boss table opens) */
    int story, forfeit, hall_seen;                         /* story stage (ST_*), 1 = she is waiting to call you a coward, 1 = you have had the first look down the hall */
    int day, phase;                                        /* day counter (1, 2, ...) and time of day (PH_MORNING / PH_MIDDAY / PH_EVENING / PH_NIGHT); only saving moves the time on */
    int chal_day, rent_next;                               /* the day of your last match against Sophia (she plays you once a day); the day the next rent is due (RENT_DAYS apart) */
    int energy, soda, monster, rescue_used, last_drink;    /* energy 0..100, drinks in the inventory, free pity soda already given, reward of the last match (0 none, 1 soda, 2 monster) */
    /* romance (v6.2): rs = RS_*; room_up = the room level 0..3 (v9.3: base room, upgrade 1 with the computer, upgrade 2 with her door; v13.2: upgrade 3 with the playing room; rent 250 / 500 / 1000 / 2000); ring / pill = bought in the online store (one time each); pill_given = she got the pill (her pictures change);
       flower / stack = gifts in stock; gift_day = the day of the last gift (one gift per day); rom_lvl 1..5 (v11.6) and rom_pct 0..100 = the romance bar; home = the match in progress is a free one at home; last_rom = romance won by the last match */
    int rs, room_up, ring, pill, pill_given, flower, stack, gift_day, rom_lvl, rom_pct, home, last_rom;
    int pill_day, pill_seen;                               /* v6.4: the day she got the pill; 1 = the day-8 scene has played (her pictures changed, the night sneak-in at home is open) */
    /* v6.5 milk: pump = the breast pump is bought and not given yet; mpill = milk inducer pills in stock; milk_st 0 nothing / 1 first pill given (wait 2 days) / 2 "even more stuffy" scene seen (the pump may be given)
       / 3 the pump is given (the bottle gauge exists) / 4 you have received the first Baby Milk Bottle (v7.7: the milk topics of TEASE open); milk_day = the day of the first pill; milk_pct = the bottle gauge 0 or 50 (a full gauge becomes a bottle at once); bottle = Baby Milk Bottles in the inventory;
       milk_until = the last day the bottle works (0 = none); hint_day = the last day a day-6 / day-7 "asking her first" scene was played */
    int pump, mpill, milk_st, milk_day, milk_pct, bottle, milk_until, hint_day;
    /* match */
    int in_match, mlen, hand, net, button, style, tilt;   /* button: 0 = you, 1 = her (the button is the small blind) */
    int bn[BN_N];                                          /* card bonuses earned this match (paid only if the match is won) */
    int last_res, last_net, last_bonus, last_pay;          /* result of the match that just finished */
    /* hand */
    int deck[52];                                          /* 0,1 = yours  2,3 = hers  4..8 = board */
    int stage, nbets, acted, toact, over, fold, res, amt, showdown;
    int c[2], r[2], sc[2];                                 /* committed this hand, committed this round, showdown scores */
    /* v7.8 (keep these LAST: a version-12 save is exactly the part above): shares owned per company, and the seed of the price curves (0 = the fixed default seed) */
    int stk[STK_N], mseed;
    /* v8.2 (LAST again: a version-14 save is exactly the part above): new gifts and store items, the Super milk drug.
       lotion / pdeck / yoga / gold = gifts in stock; dring = the diamond ring is bought (one time, no use yet); sdrug = Super milk drugs in stock;
       sd_day = the day the last Super drug was given (0 = never); ask_day / ask_n = the day and how many times you already asked her for milk on it.
       v13.17: the Super drug was removed; sdrug / sd_day / ask_day / ask_n are UNUSED now (kept so the save layout does not change; load_game() sets them to 0) */
    int lotion, pdeck, yoga, gold, dring, sdrug, sd_day, ask_day, ask_n;
    /* v8.6 (LAST again: a version-15 save is exactly the part above): married = the diamond ring was given (page 4 of her menu: hug / kiss / sleep together / breastfeed);
       outfit = which outfit she wears in the page-4 scenes (0 = the after-day-8 outfit, 1 = the yoga outfit); yoga_given = you gave her the yoga outfit (she can change into it);
       mday = the last day she gave milk (pump, ASK FOR MILK or breastfeeding): she refuses to sleep beside you that night */
    int married, outfit, yoga_given, mday;
    /* v9.0 (LAST again: a version-16 save is exactly the part above): the lottery ticket from the Event Center counter.
       lot_price = the price of the ticket you hold (0 = no ticket), lot_day = the day you bought it, lot_win = 1 if it wins (rolled when you buy). The clerk tells you the result from the next day on. */
    int lot_price, lot_day, lot_win;
    /* v9.5 (LAST again: a version-18 save is exactly the part above): how you call her once you are married. 0 = SOPHIA (her usual self), 1 = MAMA (typed with R2 in her menu:
       MAMA or MAMA SOPHIA, see names.txt). Only mama mode has her own dialogue set and the BREASTFEED row. It is saved and stays until you type another name. */
    int call;
    /* v9.7 (LAST again: a version-19 save is exactly the part above): her memory of mama mode. mm_kind = the last mama-mode interaction (MK_*), mm_day = the day it happened
       (she greets you with it today and tomorrow, door and living room); kick_day = the last day you teased her and she threw you out (it used to be lost when the game closed). */
    int mm_kind, mm_day, kick_day;
    /* v10.0 (LAST again: a version-20 save is exactly the part above): how many times you have beaten Sophia in a real match (hotel tables 100/500/1000 and the $5000 boss match; ties, losses, forfeits and the free home matches do not count).
       20 wins open the BLACK MARKET (ring, pills) in the online store. It is never shown to the player. */
    int sw_wins;
    /* v10.5 (LAST again: a version-21 save is exactly the part above): save slots and the rewind guard.
       career = the id of this career (random, 0 = none: tests). Every slot of one career carries the same id; pokerqueen.prog remembers the furthest day reached per career.
       mrw_n / mrw_day[] / mrw_salt[] = the market reshuffles: from mrw_day[i] on the share prices use the seed mrw_salt[i] (loading a slot that is BEHIND the furthest day of its career
       reshuffles every day after the loaded one, so a price seen in another timeline is worth nothing; the days up to the loaded one keep their prices and the chart). */
    int career, mrw_n, mrw_day[MRW_N], mrw_salt[MRW_N];
    /* v10.8 (LAST again: a version-22 save is exactly the part above): the DESIGNER TOP, a third outfit. top = designer tops in stock (a gift, like the yoga outfit),
       top_given = you gave her one (she can change into it). outfit is now 0 = her usual (day-8) outfit, 1 = yoga, 2 = designer top. */
    int top, top_given;
    /* v11.0 (LAST again: a version-23 save is exactly the part above): the FRIENDSHIP bar. fr_wins = wins over her at her hotel tables since you beat her at the boss table
       (the boss win itself is not counted: the bar starts at ZERO). FR_GOAL wins fill it. Nothing else touches it. */
    int fr_wins;
    /* v11.1 (LAST again: a version-24 save is exactly the part above): the COW PRINT OUTFIT, a fourth outfit. cow = cow print outfits in stock (a gift, like the designer top),
       cow_given = you gave her one (she can change into it). outfit is now 0 = usual (day-8), 1 = yoga, 2 = designer top, 3 = cow print. */
    int cow, cow_given;
    /* v11.6 (LAST again: a version-25 save is exactly the part above): deck_given = you gave her the PINK CARD DECK while she lives with you. Only then Sophia's table has pink card backs (blue before).
       An older save where she already lives with you gets 1 (its table stays pink). */
    int deck_given;
    /* v12.2 (LAST again: a version-26 save is exactly the part above): the BREAST PUMP wears out. pump_life = how many bottles the pump in use can make in total (rolled PUMP_MIN..PUMP_MAX when she gets a pump; 0 = not rolled yet),
       pump_used = bottles made with it, pump_dead = 1 once she told you it is broken (only then the store lists a new pump). */
    int pump_life, pump_used, pump_dead;
    /* v12.3 (LAST again: a version-27 save is exactly the part above): the MOMMY MILK INJECTION (black market, $30,000, one time). inj = bought, not given yet; injected = she got it (permanent: the bottle gauge is gone);
       inj_day = the last day she gave milk (ASK FOR MILK, PUMP MILK or BREASTFEED): after the injection ONE of them per day in total. */
    int inj, injected, inj_day;
    /* v13.15 (LAST again: a version-29 save is exactly the part above): BANK INTEREST. int_day = the day the last interest was paid (it is paid once per new day, when you wake up in the morning),
       int_last = how much that payment was (the ATM shows it). A version-29 save gets 0 / 0 and is paid on its first morning. */
    int int_day, int_last;
    /* v13.16 (LAST again: a version-30 save is exactly the part above): the 8 ball TOURNAMENT is open once a week. pt_day = the day you last entered it (0 = never);
       the next entry is open 7 days later. A version-30 save gets 0 (open at once). */
    int pt_day;
    /* v13.22 (LAST again: a version-31 save is exactly the part above): the BATH with Sophia (she lets you join her in her bathroom). bath_day = the day of the last bath (0 = never);
       one bath a day. A version-31 save gets 0 (open at once). */
    int bath_day;
    /* v13.23 (LAST again: a version-32 save is exactly the part above): SOPHIA'S ALLOWANCE. al_on = she announced it in the living room (the scene was seen; 0 = no allowance yet);
       al_next = the day of the next payout (every AL_DAYS days, taken from the BANK when you wake up in the morning); al_lock = 1: the bank held less than AL_MIN at a payout, so ALL interaction with her
       is closed (her sprite, her bedroom door) until a deposit brings the bank to AL_MIN or more (she then collects at once); al_n = entries in the history log (newest first, at most AL_LOG);
       al_day[] / al_amt[] = the day and the amount she actually took; al_total = everything she ever took. A version-32 save gets all zeros. */
    int al_on, al_next, al_lock, al_n, al_day[AL_LOG], al_amt[AL_LOG], al_total;
    /* v13.24 (LAST again: a version-33 save is exactly the part above): the BUY-IN LADDER. A table is only open once you have WON the table below it:
       tier_ex = how many Exhibition tables are open (1..5, the $5000 boss has its own rule), tier_pool = how many 8 ball single-match tables are open (1..5),
       tier_soph = how many tables at Sophia's 3rd-floor table are open (1..3). A new game starts at 1 (only the cheapest table). A save from before version 34 gets everything open. */
    int tier_ex, tier_pool, tier_soph;
    /* v13.25 (LAST again: a version-34 save is exactly the part above): mt_cnt = prize matches STARTED in the current time of day (Exhibition, 8 ball, the 8 ball tournament, Sophia's 3rd-floor table).
       The 3rd one in the morning / evening moves the time on (and resets it); at night one match is allowed, then the Event Center clerk sends you home until you have slept. A version-34 save gets 0. */
    int mt_cnt;
    /* v13.26 (LAST again: a version-35 save is exactly the part above): fridge_pend = 1 when you woke up on a new day with the bottle gauge still FULL (you never asked her for the milk the day before):
       she pumped it herself, the living-room scene (she put the bottle in the fridge, the gauge is empty) is still to be played. A version-35 save gets 0. */
    int fridge_pend;
    /* v13.30 (LAST again: a version-37 save is exactly the part above): life_tier = the LIFESTYLE energy bar upgrades bought in the online store (0..LIFE_N). Each tier adds LIFE_STEP to the largest energy you can have
       (g_energy_max: 100 .. 200). A version-37 save gets 0. */
    int life_tier;
    /* v13.31 (LAST again: a version-38 save is exactly the part above): tier_roul = how many roulette tables are open (1..ROU_N). Winning at the top open table (cashing out with more chips than the buy-in) opens the next. A version-38 save gets 1. */
    int tier_roul;
    /* v13.33 (LAST again: a version-39 save is exactly the part above): stor_tier = FRIDGE upgrades bought (0..STOR_N, each adds STOR_ADD to the 20 cans the fridge holds);
       bp_soda / bp_monster = the cans in the BACKPACK (together at most BP_CAP); last_drunk = 1 when the free drink of the last win was drunk at once (backpack and fridge full). A version-39 save gets 0 / 0 / 0 / 0. */
    int stor_tier, bp_soda, bp_monster, last_drunk;
    /* v13.39 (LAST again: a version-40 save is exactly the part above): the FIXED DEPOSIT at the ATM. fd = its balance (stock sales land here, Sophia never touches it, only the rent can fall back on it),
       fd_wd = the day of your last withdrawal (0 = never: the first one is open, then one a week), fd_last = what the last daily interest paid (the ATM shows it). A version-40 save gets 0 / 0 / 0. */
    int fd, fd_wd, fd_last;
    /* v13.41 (LAST again: a version-41 save is exactly the part above): CHOICE CHATS. cm_flags = the things she remembers (bit n = memory n, CM_FLAGS of them), cm_used = the memories she already brought up again,
       cm_day = the day the last memory was made (a callback waits for a later day). tst_like / tst_dis = a gift she likes / dislikes right now (gift kind + 1, 0 = none) until the day tst_like_day / tst_dis_day (inclusive).
       A version-41 save gets all 0. */
    int cm_flags, cm_used, cm_day, tst_like, tst_like_day, tst_dis, tst_dis_day;
    /* v13.47 (LAST again: a version-43 save is exactly the part above): THE CASHIER JOB. job = 1 once Sophia has interviewed you and hired you at the store (0 = not hired). A version-43 save gets 0. */
    int job;
} Game;

#define SAVE_MAGIC 0x50514132
static const int LIFE_PRICE[LIFE_N] = {5000, 10000, 15000, 20000, 25000};   /* v13.30: price of upgrade 1..5 (cash first, then the bank) */
static inline int g_energy_max(const Game *g) { int t = g->life_tier; if (t < 0) t = 0; if (t > LIFE_N) t = LIFE_N; return ENERGY_MAX + LIFE_STEP * t; }   /* v13.30: the top of YOUR energy bar */
#define SAVE_VER   44
#define SAVE_VER_43  43   /* v13.47: a version-43 save is the same struct without job: it is loaded and upgraded in place (not hired yet, nothing lost; a version-42 file has the same size and also gets the ladder shift) */
#define SAVE_VER_42  42   /* v13.44: a version-42 save is the same struct, but its table ladders (tier_ex / tier_pool / tier_roul) count the OLD buy-in lists (10 / 50 / 100 / 500 / 1000): it is loaded and shifted down by 2 tables (minimum 1), so every table it could play is still open (nothing lost) */
#define SAVE_VER_41  41   /* v13.41: a version-41 save is the same struct without the choice chat fields (memories, tastes): it is loaded and upgraded in place (nothing remembered yet, nothing lost) */
#define SAVE_VER_40  40   /* v13.39: a version-40 save is the same struct without the fixed deposit fields: it is loaded and upgraded in place (empty fixed deposit, nothing lost) */
#define SAVE_VER_39  39   /* v13.33: a version-39 save is the same struct without the fridge upgrade / backpack fields: it is loaded and upgraded in place (no upgrade, empty backpack, nothing lost) */
#define SAVE_VER_38  38   /* v13.31: a version-38 save is the same struct without tier_roul: it is loaded and upgraded in place (only the $10 roulette table open, nothing lost) */
#define SAVE_VER_37  37   /* v13.30: a version-37 save is the same struct without life_tier: it is loaded and upgraded in place (no lifestyle upgrade, nothing lost; a version-36 file has the same size and gets the same treatment) */
#define SAVE_VER_36  36   /* v13.28: a version-36 save is the same struct but its time of day uses the old numbers (0 morning, 1 evening, 2 night): it is loaded and upgraded in place (evening -> 2, night -> 3, nothing lost; every older file gets the same fix) */
#define SAVE_VER_35  35   /* v13.26: a version-35 save is the same struct without fridge_pend: it is loaded and upgraded in place (no morning scene pending, nothing lost) */
#define SAVE_VER_34  34   /* v13.25: a version-34 save is the same struct without mt_cnt: it is loaded and upgraded in place (no match played yet this time of day) */
#define SAVE_VER_33  33   /* v13.24: a version-33 save is the same struct without the buy-in ladder tiers: it is loaded and upgraded in place (every table stays open, nothing lost) */
#define SAVE_VER_32  32   /* v13.23: a version-32 save is the same struct without the allowance fields: it is loaded and upgraded in place (no allowance yet; if she already lives with you the scene plays on your next visit to the living room, nothing is lost) */
#define SAVE_VER_31  31   /* v13.22: a version-31 save is the same struct without bath_day: it is loaded and upgraded in place (no bath taken yet, nothing lost) */
#define SAVE_VER_30  30   /* v13.16: a version-30 save is the same struct without pt_day: it is loaded and upgraded in place (the tournament is open, nothing lost) */
#define SAVE_VER_29  29   /* v13.15: a version-29 save is the same struct without int_day / int_last: it is loaded and upgraded in place (nothing lost, interest starts with its first morning) */
#define SAVE_VER_28  28   /* v13.2: a version-28 save is the same struct (room_up only reached 2): it is loaded and upgraded in place, nothing is lost */
#define SAVE_VER_27  27   /* v12.3: a version-27 save is the same struct without inj / injected / inj_day: it is loaded and upgraded in place (no injection, nothing lost) */
#define SAVE_VER_26  26   /* v12.2: a version-26 save is the same struct without pump_life / pump_used / pump_dead: it is loaded and upgraded in place (the pump she has gets a fresh random life on its next use, nothing is lost) */
#define SAVE_VER_25  25   /* v11.6: a version-25 save is the same struct without deck_given: it is loaded and upgraded in place (pink cards stay if she lives with you; the romance bar is moved to the 5 levels, nothing is lost) */
#define SAVE_VER_24  24   /* v11.1: a version-24 save is the same struct without cow / cow_given: it is loaded and upgraded in place (no cow print outfit, nothing lost) */
#define SAVE_VER_23  23   /* v11.0: a version-23 save is the same struct without fr_wins: it is loaded and upgraded in place (the friendship bar starts at zero, nothing lost) */
#define SAVE_VER_22  22   /* v10.8: a version-22 save is the same struct without top / top_given: it is loaded and upgraded in place (no designer top, nothing lost) */
#define SAVE_VER_21  21   /* v10.5: a version-21 save is the same struct without career / mrw: it is loaded and upgraded in place (it gets a new career id, no reshuffle) */
#define SAVE_VER_20  20   /* v10.0: a version-20 save is the same struct without sw_wins: it is loaded and upgraded in place (0 wins; a game already past the proposal keeps its black market, see g_bm_open) */
#define SAVE_VER_19  19   /* v9.7: a version-19 save is the same struct without the mama memory fields: it is loaded and upgraded in place (no memory, nothing lost) */
#define SAVE_VER_18  18   /* v9.5: a version-18 save is the same struct without the call field: it is loaded and upgraded in place (she is called SOPHIA, nothing lost) */
#define SAVE_VER_17  17   /* v9.3: a version-17 save is the same struct, but room_up was 0 / 1 (1 = the one upgrade, with her door): it becomes level 2, a save past the shirt scene gets level 1 (it had the computer), nothing is lost */
#define SAVE_VER_16  16   /* v9.0: a version-16 save is the same struct without the lottery ticket fields: it is loaded and upgraded in place (no ticket, nothing lost) */
#define SAVE_VER_15  15   /* v8.6: a version-15 save is the same struct without married / outfit / yoga_given / mday: it is loaded and upgraded in place (nothing lost) */
#define SAVE_VER_14  14   /* v8.2: a version-14 save is the same struct without the new gift / Super drug fields: it is loaded and upgraded in place (nothing lost) */
#define SAVE_VER_OLD 12   /* v7.8: a save of this version is the same struct without stk[] and mseed: it is loaded and upgraded (no reset) */
#define SAVE_VER_13  13   /* v8.1: a version-13 save has stk[4] + mseed (4 companies): it is loaded and upgraded too (SONY / SPACEX start at 0 shares) */
#define STK_N13 4

/* story stages. The save only changes at safe points (finished match, finished scene, ATM). */
enum { ST_NEW, ST_HOME, ST_FIRST, ST_NAMED };   /* new game / intro done (the shirt is not paid yet) / the shirt is paid, she took her floor key card back and is the Exhibition boss (still unnamed) / she gave her name after you beat her at the Exhibition (the 3rd floor is open again) */
/* time of day. It only moves when you save: the sofa (morning -> evening -> night) and the bed (night -> next morning). */
enum { PH_MORNING, PH_MIDDAY, PH_EVENING, PH_NIGHT, PH_N };   /* v13.28: MIDDAY is new (between morning and evening); evening / night moved from 1 / 2 to 2 / 3, load_game() converts older saves */
#define DAY_MAX 99999
static inline int g_night(const Game *g) { return g->phase == PH_NIGHT; }
static inline void g_advance(Game *g) { if (g->phase < PH_NIGHT) g->phase++; else { g->phase = PH_MORNING; if (g->day < DAY_MAX) g->day++; } g->mt_cnt = 0; }   /* v13.25: every time step resets the match counter */
/* v13.25: the match counter. 3 prize matches in the morning / evening move the time on; at night ONE match is allowed, then the Event Center clerk says come back tomorrow. */
#define MT_PER_PHASE 3
#define MT_NIGHT 1
static inline void g_mt_count(Game *g) { if (g->mt_cnt < 99) g->mt_cnt++; }
static inline int g_mt_due(const Game *g) { return g->phase != PH_NIGHT && g->mt_cnt >= MT_PER_PHASE; }   /* the time must move on once you are back in the walking screen */
static inline int g_mt_blocked(const Game *g) { return g->story != ST_HOME && g->phase == PH_NIGHT && g->mt_cnt >= MT_NIGHT; }   /* v13.36: not while you owe Sophia (your room is shut, you could not sleep) */   /* the clerk refuses any further match tonight */

/* rent: RENT_AMT every RENT_DAYS days (due on day 7, 14, 21 ...). Pay at the front desk (cash) while she is there; at the start of the night what is still unpaid is taken
   from your cash first, then your bank. Not enough in both = game over. */
#define RENT_AMT  750      /* v13.38: x3 (was 250). v9.3: the rent of the base room (room level 0) */
#define RENT_UP1_AMT 1500  /* v13.38: x3 (was 500). v9.3: room level 1 (upgrade 1, with the computer) */
#define RENT_UP_AMT 3000   /* v13.38: x3 (was 1000). v9.3: room level 2 (upgrade 2, her bedroom door) */
#define RENT_UP3_AMT 6000  /* v13.38: x3 (was 2000). v13.2: room level 3 (upgrade 3, the playing room) */
#define RENT_DAYS 7
static inline int g_rent_amt(const Game *g) { return g->room_up >= 3 ? RENT_UP3_AMT : g->room_up >= 2 ? RENT_UP_AMT : g->room_up == 1 ? RENT_UP1_AMT : RENT_AMT; }
static inline int g_rent_due(const Game *g) { return g->day >= g->rent_next; }
static inline int g_rent_pay_cash(Game *g) { int r = g_rent_amt(g); if (g->cash < r) return 0; g->cash -= r; g->rent_next += RENT_DAYS; return 1; }   /* the desk: cash only. 1 = paid */
/* the night starts: unpaid rent is taken. -1 = nothing was due, 1 = taken (*bank = how much of it came from the bank), 0 = cash + bank is not enough (game over, nothing is taken) */
/* v13.39: cash first, then the bank, and only when both are short the FIXED DEPOSIT (*fd = how much of it came from there). Game over only when all three together are not enough. */
static inline int g_rent_night2(Game *g, int *bank, int *fd) {
    int from_cash, rest, r = g_rent_amt(g);
    *bank = 0; *fd = 0;
    if (!g_rent_due(g)) return -1;
    if ((long long)g->cash + g->bank + g->fd < r) return 0;
    from_cash = g->cash < r ? g->cash : r; rest = r - from_cash;
    *bank = g->bank < rest ? g->bank : rest; rest -= *bank; *fd = rest;
    g->cash -= from_cash; g->bank -= *bank; g->fd -= *fd; g->rent_next += RENT_DAYS;
    return 1;
}
static inline int g_rent_night(Game *g, int *bank) { int fd; return g_rent_night2(g, bank, &fd); }
/* Sophia plays you once a day (the day number, not the time of day); the match start counts, so walking out uses the day up too */
static inline int g_played_today(const Game *g) { return g->chal_day == g->day; }

static inline int rnd(int n) { return rand() % n; }
static inline float frnd(void) { return (float)rand() / ((float)RAND_MAX + 1.0f); }

static inline void g_init(Game *g) { memset(g, 0, sizeof *g); g->magic = SAVE_MAGIC; g->ver = SAVE_VER; g->size = (int)sizeof *g; g->energy = ENERGY_MAX; g->cash = START_CASH; g->day = 1; g->phase = PH_MORNING; g->rent_next = RENT_DAYS; g->tier_ex = 1; g->tier_pool = 1; g->tier_soph = 1; g->tier_roul = 1; g->rom_lvl = 1; }
static inline int g_career_id(void) { return (int)((((unsigned)time(NULL) * 2246822519u) ^ ((unsigned)rand() * 2654435761u)) & 0x7fffffffu) | 1; }   /* v10.5: a random career id (never 0) */
static inline void g_new(Game *g) { g_init(g); g->career = g_career_id(); g->bank = TEST_BANK; g->mseed = (int)(((unsigned)time(NULL) * 2654435761u) & 0x7fffffffu) | 1; }   /* a brand new career (title screen / after GAME OVER) */

/* ---------- betting ---------- */
static inline int g_pot(const Game *g) { return g->c[0] + g->c[1]; }
static inline int g_maxr(const Game *g) { return g->r[0] > g->r[1] ? g->r[0] : g->r[1]; }
static inline int g_size(const Game *g) { return g->stage < 2 ? SMALL_BET : BIG_BET; }
static inline int g_tocall(const Game *g, int p) { return g_maxr(g) - g->r[p]; }
static inline int g_can_raise(const Game *g) { return g->nbets < MAX_BETS; }
static inline int g_raise_cost(const Game *g, int p) { return g_tocall(g, p) + g_size(g); }

static inline void g_shuffle(Game *g) {
    int i; for (i = 0; i < 52; i++) g->deck[i] = i;
    for (i = 51; i > 0; i--) { int j = rnd(i + 1), t = g->deck[i]; g->deck[i] = g->deck[j]; g->deck[j] = t; }
}
/* a match against Sophia is always 10 hands and costs a BUY-IN in CASH, paid when it starts: 100, 500 or 1000.
   The buy-in is also the stake: every chip is worth fee/100 money (x1, x5, x10), and card bonuses are multiplied the same way.
   It costs no energy. A tie gives the buy-in back; a loss or walking out keeps it gone. */
#define SOPH_HANDS 10
#define SOPH_N 3
static const int SOPH_FEE[SOPH_N] = {100, 500, 1000};
/* v13.24: the BUY-IN LADDER. A table is open only once you have WON the table below it (tier_* = how many tables are open, see the Game struct). Only a real win counts:
   a tie, a loss, walking out and the free matches at home do not. A win at a table that is not the top open one changes nothing. */
static inline int g_tier_idx(const int *tab, int n, int v) { int i; for (i = 0; i < n; i++) if (tab[i] == v) return i; return -1; }   /* which table a buy-in is (-1 = none) */
static inline void g_tier_win(int *tier, int idx, int n) { if (idx >= 0 && idx + 1 == *tier && *tier < n) (*tier)++; }               /* winning the top open table opens the next one */
static inline int g_soph_open(const Game *g, int idx) { return idx >= 0 && idx < SOPH_N && idx < g->tier_soph; }                   /* is her table number idx (0..2) open? */
static inline int g_mult(int fee) { return fee >= 100 ? fee / 100 : 1; }
#define SOPH_PRIZE_X 5   /* a win also pays a PRIZE of 5 x the buy-in, on top of the net chips and the card bonuses */
static inline int g_prize(int fee) { return fee * SOPH_PRIZE_X; }
static inline int g_can_afford_match(const Game *g, int fee) { return g->cash >= fee; }
static inline int g_can_play(const Game *g) { return g->cash >= SOPH_FEE[0]; }   /* the cheapest buy-in */
/* v12.4: a match at her 3rd-floor table (door or inside her room) also costs 20% ENERGY, on top of the buy-in. Charged when the match starts (walking out never dodges it, a tie
   gives back the buy-in but not the energy). The Baby Milk Bottle waives it like it waives the Exhibition's. The free match at home keeps HOME_ENERGY. */
static const int SOPH_ENERGY_OF[SOPH_N] = {30, 50, 70};   /* v13.25: by table ($100 / $500 / $1000), was a flat 20 */
static inline int g_soph_energy(int fee) { int i; for (i = 0; i < SOPH_N; i++) if (SOPH_FEE[i] == fee) return SOPH_ENERGY_OF[i]; return SOPH_ENERGY_OF[SOPH_N - 1]; }
static inline void g_match_start(Game *g, int fee) {
    int i;
    g->cash -= fee; if (g->cash < 0) g->cash = 0; g->chal_day = g->day;
    g->in_match = 1; g->home = 0; g->mlen = SOPH_HANDS; g->fee = fee; g->hand = 0; g->net = 0; g->style = rnd(3); g->tilt = 0;
    for (i = 0; i < BN_N; i++) g->bn[i] = 0;
    g->over = 1;   /* no hand in progress until g_hand_start */
}
static inline int g_soph_energy_ok(const Game *g, int fee);
static inline void g_energy_spend(Game *g, int n);
/* v12.4: start a hotel match WITH its energy cost. 1 = started, 0 = not enough cash, -1 = not enough energy, -2 = the table is still locked (v13.24). (g_match_start itself charges cash only.) */
static inline int g_soph_start(Game *g, int fee) {
    if (!g_soph_open(g, g_tier_idx(SOPH_FEE, SOPH_N, fee))) return -2;
    if (g->cash < fee) return 0;
    if (!g_soph_energy_ok(g, fee)) return -1;
    g_energy_spend(g, g_soph_energy(fee)); g_match_start(g, fee); g_mt_count(g);
    return 1;
}
/* deal a new hand (shuffles; tests/screenshots may overwrite g->deck afterwards) */
static inline void g_hand_start(Game *g) {
    int sb;
    g->hand++;
    g->button = g->hand == 1 ? rnd(2) : !g->button;
    g_shuffle(g);
    g->stage = 0; g->nbets = 1; g->acted = 0; g->over = 0; g->fold = 0; g->res = 0; g->amt = 0; g->showdown = 0;
    g->sc[0] = g->sc[1] = 0;
    sb = g->button;
    g->c[sb] = g->r[sb] = SB_AMT; g->c[!sb] = g->r[!sb] = BB_AMT;
    g->toact = sb;                     /* heads-up: the button posts the small blind and acts first preflop */
    if (g->tilt > 0) g->tilt--;
}
/* settle the hand, update the match net. Returns 1 */
static inline int g_finish(Game *g) {
    g->over = 1;
    if (g->fold) {
        if (g->fold == 1) { g->res = -1; g->amt = g->c[0]; } else { g->res = 1; g->amt = g->c[1]; }
    } else {
        int a[7], b[7], i;
        g->showdown = 1; g->stage = 4;
        for (i = 0; i < 5; i++) a[i] = b[i] = g->deck[4+i];
        a[5] = g->deck[0]; a[6] = g->deck[1]; b[5] = g->deck[2]; b[6] = g->deck[3];
        g->sc[0] = best7(a); g->sc[1] = best7(b);
        if (g->sc[0] > g->sc[1]) { g->res = 1; g->amt = g->c[1]; }
        else if (g->sc[0] < g->sc[1]) { g->res = -1; g->amt = g->c[0]; }
        else { g->res = 0; g->amt = 0; }
        if (g->res == 1) { int k = bonus_kind(g->sc[0]); if (k >= 0) g->bn[k]++; }   /* bonus: showdown wins only */
    }
    g->net += g->res * g->amt;
    if (g->res == 1 && g->amt >= 24) g->tilt = 3;   /* she's rattled by a big loss */
    return 1;
}
static inline int g_next_street(Game *g) {
    g->stage++;
    if (g->stage >= 4) return g_finish(g);
    g->r[0] = g->r[1] = 0; g->nbets = 0; g->acted = 0; g->toact = !g->button;   /* postflop the non-button acts first */
    return 0;
}
/* apply an action for g->toact. Returns 1 when the hand just ended. */
static inline int g_act(Game *g, int a) {
    int p = g->toact, pay;
    if (g->over) return 0;
    if (a == A_FOLD) { g->fold = p + 1; return g_finish(g); }
    if (a == A_RAISE && g_can_raise(g)) {
        pay = g_tocall(g, p) + g_size(g);
        g->r[p] += pay; g->c[p] += pay; g->nbets++; g->acted = 1; g->toact = !p; return 0;
    }
    pay = g_tocall(g, p); g->r[p] += pay; g->c[p] += pay; g->acted++;   /* call / check (also a capped "raise") */
    if (g->acted >= 2 && g->r[0] == g->r[1]) return g_next_street(g);
    g->toact = !p; return 0;
}

/* ---------- her AI ---------- */
/* equity (win chance, ties = half) of 'hole' against a random opponent hand, over nb known board cards */
static inline float equity(const int *hole, const int *board, int nb, int samples) {
    int used[52] = {0}, unk[52], nu = 0, i, s, need = 2 + (5 - nb); float w = 0;
    used[hole[0]] = used[hole[1]] = 1; for (i = 0; i < nb; i++) used[board[i]] = 1;
    for (i = 0; i < 52; i++) if (!used[i]) unk[nu++] = i;
    for (s = 0; s < samples; s++) {
        int a[7], b[7], sa, sb;
        for (i = 0; i < need; i++) { int j = i + rnd(nu - i), t = unk[i]; unk[i] = unk[j]; unk[j] = t; }
        a[0] = hole[0]; a[1] = hole[1]; b[0] = unk[0]; b[1] = unk[1];
        for (i = 0; i < nb; i++) a[2+i] = b[2+i] = board[i];
        for (i = nb; i < 5; i++) a[2+i] = b[2+i] = unk[2 + i - nb];
        sa = best7(a); sb = best7(b);
        w += sa > sb ? 1.0f : sa == sb ? 0.5f : 0.0f;
    }
    return w / (float)samples;
}
/* preflop equity is cached per hand class (rank pair + suited), computed on first use */
static inline float pre_equity(const int *hole) {
    static float cache[338]; static int init = 0;
    int r0 = hole[0] % 13, r1 = hole[1] % 13, hi = r0 > r1 ? r0 : r1, lo = r0 > r1 ? r1 : r0, su = hole[0] / 13 == hole[1] / 13, k;
    if (!init) { int i; for (i = 0; i < 338; i++) cache[i] = -1.0f; init = 1; }
    k = (hi * 13 + lo) + su * 169;
    if (cache[k] < 0) {
        int h[2], b[1] = {0};
        h[0] = hi;                          /* a representative hand of the class: first card is a spade */
        h[1] = su ? lo : 13 + lo;           /* suited = also a spade, otherwise a heart */
        cache[k] = equity(h, b, 0, 1500);
    }
    return cache[k];
}
/* v13.25: the prize matches pay 4x, so every CPU is harder: Sophia and the boss think with more samples, less noise and a sharper call; the Exhibition seats (multi.h) get the same kind of step */
#define AI_SAMPLES 500
#define AI_NOISE 0.07f          /* was 0.12 */
#define AI_CALL_MARGIN 0.045f   /* was 0.03 */
typedef struct { float agg, bluff, tight; } Pers;
static inline Pers ai_pers(const Game *g) {
    static const float A[3] = {0.00f, 0.03f, 0.06f}, B[3] = {0.08f, 0.12f, 0.16f}, T[3] = {0.02f, 0.00f, 0.01f};
    int s = g->style % 3; Pers p; p.agg = A[s]; p.bluff = B[s]; p.tight = T[s];
    if (g->tilt > 0) { p.agg += 0.04f; p.bluff *= 1.5f; }   /* flustered after a big loss: looser and more aggressive */
    return p;
}
/* her decision (she is player 1). Uses only what she can see: her cards, the board, the betting. */
static inline int ai_decide_with(const Game *g, Pers pe) {
    int hole[2], board[5], nb = g->stage == 0 ? 0 : g->stage + 2, i, tocall = g_tocall(g, 1), pot = g_pot(g), aggr;
    float e, odds;
    hole[0] = g->deck[2]; hole[1] = g->deck[3]; for (i = 0; i < nb; i++) board[i] = g->deck[4+i];
    e = nb == 0 ? pre_equity(hole) : equity(hole, board, nb, AI_SAMPLES);
    aggr = g->nbets - (g->stage == 0 ? 1 : 0);                 /* bets/raises in this round (the blind is not aggression) */
    if (tocall > 0 && aggr > 0) e -= 0.045f * (float)aggr;    /* a betting opponent has a better-than-random hand */
    e += (frnd() - 0.5f) * AI_NOISE;                           /* noise so she isn't a machine (v13.25: less of it: a harder opponent) */
    if (tocall == 0) {
        if (e > 0.88f && frnd() < 0.20f) return A_CALL;        /* occasional slow-play */
        if (g_can_raise(g) && e > 0.60f - pe.agg) return A_RAISE;
        if (g_can_raise(g) && g->stage > 0 && e < 0.50f && frnd() < pe.bluff) return A_RAISE;   /* bluff */
        return A_CALL;
    }
    odds = (float)tocall / (float)(pot + tocall);
    if (g_can_raise(g) && e > 0.70f - pe.agg && !(e < 0.82f && frnd() < 0.15f)) return A_RAISE;
    if (g_can_raise(g) && e > 0.40f && frnd() < pe.bluff * 0.4f) return A_RAISE;   /* semi-bluff raise */
    if (e > odds + AI_CALL_MARGIN + pe.tight) return A_CALL;
    return A_FOLD;
}
static inline int ai_decide(const Game *g) { return ai_decide_with(g, ai_pers(g)); }

/* ---------- romance (v6.2): the ring, the room upgrade, moving in, gifts and the romance bar ----------
   Story: get 20 wins over her (hotel matches and the boss match), buy the ring in the BLACK MARKET of the online store (it opens after the 20th win), beat her at the Exhibition (story = ST_NAMED, you have her floor key card again) and PROPOSE at her door.
   She accepts the ring and asks if you want her to live with you. YES: she visits your room and demands a bigger one (RS_VISIT -> RS_UPG), the desk then sells the upgrade (ROOM_UP_COST,
   rent 300). Upgraded (RS_READY): ask her at her door and she moves in (RS_LIVING). NO (RS_NO): no upgrade, she stays on the 3rd floor, nothing is unlocked, but you can still ask her to move in later.
   Living with you: the 3rd floor is closed, you knock on her bedroom door in your living room. There the romance bar, one gift a day and free matches (10 hands +5%, 20 hands +10%, 10% energy, no money, no drink) are available. */
enum { RS_NONE, RS_VISIT, RS_UPG, RS_READY, RS_NO, RS_LIVING, RS_N };
#define ROOM_UP1_COST 5000   /* v9.3: upgrade 1 (room level 0 -> 1: the computer appears) */
#define ROOM_UP_COST 10000   /* v9.3: upgrade 2 (level 1 -> 2: the Sophia flow, her bedroom door) */
#define ROOM_UP3_COST 20000  /* v13.2: upgrade 3 (level 2 -> 3: the playing room behind a new door in the living room) */
#define ROOM_LVL_MAX 3       /* v13.2: the last room level */
#define ROM_LVLS 5   /* v11.6: five romance levels (were 3); every unlock that waited for a full level 3 now waits for a full level 5 */
/* v11.6: each level is harder than the one before: a gift / chat / win adds only this percent of its value to the bar (at least 1 point). Level 1 is as before. */
static const int ROM_SCALE[ROM_LVLS] = {100, 90, 75, 60, 50};
static inline int g_rom_eff(const Game *g, int p) { int l = g->rom_lvl < 1 ? 1 : g->rom_lvl > ROM_LVLS ? ROM_LVLS : g->rom_lvl, e; if (p <= 0) return 0; e = p * ROM_SCALE[l - 1] / 100; return e < 1 ? 1 : e; }
#define ROM_FLOWER 10        /* percent of the bar */
#define ROM_STACK  20
#define ROM_WIN10   5
#define ROM_WIN20  10
#define HOME_ENERGY 10
enum { SH_FLOWER, SH_STACK, SH_PILL, SH_RING, SH_PUMP, SH_MILK, SH_LOTION, SH_DECK, SH_YOGA, SH_GOLD, SH_DIAMOND, SH_TOP, SH_COW, SH_INJECT, SH_N };   /* the pump and the milk inducer pill (v6.5) only appear in the store after the day-8 scene. v13.17: the Super milk drug (v8.2) is gone */
/* v13.27: the diamond ring 60000 (was 50000) and every outfit doubled: yoga 18000 (was 9000), designer top 21000 (was 10500), cow print 24000 (was 12000). */
static const int SH_PRICE[SH_N] = {750, 3000, 15000, 12000, 1500, 2250, 900, 1800, 18000, 18000, 60000, 21000, 24000, 90000};   /* v13.26: every item 3x (flower 750, money stack 3000, pump 1500, milk pill 2250, lotion 900, pink deck 1800, yoga 9000, gold bar 18000, designer top 10500, cow print 12000, Mommy Milk Injection 90000) EXCEPT the pill (15000), the ruby ring (12000) and the diamond ring (50000), which keep their price. Older prices: */   /* v12.2: pill 15000 (was 10000), milk pill 750 (was 500), yoga 3000 (was 1500), designer top 3500 (was 2500), cow print 4000 (was 3000: the dearest outfit). v8.0: flower and money stack halved. v8.2: body lotion, pink card deck, yoga outfit, gold bar, diamond ring */
enum { GF_FLOWER, GF_STACK, GF_PILL, GF_PUMP, GF_MILK, GF_LOTION, GF_DECK, GF_YOGA, GF_GOLD, GF_TOP, GF_COW, GF_INJECT, GF_N };
/* v8.2: what a gift adds to the romance bar (percent). The more a gift costs per percent, the more days it saves (only one gift counts per day). */
#define ROM_LOTION 12
#define ROM_DECK   15
#define ROM_YOGA   0    /* v11.3: the three outfits give NO romance any more (they were +25 / +30 / +35); they only unlock at max romance (g_outfit_unlocked) */
#define ROM_TOP    0
#define ROM_COW    0
#define ROM_GOLD   50
static inline int g_gift_gain(int kind) { return kind == GF_FLOWER ? ROM_FLOWER : kind == GF_STACK ? ROM_STACK : kind == GF_LOTION ? ROM_LOTION : kind == GF_DECK ? ROM_DECK : kind == GF_YOGA ? ROM_YOGA : kind == GF_TOP ? ROM_TOP : kind == GF_COW ? ROM_COW : kind == GF_GOLD ? ROM_GOLD : 0; }
/* v12.2: the breast pump wears out. Every bottle it makes (PUMP MILK, ASK FOR MILK, or a milk pill that fills the gauge before the wedding) uses it once; a pump makes PUMP_MIN..PUMP_MAX bottles (never fewer than 9),
   then the NEXT time you ask she tells you it is broken (no bottle, nothing used up). Only then the store lists a new pump (pump_dead); you hand the new one over from her give page. */
#define PUMP_MIN 9
#define PUMP_MAX 15
static inline int g_pump_roll(void) { return PUMP_MIN + rnd(PUMP_MAX - PUMP_MIN + 1); }
static inline int g_pump_wear(Game *g) {   /* 0 = the pump works (one use counted), 14 = it is worn out: she tells you (pump_dead = 1), the caller makes no bottle */
    if (g->pump_life <= 0) { g->pump_life = g_pump_roll(); g->pump_used = 0; g->pump_dead = 0; }   /* a pump from an older save (or a test fixture): the life is rolled now */
    if (g->pump_dead || g->pump_used >= g->pump_life) { g->pump_dead = 1; return 14; }
    g->pump_used++; return 0;
}
#define MILK_WAIT 2        /* days between the first milk pill and her "even more stuffy" scene */
#define MILK_STEP 25       /* v13.17: one milk pill fills 25% of the bottle gauge: 4 pills make a bottle (v7.6 - v13.16: 50% / 2 pills; before that 10% / 10 pills) */
#define MILK_DAYS 2        /* a Baby Milk Bottle stops the energy from dropping for this many days (today and tomorrow) */
/* v7.7: CHAT and TEASE in her room. CHAT is there once she lives with you (a chat can fail; a good one gives CHAT_ROM % romance, at most CHAT_DAY_MAX good ones count per day).
   TEASE exists only after the day-8 scene and never gives romance; she always throws you out afterwards. The milk topics of TEASE open with the first bottle (milk_st 4). */
#define CHAT_ROM       2    /* percent of the bar for a chat that went well */
#define CHAT_FAIL_PCT  25   /* chance (percent) that a chat goes badly: she snaps, no romance */
#define CHAT_DAY_MAX   4    /* good chats per day that still fill the bar (v13.10: never reached any more, CHAT_LIMIT is lower) */
#define CHAT_LIMIT     3    /* v13.10: chats with her per day (good or bad). After the last one she says she has talked enough, leaves the living room for her bedroom and stays there for the rest of the day; CHAT answers with her refusal until the next day */
/* v13.41: CHOICE CHATS. She asks, you pick a TONE (warm / playful / blunt); her mood of the day decides how it lands. Each tone is good in one mood, so-so in the next and bad in the third (a Latin square: no tone always wins).
   good = CM_GOOD points, so-so = CM_NEUTRAL, bad = 0, scaled by the romance level with proper rounding (the old chat gave +2 and lost half of it to integer rounding from level 2 on). */
enum { MOOD_TENDER, MOOD_TEASING, MOOD_PRICKLY, MOOD_N };
enum { TONE_WARM, TONE_PLAYFUL, TONE_BLUNT, TONE_N };
enum { CR_BAD, CR_NEUTRAL, CR_GOOD };
#define CM_GOOD     3
#define CM_NEUTRAL  1
#define CM_FLAGS    12   /* how many things she can remember (bits of cm_flags) */
#define TASTE_DAYS  4    /* a liked / disliked gift stays so for this many days after she told you */
static inline int g_mood(const Game *g, int day) { unsigned x = (unsigned)day * 2654435761u + (unsigned)g->career * 40503u + 12345u; x ^= x >> 15; x *= 2246822519u; x ^= x >> 13; return (int)(x % MOOD_N); }   /* the same all day, no random numbers: a loaded game shows the same mood */
static inline int g_tone_result(int mood, int tone) { int d = ((tone - mood) % TONE_N + TONE_N) % TONE_N; return d == 0 ? CR_GOOD : d == 1 ? CR_NEUTRAL : CR_BAD; }
static inline int g_cm_gain(const Game *g, int res) {
    int l = g->rom_lvl < 1 ? 1 : g->rom_lvl > ROM_LVLS ? ROM_LVLS : g->rom_lvl, e;
    if (res == CR_NEUTRAL) return CM_NEUTRAL;
    if (res != CR_GOOD) return 0;
    e = (CM_GOOD * ROM_SCALE[l - 1] + 50) / 100; return e < 1 ? 1 : e;
}
static inline int g_cm_has(const Game *g, int f) { return f >= 0 && f < CM_FLAGS && (g->cm_flags >> f & 1); }
static inline void g_cm_set(Game *g, int f) { if (f >= 0 && f < CM_FLAGS) { g->cm_flags |= 1 << f; g->cm_day = g->day; } }
static inline int g_cm_ready(const Game *g, int f) { return g_cm_has(g, f) && !(g->cm_used >> f & 1) && g->cm_day < g->day; }   /* a memory she can bring up now: made on an earlier day, not brought up yet */
static inline void g_cm_use(Game *g, int f) { if (f >= 0 && f < CM_FLAGS) g->cm_used |= 1 << f; }
static inline int g_taste_like_on(const Game *g, int kind) { return g->tst_like == kind + 1 && g->day <= g->tst_like_day; }
static inline int g_taste_dis_on(const Game *g, int kind) { return g->tst_dis == kind + 1 && g->day <= g->tst_dis_day; }
static inline int g_gift_taste(const Game *g, int kind) { return g_taste_like_on(g, kind) ? 1 : g_taste_dis_on(g, kind) ? -1 : 0; }   /* +1 she wants it now (x2), -1 she is tired of it (x0.5), 0 normal */
static inline void g_taste_set(Game *g, int like_kind, int dis_kind) {   /* like_kind / dis_kind = a GF_ kind + 1, 0 = leave alone */
    if (like_kind > 0) { g->tst_like = like_kind; g->tst_like_day = g->day + TASTE_DAYS; if (g->tst_dis == like_kind) g->tst_dis = 0; }
    if (dis_kind > 0) { g->tst_dis = dis_kind; g->tst_dis_day = g->day + TASTE_DAYS; if (g->tst_like == dis_kind) g->tst_like = 0; }
}
static inline int g_chat_open(const Game *g) { return g->rs == RS_LIVING; }
static inline int g_tease_open(const Game *g) { return g->rs == RS_LIVING && g->pill_seen; }
static inline int g_tease_milk_open(const Game *g) { return g->rs == RS_LIVING && g->pill_seen && g->milk_st >= 4; }
static inline int g_rom_on(const Game *g) { return g->rs == RS_LIVING; }                   /* she lives with you: the bar, the gifts and the home matches exist */
static inline int g_rom_full(const Game *g) { return g->rom_lvl >= ROM_LVLS && g->rom_pct >= 100; }
/* v11.3: the outfits (yoga, designer top, cow print) are for sale, giftable and wearable only once she lives with you and the romance bar is FULL at the last level (the same moment the beauty pill unlocks).
   They give no romance, do not use the one gift a day and are not blocked by a full bar. A game that already gave an outfit keeps it (the *_given flags stay). */
static inline int g_pink_cards(const Game *g) { return g->rs == RS_LIVING && g->deck_given; }   /* v11.6: pink card backs at Sophia's table only once she lives with you AND you gave her the pink deck */
static inline int g_outfit_unlocked(const Game *g) { return g->rs == RS_LIVING && g_rom_full(g); }
/* v13.8: the designer top and the cow outfit (not yoga) are also tied to MAMA mode: they are listed in the store and giftable only while the name is MAMA (married and call == 1, the same test as g_mama,
   written out here because g_mama is declared further down). Switching back to SOPHIA hides them again; an outfit she already owns stays in her wardrobe; stock you already bought stays in the inventory. No save change. */
static inline int g_outfit_mama(const Game *g) { return g->rs == RS_LIVING && g->married && g->call == 1; }
static inline int g_outfit_ok(const Game *g, int mama_only) { return g_outfit_unlocked(g) && (!mama_only || g_outfit_mama(g)); }
static inline int g_room_lvl(const Game *g) { return g->rs == RS_LIVING && g->room_up < 2 ? 2 : g->room_up; }   /* v9.3: the room picture / map in use: 0 base room, 1 upgrade 1 (lamp, computer), 2 upgrade 2 (her door); level 2 is also used once she lives here */
static inline int g_computer(const Game *g) { return g_room_lvl(g) >= 1; }   /* v9.3: the computer (online store) exists only from upgrade 1 on */
static inline int g_upgrade_cost(const Game *g) { return g->room_up == 0 ? ROOM_UP1_COST : g->room_up == 1 ? ROOM_UP_COST : ROOM_UP3_COST; }   /* the price of the NEXT level */
/* v9.3: upgrade 1 is on offer at the desk from the moment the shirt is paid for (story >= ST_HOME); upgrade 2 once she has been asked to live with you (YES = RS_UPG, NOT NOW = RS_NO) and level 1 is bought */
static inline int g_job_open(const Game *g) { return !g->job && g->story >= ST_FIRST; }   /* v13.47: the cashier job is on offer at the desk (main.c also wants you to have unpacked) */
static inline int g_upgrade_avail(const Game *g) { return (g->room_up == 0 && g->story >= ST_HOME) || (g->room_up == 1 && (g->rs == RS_UPG || g->rs == RS_NO)) || g->room_up == 2; }   /* v13.2: upgrade 3 is on offer as soon as level 2 is bought (with or without her living here) */
static inline int g_can_propose(const Game *g) { return g->story >= ST_NAMED && g->ring && g->rs == RS_NONE; }
static inline int g_can_askmove(const Game *g) { return g->story >= ST_NAMED && (g->rs == RS_UPG || g->rs == RS_READY || g->rs == RS_NO); }   /* v9.3: she moves in only into the level-2 room (g_move_ok); otherwise she sends you off to upgrade first */
static inline int g_move_ok(const Game *g) { return g_can_askmove(g) && g->room_up >= 2; }
static inline int g_floor3_open(const Game *g) { return g->rs != RS_LIVING; }
static inline int g_pay_online(Game *g, int price) {   /* the online store: cash first, then the bank. 0 ok, 1 not enough */
    int c;
    if ((long long)g->cash + g->bank < price) return 1;
    c = g->cash < price ? g->cash : price; g->cash -= c; g->bank -= price - c; return 0;
}
static inline int g_life_price(const Game *g) { return g->life_tier >= LIFE_N ? 0 : LIFE_PRICE[g->life_tier]; }   /* v13.30: the price of the NEXT upgrade (0 = all five bought) */
static inline int g_life_buy(Game *g) {   /* v13.30: buy the next energy bar upgrade. 0 ok, 1 not enough money (cash + bank), 2 all five already bought. The new points start EMPTY (energy stays as it was). */
    if (g->life_tier >= LIFE_N) return 2;
    if (g_pay_online(g, LIFE_PRICE[g->life_tier])) return 1;
    g->life_tier++; return 0;
}
/* v13.33: FRIDGE upgrades (LIFESTYLE tab) and the BACKPACK. The fridge holds FRIDGE_BASE (20) sodas + energy drinks together, plus STOR_ADD of every upgrade (+20 +30 +40 +50 +60 = 220 in all).
   A save that holds MORE than the cap (from before this version) keeps all of it; only putting more in is refused. The baby bottle is not counted. */
static const int STOR_ADD[STOR_N] = {20, 30, 40, 50, 60};
static const int STOR_PRICE[STOR_N] = {3000, 6000, 9000, 12000, 15000};   /* cash first, then the bank */
static inline int g_fridge_cap(const Game *g) { int t = g->stor_tier, i, c = FRIDGE_BASE; if (t < 0) t = 0; if (t > STOR_N) t = STOR_N; for (i = 0; i < t; i++) c += STOR_ADD[i]; return c; }
static inline int g_fridge_n(const Game *g) { return g->soda + g->monster; }
static inline int g_bp_n(const Game *g) { return g->bp_soda + g->bp_monster; }
static inline int g_stor_price(const Game *g) { return g->stor_tier >= STOR_N ? 0 : STOR_PRICE[g->stor_tier]; }   /* the NEXT upgrade (0 = all five bought) */
static inline int g_stor_buy(Game *g) {   /* 0 ok, 1 not enough money (cash + bank), 2 all five already bought */
    if (g->stor_tier >= STOR_N) return 2;
    if (g_pay_online(g, STOR_PRICE[g->stor_tier])) return 1;
    g->stor_tier++; return 0;
}
/* fridge <-> backpack (kind 0 soda, 1 energy drink). g_pack: fridge -> backpack, 0 ok, 1 none in the fridge, 2 backpack full. g_unpack: backpack -> fridge, 0 ok, 1 none in the backpack, 2 fridge full. */
static inline int g_pack(Game *g, int kind) {
    int *f = kind ? &g->monster : &g->soda, *b = kind ? &g->bp_monster : &g->bp_soda;
    if (*f <= 0) return 1;
    if (g_bp_n(g) >= BP_CAP) return 2;
    (*f)--; (*b)++; return 0;
}
static inline int g_unpack(Game *g, int kind) {
    int *f = kind ? &g->monster : &g->soda, *b = kind ? &g->bp_monster : &g->bp_soda;
    if (*b <= 0) return 1;
    if (g_fridge_n(g) >= g_fridge_cap(g)) return 2;
    (*b)--; (*f)++; return 0;
}
/* v10.0: the BLACK MARKET tab (ring, pills) of the online store exists after SW_GOAL wins over her. A game that already bought the ring or is past the proposal (rs != RS_NONE) keeps it. */
static inline int g_bm_open(const Game *g) { return g->sw_wins >= SW_GOAL || g->ring || g->rs != RS_NONE; }
/* v11.0: FRIENDSHIP gauge (blue hearts). fr_wins = wins over Sophia at her hotel tables since the boss win (the boss win itself does not count, so the bar starts at zero): FR_GOAL (20) wins fill it.
   Nothing else fills it (it is separate from sw_wins, the black-market counter). Tier 1..4 = 0-4, 5-9, 10-14, 15-19 wins; tier 5 = the full bar (20 wins). From the boss win on (story >= ST_NAMED) she lets you into her room by day (g_visit_ok). */
#define FR_GOAL 20
#define FR_TIERS 5
static inline int g_fr_wins(const Game *g) { return g->fr_wins < 0 ? 0 : g->fr_wins > FR_GOAL ? FR_GOAL : g->fr_wins; }
static inline int g_fr_pct(const Game *g) { return g_fr_wins(g) * 100 / FR_GOAL; }
static inline int g_fr_tier(const Game *g) { int t = 1 + g_fr_wins(g) / 5; return g_fr_wins(g) >= FR_GOAL ? FR_TIERS : t > FR_TIERS - 1 ? FR_TIERS - 1 : t; }   /* 0-4 > 1, 5-9 > 2, 10-14 > 3, 15-19 > 4, 20 (full) > 5 */
static inline int g_fr_full(const Game *g) { return g_fr_wins(g) >= FR_GOAL; }
static inline int g_visit_ok(const Game *g) { return g->story >= ST_NAMED && g_floor3_open(g) && !g_night(g); }
/* v10.0: the ITEMS tab (gifts, pump) exists only once she lives with you; before that the store shows the STOCKS tab only */
static inline int g_items_open(const Game *g) { return g->rs == RS_LIVING; }
static inline int g_shop_black(int item) { return item == SH_RING || item == SH_PILL || item == SH_MILK || item == SH_INJECT; }
static inline int g_shop_avail(const Game *g, int item) {   /* the pump and the milk pill are listed only after the day-8 scene */
    if (g_shop_black(item) ? !g_bm_open(g) : !g_items_open(g)) return 0;
    if (item == SH_YOGA || item == SH_TOP || item == SH_COW) return g_outfit_ok(g, item != SH_YOGA);   /* v11.3; v13.8: top and cow also need MAMA mode */
    if (item == SH_MILK && g->injected) return 0;   /* v12.3: she does not need it any more */
    return (item == SH_PUMP || item == SH_MILK || item == SH_INJECT) ? g->pill_seen : 1;
}
/* v10.0: a one-time item that is already bought is not listed any more (it used to show as SOLD OUT) */
static inline int g_shop_once_done(const Game *g, int item) { return (item == SH_RING && g->ring) || (item == SH_PILL && g->pill) || (item == SH_PUMP && (g->pump || (g->milk_st >= 3 && !g->pump_dead))) || (item == SH_DIAMOND && g->dring) || (item == SH_INJECT && (g->inj || g->injected)); }
static inline int g_shop_buy(Game *g, int item) {   /* 0 bought, 1 not enough money, 2 sold out (the ring, the pill and the pump are one time), 3 stock full */
    if (item < 0 || item >= SH_N || !g_shop_avail(g, item)) return 1;
    if (item == SH_PUMP && (g->pump || (g->milk_st >= 3 && !g->pump_dead))) return 2;
    if (item == SH_MILK && g->mpill >= INV_CAP) return 3;
    if (item == SH_RING && g->ring) return 2;
    if (item == SH_PILL && g->pill) return 2;
    if (item == SH_INJECT && (g->inj || g->injected)) return 2;   /* v12.3: one time */
    if (item == SH_FLOWER && g->flower >= INV_CAP) return 3;
    if (item == SH_STACK && g->stack >= INV_CAP) return 3;
    if (item == SH_DIAMOND && g->dring) return 2;
    if (item == SH_LOTION && g->lotion >= INV_CAP) return 3;
    if (item == SH_DECK && g->pdeck >= INV_CAP) return 3;
    if (item == SH_YOGA && g->yoga >= INV_CAP) return 3;
    if (item == SH_TOP && g->top >= INV_CAP) return 3;
    if (item == SH_COW && g->cow >= INV_CAP) return 3;
    if (item == SH_GOLD && g->gold >= INV_CAP) return 3;
    if (g_pay_online(g, SH_PRICE[item])) return 1;
    if (item == SH_FLOWER) g->flower++; else if (item == SH_STACK) g->stack++; else if (item == SH_PILL) g->pill = 1; else if (item == SH_PUMP) g->pump = 1; else if (item == SH_MILK) g->mpill++;
    else if (item == SH_LOTION) g->lotion++; else if (item == SH_DECK) g->pdeck++; else if (item == SH_YOGA) g->yoga++; else if (item == SH_TOP) g->top++; else if (item == SH_COW) g->cow++; else if (item == SH_GOLD) g->gold++;
    else if (item == SH_DIAMOND) g->dring = 1; else if (item == SH_INJECT) g->inj = 1; else g->ring = 1;
    return 0;
}

/* v7.8 STOCKS. The price of a company on a day is a pure function of (seed, company, day): a slow trend (a new random knot every 9 days, smoothly joined)
   plus a daily jitter. Nothing but the seed is saved, so loading a save never re-rolls the market. v13.15: the prices are HIGH now: every price stays between
   $3,000 and $5,000 (the largest swing is base x (1 +- amp%)): APPLE 3400 +-9% = 3094..3706, GOOGLE 3600 +-14% = 3096..4104, SONY 3800 +-15% = 3230..4370,
   OPENAI 4000 +-20% = 3200..4800, NVIDIA 4200 +-18% = 3444..4956, SPACEX 4500 +-11% = 4005..4995 (the dearest). A day only moves on when you save at the bed (g_advance). */
#define STK_MIN_PRICE 3000   /* v13.15: no price is ever at or below this ... */
#define STK_MAX_PRICE 5000   /* ... or above this (tests check every company, every day, every seed) */
static const int STK_BASE[STK_N] = {4200, 3600, 4000, 3400, 3800, 4500};   /* NVIDIA, GOOGLE, OPENAI, APPLE, SONY, SPACEX (same order as before: SPACEX is still the dearest, APPLE the cheapest) */
static const int STK_AMP[STK_N]  = {  18,   14,   20,    9,   15,   11};   /* percent: the most a price can be above or below its base */
static inline unsigned stk_h(unsigned a, unsigned b, unsigned c) {
    unsigned x = a * 0x9E3779B1u ^ (b + 0x7F4A7C15u) * 0x85EBCA6Bu ^ (c + 1u) * 0xC2B2AE35u;
    x ^= x >> 15; x *= 0x2C1B3C6Du; x ^= x >> 12; x *= 0x297A2D39u; x ^= x >> 15; return x;
}
static inline int stk_n(unsigned seed, int s, int k) { return (int)(stk_h(seed, (unsigned)s, (unsigned)k) % 2001u) - 1000; }   /* -1000 .. 1000 */
/* v10.5: the price seed of a day: the career seed, or the newest reshuffle that starts on or before that day (mrw_day[] is ascending) */
static inline unsigned stk_seed(const Game *g, int day) {
    unsigned s = g->mseed ? (unsigned)g->mseed : 20260101u; int i, n = g->mrw_n < MRW_N ? g->mrw_n : MRW_N;
    for (i = 0; i < n; i++) if (day >= g->mrw_day[i]) s = (unsigned)g->mrw_salt[i];
    return s;
}
static inline int stk_price(const Game *g, int s, int day) {
    unsigned seed = stk_seed(g, day); int d = day < 1 ? 1 : day, k = d / 9, f = d % 9, t, sm, a, b, trend, jit, fx;
    if (s < 0 || s >= STK_N) return 0;
    a = stk_n(seed, s, k); b = stk_n(seed, s, k + 1);
    t = f * 1000 / 9; sm = (int)((long long)t * t * (3000 - 2 * t) / 1000000000LL);   /* smoothstep 0..1000 */
    trend = a + (b - a) * sm / 1000; jit = stk_n(seed, s + 16, d);
    fx = (700 * trend + 300 * jit) / 1000;                                       /* -1000 .. 1000 */
    { int p = STK_BASE[s] + (int)((long long)STK_BASE[s] * STK_AMP[s] * fx / 100000LL); return p < 1 ? 1 : p; }
}
static inline int stk_now(const Game *g, int s) { return stk_price(g, s, g->day); }
static inline int stk_change(const Game *g, int s) { return g->day <= 1 ? 0 : stk_now(g, s) - stk_price(g, s, g->day - 1); }   /* against yesterday */
/* buy / sell ONE share at today's price. Buy pays cash first, then the bank. Codes: 0 done, 1 not enough money (buy) / none owned (sell), 3 at the share cap (buy) / the cash would pass the cap (sell) */
static inline int g_stk_buy(Game *g, int s) {
    if (s < 0 || s >= STK_N) return 1;
    if (g->stk[s] >= STK_CAP) return 3;
    if (g_pay_online(g, stk_now(g, s))) return 1;
    g->stk[s]++; return 0;
}
static inline int g_stk_sell(Game *g, int s) {
    int p; if (s < 0 || s >= STK_N || g->stk[s] <= 0) return 1;
    p = stk_now(g, s); if ((long long)g->fd + p > MONEY_CAP) return 3;   /* v13.39: the money goes to the FIXED DEPOSIT, not to your pocket */
    g->stk[s]--; g->fd += p; return 0;
}
static inline long long g_stk_value(const Game *g) { long long v = 0; int s; for (s = 0; s < STK_N; s++) v += (long long)g->stk[s] * stk_now(g, s); return v; }
static inline int g_upgrade_buy(Game *g) {   /* the desk: cash only (like the rent). 0 ok, 1 not enough cash, 2 not available */
    int c;
    if (!g_upgrade_avail(g)) return 2;
    c = g_upgrade_cost(g);
    if (g->cash < c) return 1;
    g->cash -= c; g->room_up++;
    if (g->room_up == 2) g->rs = RS_READY;   /* upgrade 2 opens "ask her to move in"; upgrade 1 changes nothing in the story */
    return 0;
}
static inline void g_rom_bump(Game *g, int p) {   /* the bar fills by p points; reaching 100 starts the next level at 0 (no carry); the last level stays full */
    if (g->rom_lvl < 1) g->rom_lvl = 1;
    g->rom_pct += p;
    if (g->rom_pct >= 100) { if (g->rom_lvl < ROM_LVLS) { g->rom_lvl++; g->rom_pct = 0; } else g->rom_pct = 100; }
}
static inline void g_rom_add(Game *g, int p) { g_rom_bump(g, g_rom_eff(g, p)); }   /* v11.6: p is the full value; the level scales it (g_rom_eff) */
static inline int g_cm_apply(Game *g, int res) { int p = g_cm_gain(g, res); if (p <= 0 || g_rom_full(g)) return 0; g_rom_bump(g, p); return p; }   /* v13.41: points added to the bar by a choice chat (0 = none) */
static inline int g_gifted_today(const Game *g) { return g->gift_day == g->day; }
static inline int g_gift_is_outfit(int kind) { return kind == GF_YOGA || kind == GF_TOP || kind == GF_COW; }   /* v11.3 */
static inline int g_gift_stock(const Game *g, int kind) { return kind == GF_FLOWER ? g->flower : kind == GF_STACK ? g->stack : kind == GF_PUMP ? g->pump : kind == GF_MILK ? g->mpill : kind == GF_LOTION ? g->lotion : kind == GF_DECK ? g->pdeck : kind == GF_YOGA ? g->yoga : kind == GF_TOP ? g->top : kind == GF_COW ? g->cow : kind == GF_GOLD ? g->gold : kind == GF_INJECT ? g->inj : (g->pill && !g->pill_given); }
/* v13.17: the SUPER MILK DRUG (v8.2) was removed: no store item, no gift, no 2-day full gauge, no two asks a day, no pill block. ASK FOR MILK now exists only after the Mommy Milk Injection.
   The save fields sdrug / sd_day / ask_day / ask_n stay in the struct (so no save version changes) but are unused: load_game() sets them to 0. */
static inline int g_asks_left(const Game *g) { return g->injected && g->inj_day != g->day ? 1 : 0; }   /* v13.17: only the injection gives an ask (one milk a day) */
static inline int g_inj_free(const Game *g) { return g->injected && g->inj_day != g->day; }   /* v12.3: she has not given milk today (ask / pump / breastfeed: one of them a day) */
static inline int g_milk_gauge_pct(const Game *g) { return g->milk_pct; }   /* what the gauge shows (v13.17: the Super drug no longer keeps it full) */
/* v6.5: the pump and the milk inducer pill are NOT gifts of the day: they ignore the one-gift-a-day rule (and do not use it up) and still work when her heart is full.
   The milk pill: the first one starts the 2-day wait (milk_st 1), nothing more can be given until her \"even more stuffy\" scene (2) and the pump (3); then each pill is +10% on the bottle gauge and a full gauge
   becomes a Baby Milk Bottle at once (the gauge starts again at 0). Codes: 0 given, 1 none in stock, 2 already gave one today, 3 the pill is not allowed yet, 4 her heart is full already,
   5 the first milk pill is still working (wait), 6 she needs the pump first, 7 not now (nothing to do with it yet), 8 the bottle stock is full, 14 (v12.2) the pump is broken and this pill would have filled the gauge */
static inline int g_milk_gift(Game *g, int kind) {
    if (!g->pill_seen) return 7;
    if (kind == GF_MILK && g->injected) return 16;   /* v12.3: she does not need a pill any more */
    if (kind == GF_PUMP) {
        if (g->milk_st >= 3) {   /* v12.2: the new pump for a broken one (she already told you): the gauge stays as it is */
            if (!g->pump_dead || g->pump <= 0) return 7;
            g->pump = 0; g->pump_life = g_pump_roll(); g->pump_used = 0; g->pump_dead = 0; return 0;
        }
        if (g->milk_st != 2) return 7;
        g->pump = 0; g->milk_st = 3; g->milk_pct = 0; g->pump_life = g_pump_roll(); g->pump_used = 0; g->pump_dead = 0; return 0;
    }
    if (g->milk_st == 0) { g->mpill--; g->milk_st = 1; g->milk_day = g->day; return 0; }
    if (g->milk_st == 1) return 5;
    if (g->milk_st == 2) return 6;
    /* v13.26: a full gauge STAYS full for everybody (before and after the wedding): there is no automatic pump scene any more. You ask her for the milk (ASK FOR MILK, or PUMP MILK once married);
       if you never do, she puts the bottle in the fridge by herself the next morning (g_fridge_morning). The pump is used when the bottle is made, not by the pill. */
    if (g->milk_pct >= 100) return 11;
    g->mpill--; g->milk_pct += MILK_STEP; if (g->milk_pct > 100) g->milk_pct = 100;
    return 0;
}
/* ASK FOR MILK (only after the Mommy Milk Injection, v13.17): two Baby Milk Bottles, one milk a day. 0 got the bottles, 1 not available, 2 today's milk is used, 8 the bottle stock is full, 14 the pump is broken */
static inline int g_ask_milk(Game *g) {
    if (g->injected) {   /* v12.3: after the Mommy Milk Injection: no gauge, no drug. ONE of ask / pump / breastfeed a day; it gives TWO bottles and uses the pump once */
        if (g->inj_day == g->day) return 2;
        if (g->bottle > INV_CAP - 2) return 8;
        if (g_pump_wear(g)) return 14;
        g->bottle += 2; g->inj_day = g->day; g->mday = g->day; if (g->milk_st < 4) g->milk_st = 4; return 0;
    }
    /* v13.26: no injection: ASK FOR MILK works while the bottle gauge is FULL (one bottle, the gauge starts again at 0, the pump is used once) */
    if (g->milk_st < 3 || g->injected || g->milk_pct < 100) return 1;
    if (g->bottle >= INV_CAP) return 8;
    if (g_pump_wear(g)) return 14;
    g->milk_pct = 0; g->bottle++; g->mday = g->day; g->fridge_pend = 0; if (g->milk_st < 4) g->milk_st = 4; return 0;
}
/* v13.26: waking up on a new day with the gauge still full = you did not ask for the milk all day: she pumps it herself and puts the bottle in the fridge; the scene plays in the living room.
   g_fridge_morning (call it when the new day starts): marks it pending (the pump is used now; a worn-out pump or a full bottle stock = nothing happens, the gauge stays full).
   g_fridge_due: the scene is to be played now (a stale mark is cleared when the gauge is not full any more). g_fridge_done: the scene ended: the gauge is empty, the bottle is in the fridge. */
static inline int g_fridge_morning(Game *g) {
    if (g->rs != RS_LIVING || g->milk_st < 3 || g->injected || g->milk_pct < 100 || g->bottle >= INV_CAP) return 0;
    if (g_pump_wear(g)) return 0;
    g->fridge_pend = 1; return 1;
}
static inline int g_fridge_due(Game *g) {
    if (!g->fridge_pend) return 0;
    if (g->milk_pct < 100 || g->injected) { g->fridge_pend = 0; return 0; }
    return g->rs == RS_LIVING;
}
static inline void g_fridge_done(Game *g) { g->fridge_pend = 0; if (g->milk_pct >= 100 && g->bottle < INV_CAP) { g->milk_pct = 0; g->bottle++; if (g->milk_st < 4) g->milk_st = 4; } }
/* v13.27: the NIGHT PUMP REQUEST. The pump is worn out (or she told you it is broken), the gauge is full, nobody asked all day: instead of the silent morning (no fridge scene) she knocks on your
   bedroom door when you go to sleep and asks for a new pump. You cannot sleep (the bed, and SLEEP TOGETHER) until the new pump is in her hands (rom_give GF_PUMP). Not while she is not talking to you
   (the allowance lock) and not when the bottle stock is full (nothing to pump). g_pump_ask_mark makes the store list the pump again (pump_dead). Nothing is saved: the check is made again at the bed. */
static inline int g_pump_worn(const Game *g) { return g->pump_dead || (g->pump_life > 0 && g->pump_used >= g->pump_life); }
static inline int g_pump_ask_due(const Game *g) { return g->rs == RS_LIVING && g->milk_st >= 3 && !g->injected && g->milk_pct >= 100 && g->bottle < INV_CAP && g_pump_worn(g) && !(g->al_on && g->al_lock); }
static inline void g_pump_ask_mark(Game *g) { g->pump_dead = 1; }
/* ---------- v8.6: marriage and page 4 of her menu ----------
   The diamond ring ($50,000, online store) is given from her give page after the day-8 scene: that is the wedding (married = 1). Then page 4 opens: HUG, KISS, SLEEP TOGETHER (night only)
   and BREASTFEED. Breastfeeding needs a FULL milk gauge (or the injection's daily milk) and empties it like the pump / the Baby Milk Bottle do.
   When married a full gauge stays full (the pump no longer runs by itself): PUMP MILK (a Baby Milk Bottle), ASK FOR MILK and BREASTFEED all need it full again afterwards.
   She refuses to sleep beside you on a day she gave milk (mday) or after you teased her (kicked_day in main.c). Two outfits (day 8 / yoga) change only the page-4 scene pictures. */
static inline int g_can_marry(const Game *g) { return g->rs == RS_LIVING && g->pill_seen && g->dring && !g->married; }
static inline int g_marry(Game *g) { if (!g_can_marry(g)) return 1; g->married = 1; g->outfit = 0; g->call = 0; g->mm_kind = 0; g->mm_day = 0; return 0; }
static inline int g_married_day_door(const Game *g) { return g->married && g->phase != PH_NIGHT; }   /* v8.7: married, morning / evening: no hiding picture at her door */
static inline int g_p4_open(const Game *g) { return g->rs == RS_LIVING && g->married; }
static inline int g_mama(const Game *g) { return g_p4_open(g) && g->call == 1; }   /* v9.5: you call her MAMA: her mama dialogue set, and the BREASTFEED row exists */
/* v9.7: what she remembers of mama mode. The kinds are only noted while you call her MAMA. */
enum { MK_NONE, MK_CALL, MK_CHAT, MK_TEASE, MK_FEED, MK_FEEDNO, MK_HUG, MK_KISS, MK_SLEEP, MK_N };
static inline void g_mm_note(Game *g, int kind) { if (g_mama(g) && kind > MK_NONE && kind < MK_N) { g->mm_kind = kind; g->mm_day = g->day; } }
static inline int g_mm_age(const Game *g) { int d; if (!g_mama(g) || g->mm_kind == MK_NONE) return -1; d = g->day - g->mm_day; return d == 0 || d == 1 ? d : -1; }   /* 0 = earlier today, 1 = yesterday, -1 = nothing fresh */
enum { OF_USUAL, OF_YOGA, OF_TOP, OF_COW, OF_N };   /* v10.8: her outfits (Game.outfit) */
static inline int g_cow(const Game *g) { return g_p4_open(g) && g->outfit == OF_COW; }   /* v12.1: COW MODE: she wears the cow print outfit (married): her dialogue turns negative, she still accepts. No save flag: it ends when she changes out of it */
static inline int g_outfit_open(const Game *g) { return g_p4_open(g) && (g->yoga_given || g->top_given || g->cow_given); }
static inline int g_outfit_has(const Game *g, int k) { return k == OF_USUAL || (k == OF_YOGA && g->yoga_given) || (k == OF_TOP && g->top_given) || (k == OF_COW && g->cow_given); }
static inline int g_outfit_targets(const Game *g, int *t) {   /* v10.8: the outfits she can change into now: every owned one except the one she wears (usual outfit first). 0 when the wardrobe is closed */
    int n = 0, k; if (!g_outfit_open(g)) return 0;
    for (k = 0; k < OF_N; k++) if (k != g->outfit && g_outfit_has(g, k)) t[n++] = k;
    return n;
}
static inline int g_outfit_set(Game *g, int k) { if (g_outfit_open(g) && k >= 0 && k < OF_N && g_outfit_has(g, k)) { g->outfit = k; return 0; } if (!g_outfit_open(g)) g->outfit = 0; return 1; }
static inline void g_outfit_toggle(Game *g) { int k, o = g->outfit; if (!g_outfit_open(g)) { g->outfit = 0; return; } for (k = 1; k <= OF_N; k++) if (g_outfit_has(g, (o + k) % OF_N)) { g->outfit = (o + k) % OF_N; return; } }   /* next owned outfit in the order usual > yoga > top > usual (with only the yoga outfit it is the old two-way switch) */
static inline int g_pump_ready(const Game *g) { return g_p4_open(g) && g->milk_st >= 3 && (g->injected ? g->inj_day != g->day : g->milk_pct >= 100); }   /* v12.3: injected: no gauge, the one daily milk is still free */
static inline int g_pump_use(Game *g) {   /* PUMP MILK: 0 got a bottle, 1 gauge not full, 8 the bottle stock is full, 14 the pump is broken */
    if (!g_pump_ready(g)) return 1;
    if (g->bottle >= INV_CAP) return 8;
    if (g_pump_wear(g)) return 14;   /* v12.2: a broken pump: she tells you, the gauge stays full */
    if (g->injected) { g->bottle++; g->inj_day = g->day; g->mday = g->day; if (g->milk_st < 4) g->milk_st = 4; return 0; }   /* v12.3: the daily milk is used, the gauge does not exist */
    g->milk_pct = 0; g->bottle++; if (g->milk_st < 4) g->milk_st = 4; g->mday = g->day; return 0;
}
static inline int g_feed_ready(const Game *g) { return g_p4_open(g) && g->pill_seen && g->milk_st >= 3 && (g->milk_pct >= 100 || g_inj_free(g)); }
static inline int g_bfeed_ready(const Game *g) { return g_mama(g) && g_pump_ready(g); }   /* v13.11: BOTTLE FEEDING (mama mode) has the gate of PUMP MILK (full gauge / the daily injected milk); v13.17: the Super drug's asks are gone */
static inline int g_feed(Game *g) {   /* BREASTFEED: 0 done, 1 gauge not full. It empties the real gauge (the injection: one daily milk) */
    if (!g_mama(g) || !g_feed_ready(g)) return 1;   /* v9.5: BREASTFEED only exists in mama mode */
    if (g->injected) { g->inj_day = g->day; g->mday = g->day; return 0; }   /* v12.3: the one daily milk: no gauge, no pump */
    g->milk_pct = 0;
    g->mday = g->day; return 0;
}
static inline int g_sleep_refused_milk(const Game *g) { return g->mday == g->day; }   /* she gave milk today: not tonight */
/* v12.3: give the MOMMY MILK INJECTION. 0 given, 1 none, 5 / 6 / 7 as the pump gate (first pill still working / she needs the pump first / not now) */
static inline int g_inject_gift(Game *g) {
    if (!g->pill_seen) return 7;
    if (g->inj <= 0 || g->injected) return 1;
    if (g->milk_st == 1) return 5;
    if (g->milk_st == 2) return 6;
    if (g->milk_st < 3) return 7;
    g->inj = 0; g->injected = 1; g->inj_day = 0; g->milk_pct = 0; return 0;
}
static inline int g_gift(Game *g, int kind) {
    if (!g_gift_stock(g, kind)) return kind == GF_PUMP || kind == GF_MILK || kind == GF_INJECT ? (g->pill_seen ? 1 : 7) : 1;
    if (kind == GF_INJECT) return g_inject_gift(g);
    if (kind == GF_PUMP || kind == GF_MILK) return g_milk_gift(g, kind);
    if (g_gift_is_outfit(kind)) {   /* v11.3: an outfit: only at max romance, no romance gain, not the gift of the day. 0 given, 1 none to give / she has it already, 12 not unlocked yet */
        if (!g_outfit_ok(g, kind != GF_YOGA)) return 12;   /* v13.8: top and cow also need MAMA mode */
        if (kind == GF_YOGA) { if (g->yoga_given) return 1; g->yoga--; g->yoga_given = 1; }
        else if (kind == GF_TOP) { if (g->top_given) return 1; g->top--; g->top_given = 1; }
        else { if (g->cow_given) return 1; g->cow--; g->cow_given = 1; }
        return 0;
    }
    if (kind == GF_DECK && g->rs == RS_LIVING && !g->deck_given && (g_rom_full(g) || g_gifted_today(g))) { g->pdeck--; g->deck_given = 1; return 0; }   /* v11.6: the first pink deck since she lives here is always accepted (the table turns pink), even on a day with a gift or at a full bar: then no romance, not the gift of the day */
    if (g_gifted_today(g)) return 2;
    if (kind == GF_PILL && !g_rom_full(g)) return 3;
    if (kind != GF_PILL && g_rom_full(g)) return 4;
    if (kind == GF_FLOWER) g->flower--; else if (kind == GF_STACK) g->stack--; else if (kind == GF_LOTION) g->lotion--; else if (kind == GF_DECK) { g->pdeck--; if (g->rs == RS_LIVING) g->deck_given = 1; } else if (kind == GF_YOGA) { g->yoga--; g->yoga_given = 1; } else if (kind == GF_TOP) { g->top--; g->top_given = 1; } else if (kind == GF_COW) { g->cow--; g->cow_given = 1; } else if (kind == GF_GOLD) g->gold--;
    if (kind == GF_PILL) { g->pill_given = 1; g->pill_day = g->day; }
    else { int gain = g_gift_gain(kind), tt = g_gift_taste(g, kind);   /* v13.41: a gift she asked for counts double (and is used up), one she is tired of counts half */
        if (tt > 0) { gain *= 2; g->tst_like = 0; } else if (tt < 0) { gain /= 2; if (gain < 1) gain = 1; }
        g_rom_add(g, gain); }
    g->gift_day = g->day; return 0;
}
/* v6.4: the pill works after 7 days. The gift day is day 1: on days 6 and 7 she complains (pill_hint 1 / 2), from day 8 (pill_day + 7) the first knock in the morning
   or evening plays the body-change scene (pill_due). That scene is when her pictures change (pill_seen) and the night sneak-in at home opens. */
#define PILL_DAYS 7
static inline int g_pill_due(const Game *g) { return g->pill_given && !g->pill_seen && g->day >= g->pill_day + PILL_DAYS; }
static inline int g_pill_hint(const Game *g) { int d = g->day - g->pill_day; return (g->pill_given && !g->pill_seen) ? (d == PILL_DAYS - 2 ? 1 : d == PILL_DAYS - 1 ? 2 : 0) : 0; }
/* v6.5: she is asked first (days 6 and 7 after the pill, once per day): the scene plays on the first knock of that day */
static inline int g_hint_scene(const Game *g) { return g_pill_hint(g) && g->hint_day != g->day; }
/* v6.6: before day 6 of the pill she only stands in front of her door; from day 6 on (and after the day-8 scene) she invites you into her room */
static inline int g_invited(const Game *g) { return g->pill_seen || (g->pill_given && g->day >= g->pill_day + PILL_DAYS - 2); }
static inline int g_milk_due(const Game *g) { return g->pill_seen && g->milk_st == 1 && g->day >= g->milk_day + MILK_WAIT; }   /* the first knock on day 3 after the first milk pill */
static inline int g_milk_gauge(const Game *g) { return g->milk_st >= 3 && !g->injected; }   /* the bottle gauge exists once the pump is given */
static inline int g_milk_active(const Game *g) { return g->milk_until > 0 && g->day <= g->milk_until; }   /* a Baby Milk Bottle is working */
static inline int g_milk_left(const Game *g) { return g_milk_active(g) ? g->milk_until - g->day + 1 : 0; }
static inline int g_drink_bottle(Game *g) {   /* 0 ok, 1 none left, 2 one is working already */
    if (g->bottle <= 0) return 1;
    if (g_milk_active(g)) return 2;
    g->bottle--; g->milk_until = g->day + MILK_DAYS - 1; return 0;
}
/* v13.36: while you still owe Sophia the $300 (story == ST_HOME) your room is shut: the Event Center tables up to $100 are all open and every game is free of energy (like the milk bottle); the night limit does not apply. Paying her ends all of it. */
#define DEBT_TABLES 3   /* v13.44: the first three tables ($100, $500, $1000; your cash decides which you can sit at) */
static inline int g_debt_phase(const Game *g) { return g->story == ST_HOME; }
static inline int g_free_energy(const Game *g) { return g_milk_active(g) || g_debt_phase(g); }
static inline int g_energy_ok(const Game *g, int need) { return g_free_energy(g) || g->energy >= need; }   /* the bottle: energy is not needed and not spent */
static inline void g_energy_spend(Game *g, int n) { if (!g_free_energy(g)) { g->energy -= n; if (g->energy < 0) g->energy = 0; } }
static inline int g_soph_energy_ok(const Game *g, int fee) { return g_energy_ok(g, g_soph_energy(fee)); }
/* v13.22: the BATH with Sophia (you pleaded at her bathroom door): once a day, 10% energy, +5% romance */
#define BATH_ENERGY 10
#define BATH_ROM 5
static inline int g_bath_done(const Game *g) { return g->bath_day == g->day; }
static inline int g_bath_ok(const Game *g) { return !g_bath_done(g) && g_energy_ok(g, BATH_ENERGY); }
static inline void g_bath_take(Game *g) { g_energy_spend(g, BATH_ENERGY); g->bath_day = g->day; g_rom_add(g, BATH_ROM); }
static inline int g_home_sneak(const Game *g) { return g->rs == RS_LIVING && g->pill_seen; }   /* at night, in your own home, only after the day-8 scene */
static inline int g_home_start(Game *g, int hands) {   /* a free match at home: once a day, 10 or 20 hands. 1 = started, 0 = too tired, -1 = already played today */
    int i;
    if (g_played_today(g)) return -1;
    if (!g_energy_ok(g, HOME_ENERGY)) return 0;
    g_energy_spend(g, HOME_ENERGY); g->chal_day = g->day;
    g->in_match = 1; g->home = 1; g->mlen = hands; g->fee = 0; g->hand = 0; g->net = 0; g->style = rnd(3); g->tilt = 0;
    for (i = 0; i < BN_N; i++) g->bn[i] = 0;
    g->over = 1; return 1;
}


/* ---------- match end, bank ---------- */
static inline int bonus_total(const Game *g) { int i, t = 0; for (i = 0; i < BN_N; i++) t += g->bn[i] * BONUS_AMT[i]; return t * g_mult(g->fee); }   /* (times the stake) */
static inline int cap_money(long long v) { return v > MONEY_CAP ? MONEY_CAP : (int)v; }

/* ---------- debug panel (DEBUG_MODE): shortcuts for testing the romance part ---------- */
/* skip the $5000 boss match: the state you would have after beating her (she has her name, the 3rd floor is open, the Event Center is open).
   0 = done, 1 = already past that point, 2 = the intro is not finished yet (story == ST_NEW) */
static inline int g_dbg_skip(Game *g) {
    if (g->story == ST_NEW) return 2;
    if (g->story >= ST_NAMED) return 1;
    g->story = ST_NAMED; g->event = 1; g->ex_big = 1; g->tier_ex = 5; g->tier_pool = 5; g->tier_soph = 3; g->tier_roul = 5; g->hall_seen = 3;   /* v13.24: every table open */
     if (g->sw_wins < SW_GOAL) g->sw_wins = SW_GOAL; return 0;   /* v10.0: the test shortcut also opens the black market (20 wins) */
}
static inline void g_dbg_cash(Game *g) { g->cash = cap_money((long long)g->cash + DEBUG_CASH); }   /* cash, not bank: the room upgrade at the desk is cash only */
static inline void g_dbg_newday(Game *g) { if (g->day < DAY_MAX) g->day++; g->phase = PH_MORNING; }   /* next morning: the daily gift / match limits are open again (nothing is saved, no rent is taken) */
static inline void g_dbg_week(Game *g) { g->day = g->day + 7 > DAY_MAX ? DAY_MAX : g->day + 7; g->phase = PH_MORNING; }   /* skip 7 days: next week's morning (nothing is saved, no rent is taken) */
static inline void g_dbg_milk(Game *g) {   /* test shortcut: the day-8 scene counts as seen (the store lists the milk things), a pump and 6 milk pills are added (1 for the wait, 4 for a bottle, 1 spare) */
    g->pill = 1; g->pill_given = 1; g->pill_seen = 1; if (g->pill_day < 1) g->pill_day = 1;
    if (g->milk_st < 3) g->pump = 1;
    g->mpill = g->mpill + 6 > INV_CAP ? INV_CAP : g->mpill + 6;   /* v13.17: 4 pills fill a bottle (was 2), no Super drugs any more */
}
static inline void g_dbg_fillbar(Game *g) { g_rom_bump(g, 100); }   /* fills the current level: the next level starts at 0; level 3 stays full */

/* final result of a match once the last hand is done. Net chips are paid 1:1 as cash, plus card bonuses,
   but only for a WIN. A loss or a tie pays nothing (and costs nothing). */
static inline int g_gift_drink(Game *g, int kind);   /* v13.33: defined further down */
static inline void g_match_finish(Game *g) {
    int res = g->net > 0 ? 1 : g->net < 0 ? -1 : 0, bonus = g->home ? 0 : bonus_total(g), pay = (res > 0 && !g->home) ? g->net * g_mult(g->fee) + bonus + g_prize(g->fee) : 0;
    g->last_rom = 0;
    if (g->home && res > 0) { g->last_rom = g_rom_eff(g, g->mlen >= 20 ? ROM_WIN20 : ROM_WIN10); g_rom_bump(g, g->last_rom); }   /* at home a win only fills the romance bar: no money, no card bonus, no drink */
    g->cash = cap_money((long long)g->cash + pay);
    if (res == 0) g->cash = cap_money((long long)g->cash + g->fee);   /* a tie: the buy-in comes back */
    g->m_played++; if (res > 0) g->m_won++; else if (res < 0) g->m_lost++; else g->m_tied++;
    if (res > 0 && !g->home && g->story >= ST_NAMED && g->fr_wins < 999) g->fr_wins++;   /* v11.0: the friendship bar: a win at her table once she has a name (the boss win does not count: it starts at zero) */
    if (res > 0 && !g->home && g->sw_wins < 999) g->sw_wins++;   /* v10.0: a win over Sophia at her table counts toward the black market */
    if (res > 0 && !g->home) g_tier_win(&g->tier_soph, g_tier_idx(SOPH_FEE, SOPH_N, g->fee), SOPH_N);   /* v13.24: winning the top open table opens the next one */
    if (g->net > g->best_net) g->best_net = g->net;
    g->last_res = res; g->last_net = g->net; g->last_bonus = bonus; g->last_pay = pay;
    g->last_drink = 0; g->last_drunk = 0;   /* a win at the 500 table gives a free soda, at the 1000 table a free energy drink (into the inventory) */
    if (res > 0 && g->fee == SOPH_FEE[1]) { g->last_drink = 1; g->last_drunk = g_gift_drink(g, 0) == 2; }   /* v13.33: backpack, else fridge, else drunk at once */
    if (res > 0 && g->fee >= SOPH_FEE[2]) { g->last_drink = 2; g->last_drunk = g_gift_drink(g, 1) == 2; }
    g->in_match = 0; g->home = 0;
}
/* walking out of a match (or the power going off during one) counts as a LOSS: no payout, no bonuses, costs nothing */
static inline void g_forfeit(Game *g) {
    int i; for (i = 0; i < BN_N; i++) g->bn[i] = 0;
    g->m_played++; g->m_lost++;
    g->last_res = -1; g->last_net = g->net; g->last_bonus = 0; g->last_pay = 0; g->last_drink = 0;
    g->in_match = 0; g->home = 0; g->last_rom = 0; g->forfeit = 1;
}
/* exhibition (event center): the buy-in is paid from CASH when you sit down; winning pays 3.5x the buy-in, anything else pays nothing.
   The 6th table is the BOSS (Sophia, still unnamed): $5000 buy-in, a fixed $10000 prize, one time only. It shows up in the list once you have won the $1000 table
   (ex_big) and only until you beat her (story == ST_FIRST); beating her gives her name (story = ST_NAMED) and the 3rd floor key card back. */
#define EX_N 6
static const int EX_BUYIN[EX_N] = {100, 500, 1000, 2000, 3000, 5000};   /* v13.44: no $10 / $50 tables any more; $2000 and $3000 added (was 10 / 50 / 100 / 500 / 1000 / 5000) */
/* v13.16: the energy a game uses depends on the buy-in (was a flat 15%): $10 = 5%, $50 = 10%, $100 = 15%, $500 = 25%, $1000 = 30%; the $5000 boss table costs 30% like the top table.
   The same price list is used by the Exhibition and the 8 ball single match. Needed = used. The Milk Bottle still waives it. */
static const int EX_ENERGY_OF[EX_N] = {20, 35, 50, 65, 80, 100};   /* v13.25: brutal: 20 .. 80%, the $5000 boss table 100% (was 5 / 10 / 15 / 25 / 30 / 30) */
#define EX_ENERGY_MIN 20   /* the cheapest game: the event menu only opens the buy-in list when you have at least this much */
static inline int g_buyin_energy(int buyin) { int i; for (i = 0; i < EX_N; i++) if (EX_BUYIN[i] == buyin) return EX_ENERGY_OF[i]; return EX_ENERGY_OF[EX_N - 1]; }
#define EX_BOSS 5               /* index of the boss table in EX_BUYIN / EX_START_BB */
#define EX_HANDS 10             /* v13.44: every Exhibition match (the boss too) is exactly 10 hands: more chips than her after hand 10 wins, equal = a tie (buy-in back), a bust ends it early */
#define EX_BOSS_PRIZE 20000   /* v13.25: 4x the $5000 buy-in (was 10000) */
static inline int g_boss_open(const Game *g) { return g->story == ST_FIRST && g->ex_big; }
static inline int g_ex_n(const Game *g) { return g_boss_open(g) ? EX_N : EX_N - 1; }   /* how many tables the list shows */
/* game over: no cash and no bank money left that could pay for even the cheapest Exhibition buy-in (the only way left to earn money) */
static inline int g_broke(const Game *g) { return g->story >= ST_HOME && g->cash + g->bank < EX_BUYIN[0]; }   /* (the debt phase, the paid-but-not-yet-played phase and later: nothing left means nothing can ever be earned or played) */
static inline int g_ex_prize(int buyin) { return buyin == EX_BUYIN[EX_BOSS] ? EX_BOSS_PRIZE : buyin * 4; }   /* v13.25: 4x the buy-in (was 3.5x) */   /* 3.5x the buy-in (paid in full; you profit 2.5x); the boss pays a fixed 10000 */
static inline int g_ex_open(const Game *g, int idx) { return idx == EX_BOSS ? g_boss_open(g) : idx >= 0 && idx < EX_BOSS && (idx < g->tier_ex || (g_debt_phase(g) && idx < DEBT_TABLES)); }   /* v13.24: is Exhibition table idx open? (the boss keeps its own rule) */
static inline int g_ex_start(Game *g, int buyin) {   /* 1 = seated, 0 = not enough cash, -1 = not enough energy, -2 = the table is still locked (v13.24) */
    if (buyin <= 0) return 0;
    if (!g_ex_open(g, g_tier_idx(EX_BUYIN, EX_N, buyin))) return buyin == EX_BUYIN[EX_BOSS] ? 0 : -2;
    if (!g_energy_ok(g, g_buyin_energy(buyin))) return -1;
    if (g->cash < buyin) return 0;
    if (buyin == EX_BUYIN[EX_BOSS] && !g_boss_open(g)) return 0;   /* the boss table is only there until she is beaten */
    g->cash -= buyin; g_energy_spend(g, g_buyin_energy(buyin)); g->ex_played++; g_mt_count(g); return 1;
}
/* ---------- v12.6: 8 ball at the Event Center ----------
   Five tables (the same buy-ins as the Exhibition, without the boss). Cash buy-in, energy by buy-in (g_buyin_energy, 5 to 30%; the Milk Bottle waives it), saved at once: leaving mid-game loses the buy-in.
   The winner is paid POOL_PRIZE_PCT percent of the buy-in (2.5x since v13.9). The CPU gets better with the stakes (see PL_AIM_ERR in pool.h). Nothing new is saved. */
#define POOL_N 5
#define POOL_PRIZE_PCT 400   /* v13.9 (was 200; v13.1 was 180): the winner is paid 2.5x the buy-in */
static const int POOL_BUYIN[POOL_N] = {100, 500, 1000, 2000, 3000};   /* v13.44 (was 10 / 50 / 100 / 500 / 1000) */
static inline int g_pool_prize(int buyin) { return buyin * POOL_PRIZE_PCT / 100; }
static inline int g_pool_open(const Game *g, int idx) { return idx >= 0 && idx < POOL_N && (idx < g->tier_pool || (g_debt_phase(g) && idx < DEBT_TABLES)); }   /* v13.24 */
static inline void g_unlock_all(Game *g) { g->tier_ex = EX_N - 1; g->tier_pool = POOL_N; g->tier_soph = SOPH_N; g->tier_roul = POOL_N; }   /* tests / old saves: every table open */
static inline int g_pool_start(Game *g, int buyin) {   /* 1 = seated, 0 = not enough cash, -1 = not enough energy, -2 = the table is still locked (v13.24) */
    if (buyin <= 0) return 0;
    if (!g_pool_open(g, g_tier_idx(POOL_BUYIN, POOL_N, buyin))) return -2;
    if (!g_energy_ok(g, g_buyin_energy(buyin))) return -1;
    if (g->cash < buyin) return 0;
    g->cash -= buyin; g_energy_spend(g, g_buyin_energy(buyin)); g_mt_count(g); return 1;
}
static inline void g_pool_win(Game *g, int buyin) { g->cash = cap_money((long long)g->cash + g_pool_prize(buyin)); g_tier_win(&g->tier_pool, g_tier_idx(POOL_BUYIN, POOL_N, buyin), POOL_N); }   /* v13.24: the next table opens */
/* ---------- v13.1: the 8 ball TOURNAMENT (a ladder) ----------
   Fee POOL_T_FEE from cash and POOL_T_ENERGY energy once, at entry (the Milk Bottle waives the energy); saved at once, so leaving loses the fee.
   You play the 6 CPUs one after another, weakest to slightly stronger (POOL_T_SKILL = the CPU skill of each match, same scale as the single-match tables).
   Win all 6 = POOL_T_PRIZE. Losing any match ends the run. Nothing is saved between the matches. */
#define POOL_T_N 6
#define POOL_T_FEE 1000
#define POOL_T_PRIZE 20000   /* v13.26: was 6000 */
#define POOL_T_ENERGY 100  /* v13.25: the whole bar (v13.16: 50) */
#define POOL_T_WEEK 7      /* v13.16: the tournament is open once a week: 7 days after the day you entered */
static const int POOL_T_SKILL[POOL_T_N] = {1, 1, 2, 2, 3, 4};   /* v13.25: one step stronger (was 0, 0, 1, 1, 2, 2) */
static inline int g_pool_t_wait(const Game *g) { int left = g->pt_day > 0 ? g->pt_day + POOL_T_WEEK - g->day : 0; return left > 0 ? left : 0; }   /* days until the next entry (0 = open) */
static inline int g_pool_t_start(Game *g) {   /* 1 = entered, 0 = not enough cash, -1 = not enough energy, -2 = already played this week */
    if (g_pool_t_wait(g) > 0) return -2;
    if (!g_energy_ok(g, POOL_T_ENERGY)) return -1;
    if (g->cash < POOL_T_FEE) return 0;
    g->cash -= POOL_T_FEE; g_energy_spend(g, POOL_T_ENERGY); g->pt_day = g->day; g_mt_count(g); return 1;
}
static inline void g_pool_t_win(Game *g) { g->cash = cap_money((long long)g->cash + POOL_T_PRIZE); }
/* ---------- v13.31: ROULETTE at the Event Center ----------
   European wheel (one zero, 37 pockets). The buy-in turns your cash into chips (ROU_BUYIN, the same five prices, the same energy as the Exhibition / 8 ball: g_buyin_energy; the Milk Bottle waives it).
   A session counts as ONE match for the match counter. You spin as often as you like; leaving through the cash-out pays your chips back into your cash. Leaving any other way (the pause menu) loses them.
   No single spot may hold more than half the buy-in (ROU_MAXSPOT). Cashing out with MORE chips than the buy-in opens the next table (tier_roul), like the other ladders.
   v13.32: spots 49..155 are the inside bets between the numbers (split 17 to 1, street 11 to 1, corner 8 to 1, six line 5 to 1, trio 11 to 1). A bet on k numbers returns 36 / k per chip, so every spot gives back exactly 36 over the 37 numbers.
   Spots 0..36 the numbers (straight up, pays 35 to 1), 37..39 the dozens, 40..42 the columns (2 to 1), 43 1-18, 44 EVEN, 45 RED, 46 BLACK, 47 ODD, 48 19-36 (1 to 1). Zero loses every outside bet. */
#define ROU_N 5
#define ROU_OLD 49       /* v13.32: spots 0..48 are the phase 1 spots (numbers, dozens, columns, even money) */
#define ROU_SPLIT 49     /* 60 splits: 49..51 zero with 1 / 2 / 3, 52..75 side by side (row * 2 + left column), 76..108 one above the other (row * 3 + column) */
#define ROU_STREET 109   /* 12 streets, one row of 3 */
#define ROU_CORNER 121   /* 22 corners (row * 2 + left column) */
#define ROU_SIX 143      /* 11 six lines (the upper row of the two) */
#define ROU_TRIO 154     /* 154 = 0-1-2, 155 = 0-2-3 */
#define ROU_SPOTS 156
#define ROU_DOZ 37
#define ROU_COL 40
#define ROU_LOW 43
#define ROU_EVEN 44
#define ROU_RED 45
#define ROU_BLACK 46
#define ROU_ODD 47
#define ROU_HIGH 48
static const int ROU_BUYIN[ROU_N] = {100, 500, 1000, 2000, 3000};   /* v13.44 (was 10 / 50 / 100 / 500 / 1000) */
static const int ROU_CHIPS[ROU_N][3] = {{10, 25, 50}, {50, 100, 250}, {100, 250, 500}, {200, 500, 1000}, {300, 1000, 1500}};   /* v13.44: new tables */   /* the three chip values of each table (L / R pick one) */
static const unsigned char ROU_WHEEL[37] = {0,32,15,19,4,21,2,25,17,34,6,27,13,36,11,30,8,23,10,5,24,16,33,1,20,14,31,9,22,18,29,7,28,12,35,3,26};   /* clockwise from the top */
static inline int g_rou_red(int n) { static const unsigned char r[37] = {0,1,0,1,0,1,0,1,0,1,0,0,1,0,1,0,1,0,1,1,0,1,0,1,0,1,0,1,0,0,1,0,1,0,1,0,1}; return n >= 1 && n <= 36 && r[n]; }
static inline int g_rou_maxspot(int buyin) { (void)buyin; return MONEY_CAP; }   /* v13.44: NO LIMIT on one spot any more (the chips you hold are the only limit); was buyin / 2 */
#define ROU_PAY_X 20   /* v13.44: every roulette payout is 20 times what it was (straight up 720 for 1 instead of 36, even money 40 instead of 2) */
static inline int g_rou_pocket(int n) { int i; for (i = 0; i < 37; i++) if (ROU_WHEEL[i] == n) return i; return 0; }   /* where number n sits on the wheel (0 = the top, clockwise) */
/* v13.32: the numbers an inside spot covers: fills out[0..k-1] and returns k (1 for a straight 0..36, 2 / 3 / 4 / 6 for the new spots); 0 for the outside bets (12 or 18 numbers) and for anything out of range */
static inline int g_rou_cover(int spot, int *out) {
    int i, r, c, a;
    if (spot >= 0 && spot <= 36) { out[0] = spot; return 1; }
    if (spot < ROU_SPLIT || spot >= ROU_SPOTS) return 0;
    if (spot < ROU_STREET) {
        i = spot - ROU_SPLIT;
        if (i < 3) { out[0] = 0; out[1] = i + 1; return 2; }
        if (i < 27) { i -= 3; a = 3 * (i / 2) + i % 2 + 1; out[0] = a; out[1] = a + 1; return 2; }   /* side by side */
        i -= 27; a = 3 * (i / 3) + i % 3 + 1; out[0] = a; out[1] = a + 3; return 2;                    /* one above the other */
    }
    if (spot < ROU_CORNER) { a = 3 * (spot - ROU_STREET) + 1; out[0] = a; out[1] = a + 1; out[2] = a + 2; return 3; }
    if (spot < ROU_SIX) { i = spot - ROU_CORNER; r = i / 2; c = i % 2; a = 3 * r + c + 1; out[0] = a; out[1] = a + 1; out[2] = a + 3; out[3] = a + 4; return 4; }
    if (spot < ROU_TRIO) { a = 3 * (spot - ROU_SIX) + 1; for (i = 0; i < 6; i++) out[i] = a + i; return 6; }
    out[0] = 0; out[1] = spot == ROU_TRIO ? 1 : 2; out[2] = spot == ROU_TRIO ? 2 : 3; return 3;
}
/* what a one-chip bet on this spot returns when number n comes up, the stake included (0 = lost): straight 36, dozens and columns 3, the rest 2 */
static inline int g_rou_ret0(int spot, int n) {
    if (n < 0 || n > 36 || spot < 0 || spot >= ROU_SPOTS) return 0;
    if (spot <= 36) return spot == n ? 36 : 0;
    if (spot >= ROU_SPLIT) { int cv[6], k = g_rou_cover(spot, cv), j; for (j = 0; j < k; j++) if (cv[j] == n) return 36 / k; return 0; }   /* v13.32: inside bets: 36 / k */
    if (n == 0) return 0;   /* zero loses every outside bet */
    if (spot < ROU_COL) return (n - 1) / 12 == spot - ROU_DOZ ? 3 : 0;
    if (spot < ROU_LOW) return (n - 1) % 3 == spot - ROU_COL ? 3 : 0;
    switch (spot) { case ROU_LOW: return n <= 18 ? 2 : 0; case ROU_EVEN: return n % 2 == 0 ? 2 : 0; case ROU_RED: return g_rou_red(n) ? 2 : 0; case ROU_BLACK: return !g_rou_red(n) ? 2 : 0; case ROU_ODD: return n % 2 == 1 ? 2 : 0; default: return n >= 19 ? 2 : 0; }
}
static inline int g_rou_ret(int spot, int n) { return g_rou_ret0(spot, n) * ROU_PAY_X; }   /* v13.44: x20 */
static inline int g_rou_total(const int *bet) { int i, t = 0; for (i = 0; i < ROU_SPOTS; i++) t += bet[i]; return t; }
static inline int g_rou_settle(const int *bet, int n) { int i; long long t = 0; for (i = 0; i < ROU_SPOTS; i++) if (bet[i]) t += (long long)bet[i] * g_rou_ret(i, n); return t > MONEY_CAP ? MONEY_CAP : (int)t; }   /* v13.44: 64-bit (x20 payouts), capped */   /* what comes back to you (stakes of the winning spots included) */
static inline int g_rou_open(const Game *g, int idx) { return idx >= 0 && idx < ROU_N && (idx < g->tier_roul || (g_debt_phase(g) && idx < DEBT_TABLES)); }
static inline int g_rou_start(Game *g, int buyin) {   /* 1 = seated, 0 = not enough cash, -1 = not enough energy, -2 = the table is still locked */
    if (buyin <= 0) return 0;
    if (!g_rou_open(g, g_tier_idx(ROU_BUYIN, ROU_N, buyin))) return -2;
    if (!g_energy_ok(g, g_buyin_energy(buyin))) return -1;
    if (g->cash < buyin) return 0;
    g->cash -= buyin; g_energy_spend(g, g_buyin_energy(buyin)); g_mt_count(g); return 1;
}
static inline void g_rou_cashout(Game *g, int buyin, int chips) {   /* chips back to cash; more than you came with opens the next table */
    if (chips < 0) chips = 0;
    g->cash = cap_money((long long)g->cash + chips);
    if (chips > buyin) g_tier_win(&g->tier_roul, g_tier_idx(ROU_BUYIN, ROU_N, buyin), ROU_N);
}
/* ---------- v13.7: 8 ball WITH SOPHIA in the playing room ----------
   A on the pool table with her in the room. She asks: GO EASY (CPU skill POOL_S_SKILL_EASY) or NO HOLD BACK (POOL_S_SKILL_HARD).
   A match is a best of 5: the first to POOL_S_SETS (3) sets wins. Cost POOL_S_ENERGY energy (the Milk Bottle waives it), no cash, no prize.
   Leaving halfway loses the match, the energy is not refunded. A win gives romance, but only the first win of each day (the day is kept in memory only, like the chat counter).
   Breaks alternate: you break set 1, she breaks set 2, and so on. Nothing new is saved. */
#define POOL_S_ENERGY 20
#define POOL_S_SETS 3
#define POOL_S_MAX_SETS (2 * POOL_S_SETS - 1)
#define POOL_S_SKILL_EASY 1
#define POOL_S_SKILL_HARD 4
#define POOL_S_ROM_EASY 5
#define POOL_S_ROM_HARD 10
static inline int g_pool_s_start(Game *g) {   /* 1 = started (energy paid), -1 = not enough energy */
    if (!g_energy_ok(g, POOL_S_ENERGY)) return -1;
    g_energy_spend(g, POOL_S_ENERGY); return 1;
}
static inline int g_pool_s_skill(int hard) { return hard ? POOL_S_SKILL_HARD : POOL_S_SKILL_EASY; }
static inline int g_pool_s_over(int you, int her) { return you >= POOL_S_SETS || her >= POOL_S_SETS; }   /* the match is decided */
static inline int g_pool_s_breaker(int set) { return set & 1; }   /* who breaks set number `set` (0 = the first): 0 = you, 1 = she */
static inline int g_pool_s_rom_pts(int hard) { return hard ? POOL_S_ROM_HARD : POOL_S_ROM_EASY; }
static inline int g_pool_s_win(Game *g, int hard, int *last_day) {   /* you won the match: romance for the first win of the day. returns the romance points added (0 = none today) */
    int pc0, lv0;
    if (*last_day == g->day) return 0;
    *last_day = g->day; lv0 = g->rom_lvl; pc0 = g->rom_pct; g_rom_add(g, g_pool_s_rom_pts(hard));
    return g->rom_lvl > lv0 ? 100 - pc0 : g->rom_pct - pc0;
}

/* ---------- v9.0: the lottery (Event Center counter) ----------
   Six tickets. A winning ticket pays LOT_MULT times its price. Every ticket wins with the same chance, LOT_PCT percent (an average return of 90 percent).
   One ticket at a time, paid from CASH, no energy. The result is rolled when you buy and kept in the save; the clerk tells you from the NEXT day on (the day is the one that moves when you sleep). */
#define LOT_N 6
#define LOT_MULT 10   /* v13.44: was 3 (the 30 percent chance stays: an average return of 300 percent) */
#define LOT_PCT 30
static const int LOT_PRICE[LOT_N] = {20, 50, 100, 250, 600, 1500};
static inline int g_lot_prize(int price) { return price * LOT_MULT; }
static inline int g_lot_has(const Game *g) { return g->lot_price > 0; }
static inline int g_lot_ready(const Game *g) { return g->lot_price > 0 && g->day > g->lot_day; }   /* the result can be told today */
/* buy ticket idx; roll = 0..99 (a win when roll < LOT_PCT). 1 = bought, 0 = not enough cash, -1 = you still hold a ticket, -2 = no such ticket */
static inline int g_lot_buy(Game *g, int idx, int roll) {
    if (idx < 0 || idx >= LOT_N) return -2;
    if (g->lot_price > 0) return -1;
    if (g->cash < LOT_PRICE[idx]) return 0;
    g->cash -= LOT_PRICE[idx]; g->lot_price = LOT_PRICE[idx]; g->lot_day = g->day; g->lot_win = roll >= 0 && roll < LOT_PCT ? 1 : 0;
    return 1;
}
/* the clerk tells the result: -1 = nothing to tell yet (no ticket, or it was bought today), 0 = no win, >0 = the prize (paid into your cash) */
static inline int g_lot_claim(Game *g) {
    int prize;
    if (!g_lot_ready(g)) return -1;
    prize = g->lot_win ? g_lot_prize(g->lot_price) : 0;
    if (prize) g->cash = cap_money((long long)g->cash + prize);
    g->lot_price = 0; g->lot_day = 0; g->lot_win = 0;
    return prize;
}
static inline void g_ex_win(Game *g, int buyin) {
    g->cash = cap_money((long long)g->cash + g_ex_prize(buyin)); g->ex_won++;
    if (buyin != EX_BUYIN[EX_BOSS]) g_tier_win(&g->tier_ex, g_tier_idx(EX_BUYIN, EX_N, buyin), EX_N - 1);   /* v13.24: the next table opens */
    if (buyin == EX_BUYIN[EX_N - 2]) g->ex_big = 1;                           /* the $1000 table: the boss table opens */
    if (buyin == EX_BUYIN[EX_BOSS] && g->story == ST_FIRST) { g->story = ST_NAMED; if (g->sw_wins < 999) g->sw_wins++; }   /* v10.0: the boss win counts as a win over her */
      /* she is beaten: she gives her name, the elevator takes you to her floor again */
}
/* store and inventory. Buying puts the drink in the inventory (cash only); drinking is a separate step. */
static inline int g_buy(Game *g, int kind) {   /* kind 0 soda, 1 energy drink. 0 ok, 1 not enough cash, 2 backpack full */
    int price = kind ? PRICE_MONSTER : PRICE_SODA, *n = kind ? &g->bp_monster : &g->bp_soda;   /* v13.33: the vending machine fills the BACKPACK (2 = no room: YOU DON'T HAVE ENOUGH STORAGE) */
    if (g_bp_n(g) >= BP_CAP) return 2;
    if (g->cash < price) return 1;
    g->cash -= price; (*n)++; return 0;
}
static inline int g_drink(Game *g, int kind) {   /* 0 ok, 1 none left, 2 energy already full */
    int *n = kind ? &g->monster : &g->soda, rest = kind ? REST_MONSTER : REST_SODA;
    if (*n <= 0) return 1;
    if (g->energy >= g_energy_max(g)) return 2;
    (*n)--; g->energy += rest; if (g->energy > g_energy_max(g)) g->energy = g_energy_max(g); return 0;
}
static inline int g_bp_drink(Game *g, int kind) {   /* v13.33: drink from the BACKPACK. 0 ok, 1 none left, 2 energy already full */
    int *n = kind ? &g->bp_monster : &g->bp_soda, rest = kind ? REST_MONSTER : REST_SODA;
    if (*n <= 0) return 1;
    if (g->energy >= g_energy_max(g)) return 2;
    (*n)--; g->energy += rest; if (g->energy > g_energy_max(g)) g->energy = g_energy_max(g); return 0;
}
/* v13.33: a free drink (the prize of a win at Sophia's 500 / 1000 table): into the backpack, else into the fridge, else (everything full) you drink it at once. Returns 0 backpack, 1 fridge, 2 drunk. */
static inline int g_gift_drink(Game *g, int kind) {
    if (g_bp_n(g) < BP_CAP) { if (kind) g->bp_monster++; else g->bp_soda++; return 0; }
    if (g_fridge_n(g) < g_fridge_cap(g)) { if (kind) g->monster++; else g->soda++; return 1; }
    g->energy += kind ? REST_MONSTER : REST_SODA; if (g->energy > g_energy_max(g)) g->energy = g_energy_max(g); return 2;
}
/* the one-time pity soda: no energy, no drinks, no money anywhere. Later the player has to mind the money. */
static inline int g_rescue_due(const Game *g) { return !g->rescue_used && g->energy == 0 && g->soda == 0 && g->monster == 0 && g->bp_soda == 0 && g->bp_monster == 0 && (long long)g->cash + g->bank < PRICE_SODA; }
static inline void g_rescue(Game *g) { g->rescue_used = 1; g->bp_soda = 1; }   /* v13.33: into the backpack (it is empty: that is why you get it) */
/* ATM. 0 ok, 1 not enough money, 2 over the limit, 3 zero amount */
static inline int g_deposit(Game *g, int v) {
    if (v <= 0) return 3;
    if (v > g->cash) return 1;
    if ((long long)g->bank + v > MONEY_CAP) return 2;
    g->cash -= v; g->bank += v; return 0;
}
static inline int g_withdraw(Game *g, int v) {
    if (v <= 0) return 3;
    if (v > g->bank) return 1;
    if ((long long)g->cash + v > MONEY_CAP) return 2;
    g->bank -= v; g->cash += v; return 0;
}
/* v13.39 FIXED DEPOSIT (ATM): deposits are always open, a withdrawal only once a week (FD_WEEK days after the day of the last one; the very first is open). 0 ok, 1 not enough money, 2 over the limit, 3 zero amount, 4 locked (wait) */
#define FD_WEEK 7
#define FD_PM    10        /* per mille per day: 1 percent a day on the WHOLE balance (v13.45: no limit any more; was only the first $25,000) */
static inline int g_fd_wait(const Game *g) { int left = g->fd_wd > 0 ? g->fd_wd + FD_WEEK - g->day : 0; return left > 0 ? left : 0; }   /* days until the next withdrawal (0 = open) */
static inline int g_fd_deposit(Game *g, int v) {
    if (v <= 0) return 3;
    if (v > g->cash) return 1;
    if ((long long)g->fd + v > MONEY_CAP) return 2;
    g->cash -= v; g->fd += v; return 0;
}
static inline int g_fd_withdraw(Game *g, int v) {
    if (v <= 0) return 3;
    if (g_fd_wait(g)) return 4;
    if (v > g->fd) return 1;
    if ((long long)g->cash + v > MONEY_CAP) return 2;
    g->fd -= v; g->cash += v; g->fd_wd = g->day; return 0;
}
static inline int g_fd_interest_calc(const Game *g) { long long b = g->fd; return b > 0 ? (int)(b * FD_PM / 1000) : 0; }   /* v13.45: the whole balance earns (at most 10 million a day at the money cap, fits an int) */
static inline int g_fd_interest_pay(Game *g) {   /* call it BEFORE g_interest_pay (that one sets int_day): pays once per new day; returns the amount */
    int v;
    if (g->int_day >= g->day) return 0;
    v = g_fd_interest_calc(g);
    if ((long long)g->fd + v > MONEY_CAP) v = MONEY_CAP - g->fd;
    if (v < 0) v = 0;
    g->fd += v; g->fd_last = v; return v;
}
/* v13.15 BANK INTEREST: every new day (you wake up in the morning after sleeping in the bed) the bank pays INT_PM per mille of the whole bank balance (v13.45: no limit; was the first $10,000)
   (0.5 percent a day = $5 for every $1,000), added to the bank (it compounds on the whole balance). Once per day (int_day), never on the sofa phases, never for cash. */
#define INT_PM    5        /* per mille per day on the WHOLE bank balance (v13.45: no limit any more; was only the first $10,000) */
static inline int g_interest_calc(const Game *g) { long long b = g->bank; return b > 0 ? (int)(b * INT_PM / 1000) : 0; }   /* what the bank would pay at the next morning */
static inline int g_interest_pay(Game *g) {   /* pays it if today's has not been paid; returns the amount (0 = nothing: no money, already paid or the bank is full) */
    int v;
    if (g->int_day >= g->day) return 0;
    g->int_day = g->day; v = g_interest_calc(g);
    if ((long long)g->bank + v > MONEY_CAP) v = MONEY_CAP - g->bank;
    if (v < 0) v = 0;
    g->bank += v; g->int_last = v; return v;
}
/* v13.23 SOPHIA'S ALLOWANCE (she is a high maintenance woman). Once she announced it (al_on) she takes a random $AL_MIN..$AL_MAX (steps of $AL_STEP) from the BANK every AL_DAYS days, when you wake up in the morning
   (after the interest). The bank must hold at least AL_MIN at that moment: less (or nothing) = she takes nothing and ALL interaction with her closes (al_lock) until a deposit brings the bank to AL_MIN or more;
   she then collects at once. If the bank holds AL_MIN or more but less than her amount, she takes all of it. The schedule (al_next) always moves on by AL_DAYS. Only the amount and the day are logged. */
#define AL_DAYS 3
#define AL_MIN  500
#define AL_MAX  2000
#define AL_STEP 50
static inline int g_al_lock(const Game *g) { return g->al_on && g->al_lock; }                 /* 1 = every interaction with her is closed */
static inline int g_al_scene_due(const Game *g) { return g->rs == RS_LIVING && !g->al_on; }   /* the living room scene is still to be played */
static inline int g_al_roll(void) { return AL_MIN + AL_STEP * rnd((AL_MAX - AL_MIN) / AL_STEP + 1); }
static inline void g_al_start(Game *g) { g->al_on = 1; g->al_lock = 0; g->al_next = g->day + AL_DAYS; }   /* the scene is over: the first payout is AL_DAYS days later */
static inline int g_al_log(Game *g, int amt) {   /* newest first */
    int k; if (amt <= 0) return 0;
    if (g->al_n < AL_LOG) g->al_n++;
    for (k = g->al_n - 1; k > 0; k--) { g->al_day[k] = g->al_day[k - 1]; g->al_amt[k] = g->al_amt[k - 1]; }
    g->al_day[0] = g->day; g->al_amt[0] = amt; g->al_total += amt; return amt;
}
static inline int g_al_collect(Game *g) {   /* she takes her amount from the bank now; returns what she took (0 = the bank held less than AL_MIN: nothing taken, she locks) */
    int a;
    if (g->bank < AL_MIN) { g->al_lock = 1; return 0; }
    a = g_al_roll(); if (a > g->bank) a = g->bank;
    g->bank -= a; g->al_lock = 0; return g_al_log(g, a);
}
static inline int g_al_morning(Game *g) {   /* waking up: the payout when it is due; returns what she took */
    int a;
    if (!g->al_on || g->day < g->al_next) return 0;
    a = g_al_collect(g);
    do g->al_next += AL_DAYS; while (g->al_next <= g->day);
    return a;
}
static inline int g_al_unlock(Game *g) {   /* after a deposit: locked and the bank is back at AL_MIN or more: she collects at once (the schedule does not move); returns what she took */
    if (!g_al_lock(g) || g->bank < AL_MIN) return 0;
    return g_al_collect(g);
}
/* ---------- text helpers ---------- */
static inline void fmt_money64(char *out, long long v) {   /* 1250 -> "1,250"; v13.15: 64 bits (a stack of shares can be worth more than 2 billion); at most 26 characters */
    char t[24]; int n, i, j = 0; snprintf(t, sizeof t, "%lld", v); n = (int)strlen(t);
    for (i = 0; i < n; i++) { if (i && (n - i) % 3 == 0 && t[0] != '-') out[j++] = ','; out[j++] = t[i]; }
    out[j] = 0;
}
static inline void fmt_money(char *out, int v) { fmt_money64(out, v); }   /* 999999999 -> "999,999,999" (11 characters) */
/* word-wrap s into out (lines joined by '\n') at maxc columns; returns the number of lines */
static inline int wrap_buf(char *out, int outsz, const char *s, int maxc) {
    int col = 0, line = 1, j = 0; const char *p = s;
    while (*p && j < outsz - 2) {
        int wl = 0, i; while (p[wl] && p[wl] != ' ') wl++;
        if (col > 0 && col + 1 + wl > maxc) { out[j++] = '\n'; line++; col = 0; }
        else if (col > 0) { out[j++] = ' '; col++; }
        for (i = 0; i < wl && j < outsz - 2; i++) { out[j++] = p[i]; col++; }
        p += wl; while (*p == ' ') p++;
    }
    out[j] = 0; return line;
}

/* ---------- v10.5: the rewind guard (pokerqueen.prog = the furthest day reached, per career) ---------- */
#define SLOT_N 5       /* v10.5: save slots (slot 1 = pokerqueen.sav, then pokerqueen2.sav ...) */
#define PROG_PATH "pokerqueen.prog"
#define PROG_N 16
static inline int prog_get(const char *path, int career) {
    FILE *f; int c, d, best = 0;
    if (career <= 0) return 0;
    f = fopen(path, "r"); if (!f) return 0;
    while (fscanf(f, "%d %d", &c, &d) == 2) if (c == career && d > best) best = d;
    fclose(f); return best;
}
static inline void prog_set(const char *path, int career, int day) {   /* remember the furthest day (never lowers it); the career just saved moves to the end of the list */
    int cs[PROG_N + 1], ds[PROG_N + 1], n = 0, i, best = day, c, d; char tmp[300]; FILE *f;
    if (career <= 0) return;
    f = fopen(path, "r");
    if (f) { while (n < PROG_N && fscanf(f, "%d %d", &c, &d) == 2) { if (c == career) { if (d > best) best = d; } else { cs[n] = c; ds[n] = d; n++; } } fclose(f); }
    if (n == PROG_N) { for (i = 1; i < n; i++) { cs[i - 1] = cs[i]; ds[i - 1] = ds[i]; } n--; }   /* full: the career not saved for the longest time is forgotten */
    cs[n] = career; ds[n] = best; n++;
    snprintf(tmp, sizeof tmp, "%s.tmp", path);
    f = fopen(tmp, "w"); if (!f) return;
    for (i = 0; i < n; i++) fprintf(f, "%d %d\n", cs[i], ds[i]);
    if (fclose(f) != 0) { remove(tmp); return; }
#ifdef _WIN32
    remove(path);
#endif
    if (rename(tmp, path) != 0) remove(tmp);
}
/* the loaded game is BEHIND its career when another save of it reached a later day: the lottery stays shut and the market is reshuffled until you catch up */
static inline int g_behind(const Game *g, int far_day) { return g->career > 0 && far_day > g->day; }
/* reshuffle the share prices of every day AFTER today (the days up to today keep theirs); a reshuffle of a future that was abandoned is dropped */
static inline void g_rewind(Game *g, unsigned salt) {
    int n = 0, i, from = g->day + 1, k = g->mrw_n < MRW_N ? g->mrw_n : MRW_N;
    for (i = 0; i < k; i++) if (g->mrw_day[i] < from) { g->mrw_day[n] = g->mrw_day[i]; g->mrw_salt[n] = g->mrw_salt[i]; n++; }
    if (n == MRW_N) { for (i = 1; i < n; i++) { g->mrw_day[i - 1] = g->mrw_day[i]; g->mrw_salt[i - 1] = g->mrw_salt[i]; } n--; }
    g->mrw_day[n] = from; g->mrw_salt[n] = (int)(salt & 0x7fffffffu) | 1; g->mrw_n = n + 1;
    for (i = g->mrw_n; i < MRW_N; i++) { g->mrw_day[i] = 0; g->mrw_salt[i] = 0; }
}

/* ---------- save file (atomic: temp file, then rename) ---------- */
static inline int save_game(const Game *g, const char *path) {
    char tmp[300]; FILE *f; Game c = *g; int ok;
    c.magic = SAVE_MAGIC; c.ver = SAVE_VER; c.size = (int)sizeof c;
    snprintf(tmp, sizeof tmp, "%s.tmp", path);
    f = fopen(tmp, "wb"); if (!f) return 0;
    ok = fwrite(&c, sizeof c, 1, f) == 1; if (fclose(f) != 0) ok = 0;
    if (!ok) { remove(tmp); return 0; }
#ifdef _WIN32
    remove(path);   /* Windows rename() will not overwrite */
#endif
    if (rename(tmp, path) != 0) { remove(tmp); return 0; }
    return 1;
}
static inline int save_sane(const Game *g) {
    if (g->magic != SAVE_MAGIC || g->ver != SAVE_VER || g->size != (int)sizeof *g) return 0;
    if (g->cash < 0 || g->cash > MONEY_CAP || g->bank < 0 || g->bank > MONEY_CAP) return 0;
    if (g->cm_flags < 0 || g->cm_flags >= (1 << CM_FLAGS) || g->cm_used < 0 || (g->cm_used & ~g->cm_flags) || g->cm_day < 0 || g->tst_like < 0 || g->tst_like > GF_N || g->tst_dis < 0 || g->tst_dis > GF_N || g->tst_like_day < 0 || g->tst_dis_day < 0) return 0;   /* v13.41 */
    if (g->job < 0 || g->job > 1) return 0;   /* v13.47 */
    if (g->fd < 0 || g->fd > MONEY_CAP || g->fd_wd < 0 || g->fd_last < 0) return 0;   /* v13.39 */
    if (g->event < 0 || g->event > 1 || g->ex_played < 0 || g->ex_won < 0 || g->ex_big < 0 || g->ex_big > 1) return 0;
    if (g->story < ST_NEW || g->story > ST_NAMED || g->forfeit < 0 || g->forfeit > 1) return 0;
    if (g->phase < 0 || g->phase >= PH_N || g->day < 1 || g->day > DAY_MAX) return 0;
    if (g->life_tier < 0 || g->life_tier > LIFE_N || g->energy < 0 || g->energy > g_energy_max(g) || g->soda < 0 || g->soda > INV_CAP || g->monster < 0 || g->monster > INV_CAP) return 0;
    if (g->rescue_used < 0 || g->rescue_used > 1 || g->last_drink < 0 || g->last_drink > 2) return 0;
    if (g->keyst < 0 || g->keyst > 2) return 0;
    if (g->rs < 0 || g->rs >= RS_N || g->room_up < 0 || g->room_up > ROOM_LVL_MAX || g->ring < 0 || g->ring > 1 || g->pill < 0 || g->pill > 1 || g->pill_given < 0 || g->pill_given > 1 || g->pill_seen < 0 || g->pill_seen > 1 || g->pill_day < 0) return 0;
    if (g->pump < 0 || g->pump > 1 || g->mpill < 0 || g->mpill > INV_CAP || g->milk_st < 0 || g->milk_st > 4 || g->milk_day < 0 || g->milk_pct < 0 || g->milk_pct > 100 || g->milk_pct % MILK_STEP) return 0;
    if (g->bottle < 0 || g->bottle > INV_CAP || g->milk_until < 0 || g->hint_day < 0) return 0;
    if (g->flower < 0 || g->flower > INV_CAP || g->stack < 0 || g->stack > INV_CAP || g->rom_lvl < 0 || g->rom_lvl > ROM_LVLS || g->rom_pct < 0 || g->rom_pct > 100 || g->home < 0 || g->home > 1) return 0;
    { int s; for (s = 0; s < STK_N; s++) if (g->stk[s] < 0 || g->stk[s] > STK_CAP) return 0; if (g->mseed < 0) return 0; }
    if (g->lotion < 0 || g->lotion > INV_CAP || g->pdeck < 0 || g->pdeck > INV_CAP || g->yoga < 0 || g->yoga > INV_CAP || g->gold < 0 || g->gold > INV_CAP) return 0;
    if (g->dring < 0 || g->dring > 1 || g->sdrug < 0 || g->sdrug > INV_CAP || g->sd_day < 0 || g->ask_day < 0 || g->ask_n < 0) return 0;   /* v13.17: the Super drug fields are unused legacy (cleared on load) */
    { int ok = g->lot_price == 0, k; for (k = 0; k < LOT_N; k++) if (g->lot_price == LOT_PRICE[k]) ok = 1;
      if (!ok || g->lot_day < 0 || g->lot_win < 0 || g->lot_win > 1 || (g->lot_price == 0 && (g->lot_win || g->lot_day))) return 0; }
    if (g->married < 0 || g->married > 1 || g->outfit < 0 || g->outfit >= OF_N || g->yoga_given < 0 || g->yoga_given > 1 || g->top < 0 || g->top > INV_CAP || g->top_given < 0 || g->top_given > 1 || g->cow < 0 || g->cow > INV_CAP || g->cow_given < 0 || g->cow_given > 1 || g->deck_given < 0 || g->deck_given > 1 || g->mday < 0) return 0;
    if (g->call < 0 || g->call > 1 || (g->call && !g->married)) return 0;   /* v9.5 */
    if (g->pump_life < 0 || g->pump_life > PUMP_MAX || g->pump_used < 0 || g->pump_used > g->pump_life || g->pump_dead < 0 || g->pump_dead > 1) return 0;   /* v12.2 */
    if (g->inj < 0 || g->inj > 1 || g->injected < 0 || g->injected > 1 || g->inj_day < 0 || (g->inj && g->injected)) return 0;   /* v12.3 */
    if (g->int_day < 0 || g->int_last < 0 || g->int_last > MONEY_CAP) return 0;   /* v13.15 */
    if (g->pt_day < 0) return 0;   /* v13.16 */
    if (g->tier_ex < 1 || g->tier_ex > 5 || g->tier_pool < 1 || g->tier_pool > 5 || g->tier_soph < 1 || g->tier_soph > 3) return 0;   /* v13.24 */
    if (g->bath_day < 0) return 0;   /* v13.22 */
    if (g->mt_cnt < 0 || g->mt_cnt > 99) return 0;   /* v13.25 */
    if (g->tier_roul < 1 || g->tier_roul > 5) return 0;   /* v13.31 */
    if (g->stor_tier < 0 || g->stor_tier > STOR_N || g->bp_soda < 0 || g->bp_monster < 0 || g->bp_soda + g->bp_monster > BP_CAP || g->last_drunk < 0 || g->last_drunk > 1) return 0;   /* v13.33 */
    if (g->fridge_pend < 0 || g->fridge_pend > 1) return 0;   /* v13.26 */
    if (g->sw_wins < 0 || g->sw_wins > 999) return 0;   /* v10.0 */
    if (g->fr_wins < 0 || g->fr_wins > 999) return 0;   /* v11.0 */
    if ((g->al_on != 0 && g->al_on != 1) || (g->al_lock != 0 && g->al_lock != 1) || g->al_n < 0 || g->al_n > AL_LOG || g->al_next < 0 || g->al_total < 0 || (g->al_lock && !g->al_on)) return 0;   /* v13.23 */
    { int k; for (k = 0; k < g->al_n; k++) if (g->al_day[k] < 1 || g->al_amt[k] < 1) return 0; }
    if (g->career < 0 || g->mrw_n < 0 || g->mrw_n > MRW_N) return 0;   /* v10.5 */
    { int k; for (k = 0; k < g->mrw_n; k++) if (g->mrw_day[k] < 2 || g->mrw_salt[k] <= 0 || (k > 0 && g->mrw_day[k] <= g->mrw_day[k - 1])) return 0; }
    if (g->mm_kind < 0 || g->mm_kind >= MK_N || g->mm_day < 0 || g->kick_day < 0 || (g->mm_kind == MK_NONE && g->mm_day != 0)) return 0;   /* v9.7 */
    if (g->in_match && g->home) { if ((g->mlen != 10 && g->mlen != 20) || g->fee != 0) return 0; }
    else if (g->in_match && (g->mlen != SOPH_HANDS || (g->fee != SOPH_FEE[0] && g->fee != SOPH_FEE[1] && g->fee != SOPH_FEE[2]))) return 0;
    return 1;
}
static inline int load_game(Game *g, const char *path) {
    FILE *f = fopen(path, "rb"); Game t; size_t n; unsigned char raw[sizeof(Game) + 16]; int legacy = 0, ov = 0;
    if (!f) return 0;
    memset(&t, 0, sizeof t);
    n = fread(raw, 1, sizeof raw, f);
    fclose(f);
    if (n >= offsetof(Game, size)) memcpy(&ov, raw + offsetof(Game, ver), sizeof ov);   /* v13.23: the version the FILE had (every branch below rewrites t.ver) */
    if (n == sizeof t) { memcpy(&t, raw, sizeof t); }   /* the current version (save_sane checks the version); v13.44: a version-42 save is upgraded (the ladders are shifted below) */
    else if (n == offsetof(Game, job)) { memcpy(&t, raw, n); if (t.magic != SAVE_MAGIC || (t.ver != SAVE_VER_43 && t.ver != SAVE_VER_42)) return 0; t.ver = SAVE_VER; t.size = (int)sizeof t; }   /* v13.47: a version-43 save (and a version-42 one, same size) is upgraded: not hired yet */
    else if (n == offsetof(Game, cm_flags)) { memcpy(&t, raw, n); if (t.magic != SAVE_MAGIC || t.ver != SAVE_VER_41) return 0; t.ver = SAVE_VER; t.size = (int)sizeof t; }   /* v13.41: a version-41 save is upgraded: nothing remembered, no tastes */
    else if (n == offsetof(Game, fd)) { memcpy(&t, raw, n); if (t.magic != SAVE_MAGIC || t.ver != SAVE_VER_40) return 0; t.ver = SAVE_VER; t.size = (int)sizeof t; }   /* v13.39: a version-40 save is upgraded: empty fixed deposit */
    else if (n == offsetof(Game, stor_tier)) { memcpy(&t, raw, n); if (t.magic != SAVE_MAGIC || t.ver != SAVE_VER_39) return 0; t.ver = SAVE_VER; t.size = (int)sizeof t; }   /* v13.33: a version-39 save is upgraded: no fridge upgrade, empty backpack */
    else if (n == offsetof(Game, tier_roul)) { memcpy(&t, raw, n); if (t.magic != SAVE_MAGIC || t.ver != SAVE_VER_38) return 0; t.ver = SAVE_VER; t.size = (int)sizeof t; t.tier_roul = 1; }   /* v13.31: a version-38 save is upgraded: only the $10 roulette table is open */
    else if (n == offsetof(Game, life_tier)) { memcpy(&t, raw, n); if (t.magic != SAVE_MAGIC || (t.ver != SAVE_VER_37 && t.ver != SAVE_VER_36)) return 0; t.ver = SAVE_VER; t.size = (int)sizeof t; }   /* v13.30: a version-37 save is upgraded: no lifestyle upgrade (v13.28: a version-36 file has the same size as 37) */
    else if (n == offsetof(Game, fridge_pend)) { memcpy(&t, raw, n); if (t.magic != SAVE_MAGIC || t.ver != SAVE_VER_35) return 0; t.ver = SAVE_VER; t.size = (int)sizeof t; }   /* v13.26: a version-35 save is upgraded: no fridge scene pending */
    else if (n == offsetof(Game, mt_cnt)) { memcpy(&t, raw, n); if (t.magic != SAVE_MAGIC || t.ver != SAVE_VER_34) return 0; t.ver = SAVE_VER; t.size = (int)sizeof t; }   /* v13.25: a version-34 save is upgraded: no match played yet this time of day */
    else if (n == offsetof(Game, tier_ex)) { memcpy(&t, raw, n); if (t.magic != SAVE_MAGIC || t.ver != SAVE_VER_33) return 0; t.ver = SAVE_VER; t.size = (int)sizeof t; }   /* v13.24: a version-33 save is upgraded: every table open (see below) */
    else if (n == offsetof(Game, al_on)) { memcpy(&t, raw, n); if (t.magic != SAVE_MAGIC || t.ver != SAVE_VER_32) return 0; t.ver = SAVE_VER; t.size = (int)sizeof t; }   /* v13.23: a version-32 save is upgraded: no allowance yet */
    else if (n == offsetof(Game, bath_day)) { memcpy(&t, raw, n); if (t.magic != SAVE_MAGIC || t.ver != SAVE_VER_31) return 0; t.ver = SAVE_VER; t.size = (int)sizeof t; }   /* v13.22: a version-31 save is upgraded: no bath taken yet */
    else if (n == offsetof(Game, pt_day)) { memcpy(&t, raw, n); if (t.magic != SAVE_MAGIC || t.ver != SAVE_VER_30) return 0; t.ver = SAVE_VER; t.size = (int)sizeof t; }   /* v13.16: a version-30 save is upgraded: the tournament is open */
    else if (n == offsetof(Game, int_day)) { memcpy(&t, raw, n); if (t.magic != SAVE_MAGIC || (t.ver != SAVE_VER_29 && t.ver != SAVE_VER_28)) return 0; t.ver = SAVE_VER; t.size = (int)sizeof t; }   /* v13.15: a version-29 save (v13.2: a version-28 save is the same struct) is upgraded: no interest paid yet */
    else if (n == offsetof(Game, inj)) { memcpy(&t, raw, n); if (t.magic != SAVE_MAGIC || t.ver != SAVE_VER_27) return 0; t.ver = SAVE_VER; t.size = (int)sizeof t; }   /* v12.3: a version-27 save is upgraded: no injection */
    else if (n == offsetof(Game, pump_life)) { memcpy(&t, raw, n); if (t.magic != SAVE_MAGIC || t.ver != SAVE_VER_26) return 0; t.ver = SAVE_VER; t.size = (int)sizeof t; }   /* v12.2: a version-26 save is upgraded: the pump gets its life rolled on its next use */
    else if (n == offsetof(Game, deck_given)) { memcpy(&t, raw, n); if (t.magic != SAVE_MAGIC || t.ver != SAVE_VER_25) return 0; t.ver = SAVE_VER; t.size = (int)sizeof t; }   /* v11.6: a version-25 save is upgraded: see below */
    else if (n == offsetof(Game, cow)) { memcpy(&t, raw, n); if (t.magic != SAVE_MAGIC || t.ver != SAVE_VER_24) return 0; t.ver = SAVE_VER; t.size = (int)sizeof t; }   /* v11.1: a version-24 save is upgraded: no cow print outfit */
    else if (n == offsetof(Game, fr_wins)) { memcpy(&t, raw, n); if (t.magic != SAVE_MAGIC || t.ver != SAVE_VER_23) return 0; t.ver = SAVE_VER; t.size = (int)sizeof t; }   /* v11.0: a version-23 save is upgraded: the friendship bar starts at zero */
    else if (n == offsetof(Game, top)) { memcpy(&t, raw, n); if (t.magic != SAVE_MAGIC || t.ver != SAVE_VER_22) return 0; t.ver = SAVE_VER; t.size = (int)sizeof t; }   /* v10.8: a version-22 save is upgraded: no designer top */
    else if (n == offsetof(Game, career)) { memcpy(&t, raw, n); if (t.magic != SAVE_MAGIC || t.ver != SAVE_VER_21) return 0; t.ver = SAVE_VER; t.size = (int)sizeof t; t.career = g_career_id(); }   /* v10.5: a version-21 save is upgraded: a new career id, no reshuffle */
    else if (n == offsetof(Game, sw_wins)) { memcpy(&t, raw, n); if (t.magic != SAVE_MAGIC || t.ver != SAVE_VER_20) return 0; t.ver = SAVE_VER; t.size = (int)sizeof t; }   /* v10.0: a version-20 save is upgraded: 0 wins (the black market stays for a game past the proposal) */
    else if (n == offsetof(Game, mm_kind)) { memcpy(&t, raw, n); if (t.magic != SAVE_MAGIC || t.ver != SAVE_VER_19) return 0; t.ver = SAVE_VER; t.size = (int)sizeof t; }   /* v9.7: a version-19 save is upgraded: she remembers nothing yet */
    else if (n == offsetof(Game, call)) {   /* v9.5: a version-18 save is the same struct without call; a version-17 save is that too, with the old room_up meaning (v9.3) */
        memcpy(&t, raw, n); if (t.magic != SAVE_MAGIC || (t.ver != SAVE_VER_18 && t.ver != SAVE_VER_17)) return 0;
        if (t.ver == SAVE_VER_17) legacy = 1;
        t.ver = SAVE_VER; t.size = (int)sizeof t;
    }
    else if (n == offsetof(Game, lot_price)) { memcpy(&t, raw, n); if (t.magic != SAVE_MAGIC || t.ver != SAVE_VER_16) return 0; t.ver = SAVE_VER; t.size = (int)sizeof t; }   /* v9.0: a version-16 save is upgraded: no ticket */
    else if (n == offsetof(Game, married)) { memcpy(&t, raw, n); if (t.magic != SAVE_MAGIC || t.ver != SAVE_VER_15) return 0; t.ver = SAVE_VER; t.size = (int)sizeof t; }   /* v8.6: a version-15 save is upgraded: not married, day-8 outfit */
    else if (n == offsetof(Game, lotion)) { memcpy(&t, raw, n); if (t.magic != SAVE_MAGIC || t.ver != SAVE_VER_14) return 0; t.ver = SAVE_VER; t.size = (int)sizeof t; }   /* v8.2: a version-14 save is upgraded: no new items, no Super drug */
    else if (n == offsetof(Game, stk) + (STK_N13 + 1) * sizeof(int)) {   /* v8.1: a version-13 save (4 companies + seed): upgraded, SONY / SPACEX start at 0 shares */
        int k; memcpy(&t, raw, offsetof(Game, stk));
        if (t.magic != SAVE_MAGIC || t.ver != SAVE_VER_13) return 0;
        for (k = 0; k < STK_N13; k++) memcpy(&t.stk[k], raw + offsetof(Game, stk) + k * sizeof(int), sizeof(int));
        memcpy(&t.mseed, raw + offsetof(Game, stk) + STK_N13 * sizeof(int), sizeof(int));
        t.ver = SAVE_VER; t.size = (int)sizeof t;
    }
    else if (n == offsetof(Game, stk)) { memcpy(&t, raw, n); if (t.magic != SAVE_MAGIC || t.ver != SAVE_VER_OLD) return 0; t.ver = SAVE_VER; t.size = (int)sizeof t; }   /* v7.8: a version-12 save is upgraded: no shares, default market seed */
    else return 0;
    /* v13.23: these two migrations are for files from before version 18 / 26 ONLY. (Before, a version-30 or -31 file ran through them too: a living-together save lost its room level 3 and got a deck it was never given.) */
    if (ov < SAVE_VER_18) legacy = 1;   /* every file older than version 18 has the old room_up meaning too */
    if (t.magic == SAVE_MAGIC && n != sizeof t && ov < SAVE_VER_26) {   /* v11.6: every older save: pink cards stay if she already lives with you; the romance bar moves to 5 levels */
        t.deck_given = t.rs == RS_LIVING ? 1 : 0;
        if (t.pill_given || t.pill_seen || t.married) { t.rom_lvl = ROM_LVLS; t.rom_pct = 100; }   /* already past the max-romance unlock: nothing locks again */
        else if (t.rom_lvl == 3 && t.rom_pct >= 100) { t.rom_lvl = 4; t.rom_pct = 0; }          /* a full old level 3 starts level 4 */
    }
    if (t.magic == SAVE_MAGIC && legacy) { if (t.room_up == 1 || t.rs == RS_LIVING) t.room_up = 2; else if (t.room_up == 0 && t.story >= ST_HOME) t.room_up = 1; }   /* v9.3: the old upgrade is level 2; a game past the shirt scene already had the computer */
    if (t.magic == SAVE_MAGIC && t.milk_pct > 0 && t.milk_pct <= 90 && t.milk_pct % 10 == 0) t.milk_pct = 50;   /* v7.6: a gauge from the 10-pill days (10..90%) becomes half full: the save is kept */
    if (t.magic == SAVE_MAGIC && t.milk_st == 3 && (t.bottle > 0 || t.milk_until > 0)) t.milk_st = 4;   /* v7.7: a save that already received a bottle opens the milk topics (no save reset) */
    if (t.magic == SAVE_MAGIC && n != sizeof t && n != offsetof(Game, stor_tier) && n != offsetof(Game, tier_roul) && n != offsetof(Game, life_tier) && n != offsetof(Game, mt_cnt) && n != offsetof(Game, fridge_pend) && n != offsetof(Game, job)) g_unlock_all(&t);   /* v13.24: every file from before version 34 keeps every table open: nobody loses a table they could play */
    if (t.magic == SAVE_MAGIC && ov > 0 && ov < SAVE_VER_37 && t.phase >= 1) t.phase++;   /* v13.28: every file from before version 37 has evening = 1 / night = 2: they are 2 / 3 now (morning stays 0) */
    if (t.magic == SAVE_MAGIC && ov >= SAVE_VER_34 && ov <= SAVE_VER_42 && !(n != sizeof t && n != offsetof(Game, stor_tier) && n != offsetof(Game, tier_roul) && n != offsetof(Game, life_tier) && n != offsetof(Game, mt_cnt) && n != offsetof(Game, fridge_pend) && n != offsetof(Game, job))) {   /* v13.44: the old ladders counted 10 / 50 / 100 / 500 / 1000: now 100 / 500 / 1000 / 2000 / 3000, so everything shifts down by 2 (the $100 and $500 tables stay open for whoever had them) */
        t.tier_ex -= 2; if (t.tier_ex < 1) t.tier_ex = 1; t.tier_pool -= 2; if (t.tier_pool < 1) t.tier_pool = 1; if (t.tier_roul > 0) t.tier_roul -= 2; if (t.tier_roul < 1) t.tier_roul = 1;
    }
    if (t.magic == SAVE_MAGIC && t.tier_roul < 1) t.tier_roul = 1;   /* v13.31: files from versions 34..37 (their tables are as they were) start with the $10 roulette table */
    if (!save_sane(&t)) return 0;
    t.sdrug = 0; t.sd_day = 0; t.ask_day = 0; t.ask_n = 0;   /* v13.17: the Super milk drug was removed: drugs in the bag and a working effect are dropped, the save is kept */
    if (t.in_match) g_forfeit(&t);   /* the app was closed during a match: that counts as walking out */
    if (t.story >= ST_HOME) t.event = 1;   /* saves from before the shirt debt: the Exhibition is how you earn it, so it must be open */
    *g = t; return 1;
}
/* v10.5: open a slot to PLAY it (not to look at it): the rewind guard reshuffles the market when the slot is behind the furthest day of its career. *behind = 1 then. */
static inline int g_open_slot(Game *g, const char *path, const char *prog, unsigned salt, int *behind) {
    Game t; int far_day;
    if (behind) *behind = 0;
    if (!load_game(&t, path)) return 0;
    far_day = prog_get(prog, t.career);
    if (g_behind(&t, far_day)) { g_rewind(&t, salt); if (behind) *behind = 1; }
    *g = t; return 1;
}
#endif
