#include "session.h"
#include "term.h"
#include "font_cp437.h"

#include <stdio.h>
#include <string.h>

static int failures;

static void expect(int cond, const char *message) {
    if(!cond) {
        fprintf(stderr, "FAIL %s\n", message);
        failures++;
    }
}

static int tx_is(term_t *term, const char *text) {
    uint8_t buf[48];
    int n = term_take_tx(term, buf, sizeof(buf));
    return n == (int)strlen(text) && memcmp(buf, text, (size_t)n) == 0;
}

static void test_split_cpr(void) {
    term_t term;
    const uint8_t first[] = {0x1b, 0x5b, 0x21, 0x0c, 0x0d};
    const uint8_t second[] = {0x1b, 0x5b, 0x36};
    const uint8_t third[] = {0x6e, 0x0c};
    char line[TERM_COLS + 1];

    term_init(&term);
    term_feed(&term, first, sizeof(first));
    expect(term.tx_len == 0, "RIP and clear produce no reply");
    term_feed(&term, second, sizeof(second));
    expect(term.tx_len == 0, "split ESC[6 keeps CSI state and does not answer yet");
    term_feed(&term, third, sizeof(third));
    expect(tx_is(&term, "\033[24;80R"), "split ESC[6n answers ESC[24;80R");
    term_row_text(&term, 0, line);
    expect(line[0] == ' ', "form feed after the probe clears the screen");
    expect(!term_live_contains(&term, "!"), "RIP query is not drawn");
}

static void test_emsi_and_bytes(void) {
    term_t term;
    const uint8_t data[] =
        "\033[2J\033[1;33;40m**EMSI_IRQ8E08\r\n"
        "\033[0;1;36;44mPlease enter your real name:\033[0m";
    uint8_t ff = 0xff;

    term_init(&term);
    term_feed(&term, data, sizeof(data) - 1);
    expect(!term_live_contains(&term, "EMSI"), "EMSI inquiry is not shown");
    expect(term_live_contains(&term, "real name"), "name prompt is shown");
    expect(term.cell[1][0].fg == 14, "bold cyan is color 14");
    expect(term.cell[1][0].bg == 4, "blue background is 4");
    term_feed(&term, &ff, 1);
    expect(term.cell[term.cursor_row][term.cursor_col ? term.cursor_col - 1 : 0].ch == 0xff,
           "0xFF is kept as a CP437 cell, not eaten as IAC");
}

static void test_backspace_echo(void) {
    term_t term;
    const uint8_t data[] = {'A', 'b', 'c', 0x08, 0x20, 0x08};
    char line[TERM_COLS + 1];

    term_init(&term);
    term_feed(&term, data, sizeof(data));
    term_row_text(&term, 0, line);
    expect(line[0] == 'A' && line[1] == 'b' && line[2] == ' ',
           "08 20 08 erases the last character");
    expect(term.col == 2, "cursor sits on the erased cell");
}

static void test_crlf_and_blink(void) {
    term_t term;
    const uint8_t data[] = "\033[5;32mX\033[0m\r\nY\r\n";

    term_init(&term);
    term_feed(&term, data, sizeof(data) - 1);
    expect(term.cell[0][0].ch == 'X' && (term.cell[0][0].attr & TERM_BLINK),
           "SGR 5 sets blink");
    expect(term.cell[0][0].fg == 2, "green foreground");
    expect(term.cell[1][0].ch == 'Y', "CRLF advances one row");
    expect(term.cell[2][0].ch == ' ', "a second CRLF advances one more row");
}

static void test_wrap_and_cup(void) {
    term_t term;
    char wide[90];
    int i;

    term_init(&term);
    for(i = 0; i < 80; i++)
        wide[i] = 'A';
    wide[80] = 'B';
    term_feed(&term, (uint8_t *)wide, 81);
    expect(term.cell[0][79].ch == 'A', "column 80 stays on the first row");
    expect(term.cell[1][0].ch == 'B', "the next character wraps");
    term_feed(&term, (const uint8_t *)"\033[3;4HZ", 7);
    expect(term.cell[2][3].ch == 'Z', "CUP is 1-based");
    term_feed(&term, (const uint8_t *)"\033[s\033[1;1HZ\033[u", 14);
    expect(term.cell[0][0].ch == 'Z', "save/restore still wrote at home");
    expect(term.row == 2 && term.col == 4, "cursor restored after Z");
}

static void test_no_iac_nop(void) {
    term_t term;
    uint8_t buf[48];
    int n;
    term_init(&term);
    term_feed(&term, (const uint8_t *)"\033[6n", 4);
    n = term_take_tx(&term, buf, sizeof(buf));
    expect(n == 8 && buf[0] == 0x1b && memcmp(buf, "\033[24;80R", 8) == 0,
           "CPR is the only automatic reply");
    expect(!(n >= 2 && buf[0] == 0xff && buf[1] == 0xf1), "parser never emits IAC NOP");
}

static void test_poke_timing(void) {
    session_t session;
    uint8_t buf[16];
    int n;
    const uint8_t little[] = {0x1b, 0x5b, 0x21};

    session_init(&session, 0, 0, 1);
    session_poll(&session, 6700);
    n = session_take_tx(&session, buf, sizeof(buf));
    expect(n == 0, "no poke at the live call's 6.7 s first-byte time");
    expect(!session_keys_open(&session, 0), "keys stay closed until the board speaks");
    session_poll(&session, 12000);
    n = session_take_tx(&session, buf, sizeof(buf));
    expect(n == 3 && buf[0] == 0xff && buf[1] == 0xfc && buf[2] == 0x63,
           "one IAC WONT 99 poke after 12 s of silence");
    session_poll(&session, 20000);
    n = session_take_tx(&session, buf, sizeof(buf));
    expect(n == 0, "the poke is not repeated");

    session_init(&session, 0, 0, 1);
    session_rx(&session, little, sizeof(little), 1000);
    session_poll(&session, 1000 + 8000);
    n = session_take_tx(&session, buf, sizeof(buf));
    expect(n == 3 && buf[0] == 0xff, "a stalled probe gets one poke");
}

static void test_garbage_and_busy(void) {
    session_t session;
    const uint8_t part1[] = "AT+NE";
    const uint8_t part2[] = "T1\r\n";
    const uint8_t busy[] = "\r\nSorry, the line is busy. Please try again.\r\n";

    session_init(&session, 0, 0, 1);
    session_rx(&session, part1, sizeof(part1) - 1, 100);
    expect(!session_garbage(&session), "a split modem string is not judged early");
    session_rx(&session, part2, sizeof(part2) - 1, 120);
    expect(session_garbage(&session), "AT+NET1 split across reads still hangs up");

    session_init(&session, 0, 0, 1);
    session_rx(&session, busy, sizeof(busy) - 1, 100);
    expect(session_busy(&session), "busy text is recognized");
    expect(session_keys_open(&session, 0), "busy text is still board data");
}

static int tx_bytes(session_t *session, uint8_t *buf, int cap) {
    return session_take_tx(session, buf, (size_t)cap);
}

static int contains_seq(const uint8_t *buf, int n, const uint8_t *seq, int sn) {
    int i;
    for(i = 0; i + sn <= n; i++) {
        if(memcmp(buf + i, seq, (size_t)sn) == 0)
            return 1;
    }
    return 0;
}

static void test_telnet_and_quirks(void) {
    session_t session;
    uint8_t buf[128];
    int n;
    const uint8_t options[] = {
        0xff, 0xfb, 0x01, 0xff, 0xfb, 0x03, 0xff, 0xfd, 0x18,
        0xff, 0xfd, 0x00, 0xff, 0xfd, 0x17
    };
    const uint8_t again[] = {
        0xff, 0xfb, 0x01, 0xff, 0xfb, 0x03, 0xff, 0xfd, 0x18,
        0xff, 0xfd, 0x00, 0xff, 0xfd, 0x17
    };
    const uint8_t ask[] = {0xff, 0xfa, 0x18, 0x01, 0xff, 0xf0};
    const uint8_t naws_do[] = {0xff, 0xfd, 0x1f};
    const uint8_t banner[] = "\033[2J\033[1;1HDigicom BBS\033[6n";
    const uint8_t do_echo[] = {0xff, 0xfd, 0x01};
    const uint8_t will_ttype[] = {0xff, 0xfb, 0x18};
    const uint8_t wont_23[] = {0xff, 0xfc, 0x17};
    const uint8_t ansi[] = {0xff, 0xfa, 0x18, 0x00, 'A', 'N', 'S', 'I', 0xff, 0xf0};
    const uint8_t naws[] = {0xff, 0xfa, 0x1f, 0x00, 80, 0x00, 25, 0xff, 0xf0};
    const uint8_t nop[] = {0xff, 0xf1};
    uint8_t ff = 0xff;

    session_init(&session, 0, 0, 0);
    session_rx(&session, options, sizeof(options), 100);
    session_rx(&session, again, sizeof(again), 110);
    n = tx_bytes(&session, buf, (int)sizeof(buf));
    expect(contains_seq(buf, n, do_echo, 3), "WILL ECHO is answered DO ECHO");
    expect(contains_seq(buf, n, will_ttype, 3), "DO TERMINAL-TYPE is answered WILL");
    expect(contains_seq(buf, n, wont_23, 3), "an unknown DO is refused with WONT");
    expect(!contains_seq(buf, n, nop, 2), "negotiation does not send IAC NOP");
    expect(n == 15, "a repeated option list is answered once");
    session_rx(&session, ask, sizeof(ask), 120);
    n = tx_bytes(&session, buf, (int)sizeof(buf));
    expect(contains_seq(buf, n, ansi, 10), "TERMINAL-TYPE SEND is answered ANSI");
    session_rx(&session, naws_do, sizeof(naws_do), 130);
    n = tx_bytes(&session, buf, (int)sizeof(buf));
    expect(contains_seq(buf, n, naws, 9), "NAWS reports 80 by 25");
    session_rx(&session, banner, sizeof(banner) - 1, 140);
    n = tx_bytes(&session, buf, (int)sizeof(buf));
    expect(n == 8 && memcmp(buf, "\033[24;80R", 8) == 0, "ESC[6n still answers from a telnet call");
    expect(term_live_contains(&session.term, "Digicom BBS"), "the banner is drawn");
    expect(!term_live_contains(&session.term, "\xff"), "telnet option bytes are not drawn");
    session_poll(&session, 20000);
    n = tx_bytes(&session, buf, (int)sizeof(buf));
    expect(n == 0, "a normal board is not sent the compatibility poke");

    session_init(&session, 0, 0, 1);
    session_rx(&session, options, sizeof(options), 100);
    n = tx_bytes(&session, buf, (int)sizeof(buf));
    expect(n == 0, "the compatibility entry does not answer telnet options");
    session_rx(&session, (const uint8_t *)"\033[6n", 4, 200);
    n = tx_bytes(&session, buf, (int)sizeof(buf));
    expect(n == 8 && memcmp(buf, "\033[24;80R", 8) == 0, "compatibility entry still answers ESC[6n");
    session_init(&session, 0, 0, 1);
    session_rx(&session, &ff, 1, 300);
    expect(session.term.cell[0][0].ch == 0xff,
           "a lone 0xFF on the compatibility entry stays a CP437 cell");
    n = tx_bytes(&session, buf, (int)sizeof(buf));
    expect(n == 0, "a lone 0xFF does not produce a telnet reply");
    session_rx(&session, (const uint8_t *)"**EMSI_IRQ8E08", 14, 400);
    expect(!term_live_contains(&session.term, "EMSI"), "EMSI_IRQ8E08 is still ignored");
}

static void test_utf8(void) {
    term_t term;
    const uint8_t joiner[] = {0xE2, 0x81, 0xA0, 'A'};
    const uint8_t box[] = {0xE2, 0x94, 0x80, 0xC2, 0xBF};
    term_init(&term);
    term_feed(&term, joiner, sizeof(joiner));
    expect(term.cell[0][0].ch == 'A', "a UTF-8 word joiner is not drawn");
    expect(term.col == 1, "the word joiner takes no column");
    term_init(&term);
    term_feed(&term, box, sizeof(box));
    expect(term.cell[0][0].ch == 0xC4, "UTF-8 box drawing becomes CP437");
    expect(term.cell[0][1].ch == 0xC2 && term.cell[0][2].ch == 0xBF,
           "CP437 corner bytes are not read as UTF-8");
}

static void test_incoming_delete_is_a_glyph(void) {
    term_t term;
    term_init(&term);
    term_feed(&term, (const uint8_t *)"\x7f", 1);
    expect(term.cell[0][0].ch == 0x7f, "incoming 0x7F is drawn, not treated as backspace");
    expect(term.col == 1, "incoming 0x7F advances the cursor");
}

static void write_term_ppm(const term_t *term, const char *path) {
    FILE *out;
    int row, col, y, x;
    const unsigned char pal[16][3] = {
        {0, 0, 0}, {170, 0, 0}, {0, 170, 0}, {170, 85, 0},
        {0, 0, 170}, {170, 0, 170}, {0, 170, 170}, {170, 170, 170},
        {85, 85, 85}, {255, 85, 85}, {85, 255, 85}, {255, 255, 85},
        {85, 85, 255}, {255, 85, 255}, {85, 255, 255}, {255, 255, 255}
    };

    out = fopen(path, "wb");
    if(!out)
        return;
    fprintf(out, "P6\n%d %d\n255\n", TERM_COLS * 8, TERM_ROWS * 16);
    for(row = 0; row < TERM_ROWS; row++) {
        for(y = 0; y < 16; y++) {
            for(col = 0; col < TERM_COLS; col++) {
                const term_cell_t *cell = &term->cell[row][col];
                int fg = cell->fg & 15;
                int bg = cell->bg & 7;
                uint8_t bits = font_cp437[cell->ch][y];
                if((cell->attr & TERM_BLINK) && (y & 4))
                    fg = bg;
                for(x = 0; x < 8; x++) {
                    int on = bits & (1 << x);
                    const unsigned char *rgb = pal[on ? fg : bg];
                    fwrite(rgb, 1, 3, out);
                }
            }
        }
    }
    fclose(out);
}

static void write_preview(void) {
    static const uint8_t art[] =
        "\033[2J\033[1;1H\033[1;36m"
        "\xda\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xbf\r\n"
        "\xba Windows Source \xba\r\n"
        "\xc0\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xd9\r\n"
        "\033[0;5;33mGuest login\033[0m\r\n"
        "\033[1;37;44mPlease enter your real name:\033[0m";
    term_t term;
    term_init(&term);
    term_feed(&term, art, sizeof(art) - 1);
    write_term_ppm(&term, "/tmp/dreamtelnet-preview.ppm");
}

static void write_telnet_shot(void) {
    session_t session;
    const uint8_t options[] = {
        0xff, 0xfb, 0x01, 0xff, 0xfb, 0x03, 0xff, 0xfd, 0x18,
        0xff, 0xfd, 0x00, 0xff, 0xfd, 0x17, 0xff, 0xfa, 0x18, 0x01, 0xff, 0xf0
    };
    const uint8_t banner[] =
        "\033[2J\033[1;1H\033[1;36mDigicom BBS\033[0m\r\n"
        "\033[1;37mDetecting terminal emulation\033[0m\r\n"
        "\033[0m\xe2\x81\xa0\xe2\x94\x80\xe2\x94\x80 ANSI\r\n";
    session_init(&session, 0, 0, 0);
    session_rx(&session, options, sizeof(options), 10);
    session_rx(&session, banner, sizeof(banner) - 1, 20);
    write_term_ppm(&session.term, "/tmp/telnet-clean.ppm");
}

int main(void) {
    test_split_cpr();
    test_emsi_and_bytes();
    test_backspace_echo();
    test_crlf_and_blink();
    test_wrap_and_cup();
    test_no_iac_nop();
    test_poke_timing();
    test_garbage_and_busy();
    test_telnet_and_quirks();
    test_utf8();
    test_incoming_delete_is_a_glyph();
    write_preview();
    write_telnet_shot();
    if(failures) {
        fprintf(stderr, "%d failure(s)\n", failures);
        return 1;
    }
    printf("term tests passed\n");
    return 0;
}
