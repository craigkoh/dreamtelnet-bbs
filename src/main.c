#include "bbs_flags.h"
#ifdef DREAMTELNET_MODEM
#include "dialup.h"
#endif
#include "draw.h"
#include "input.h"
#include "net.h"
#include "osk.h"
#include "phonebook.h"
#include "session.h"
#include "softreset.h"
#include "sound.h"
#include "telnet.h"
#include "term.h"
#include "ui.h"
#include "vmu_banner.h"

#include <kos.h>
#include <stdio.h>
#include <string.h>

KOS_INIT_FLAGS(INIT_DEFAULT | INIT_NET);

static int running = 1;
static int fd = -1;
static int modem_link;
static int line_closed;
static uint64_t block_until;
static uint64_t connected_at;
static uint64_t first_rx_at;
static uint64_t last_user_at;
static uint64_t last_rx_change;
static book_t book;
static ui_t ui;
static session_t session;
static char call_name[28];
static char call_host[60];
static int call_port;
static int call_quirks;
static osk_t osk;

#ifdef DREAMTELNET_MODEM
static int dial_progress(dialup_stage_t stage) {
    input_event_t events[8];
    int count, i;
    snprintf(ui.status, sizeof(ui.status),
             stage == DIALUP_DIALING ? "Dialing the modem. B cancels." :
             stage == DIALUP_NEGOTIATING ? "Connecting. B cancels." :
             "Looking for a modem. B cancels.");
    ui.dirty = 1;
    ui_draw(&ui, &book, call_name, 1);
    draw_present();
    count = input_poll(events, 8);
    for(i = 0; i < count; i++) {
        if(events[i].kind == INPUT_BACK || events[i].kind == INPUT_ESC ||
           events[i].kind == INPUT_QUIT)
            return 1;
    }
    return 0;
}
#endif

#ifdef DREAMTELNET_MODEM
static const char *dial_message(dialup_error_t error) {
    switch(error) {
        case DIALUP_ERR_NO_MODEM: return "No modem was found.";
        case DIALUP_ERR_NO_DIAL_TONE: return "No dial tone. Check the DreamPi line.";
        case DIALUP_ERR_NO_ANSWER: return "No answer. Check the DreamPi.";
        case DIALUP_ERR_DIAL: return "The modem could not dial.";
        case DIALUP_ERR_PPP: return "PPP did not connect.";
        case DIALUP_ERR_PPP_SETUP: return "PPP did not start.";
        case DIALUP_ERR_NO_DNS: return "Connected, but there is no DNS.";
        case DIALUP_ERR_NO_ADDRESS: return "PPP came up without an address.";
        case DIALUP_ERR_CANCELED: return "Dialing canceled.";
        case DIALUP_ERR_SETTINGS: return "The saved dial number cannot be used.";
        default: return "The modem did not connect.";
    }
}

static int use_modem(void) {
    if(book.net_pref == NET_MODEM)
        return 1;
    if(book.net_pref == NET_AUTO && !net_ethernet_present())
        return 1;
    return 0;
}
#endif

static void hangup(const char *why) {
    sound_stop();
    vmu_banner_clear();
    if(fd >= 0) {
        net_close(fd);
        fd = -1;
    }
    line_closed = 1;
    ui.help = 0;
    if(why && why[0]) {
        snprintf(ui.status, sizeof(ui.status), "%s", why);
        printf("dreamtelnet: %s\n", why);
    }
    ui.dirty = 1;
}

static int link_up(void) {
    char link[80];
    uint64_t start = timer_ms_gettime64();

#ifdef DREAMTELNET_MODEM
    if(use_modem()) {
        dialup_error_t error;
        if(net_ethernet_present()) {
            snprintf(ui.status, sizeof(ui.status),
                     "Unplug the broadband adapter to use the modem.");
            return 0;
        }
        modem_link = 1;
        printf("dreamtelnet: dialing\n");
        error = dialup_connect("dreamtelnet", DIALUP_REQUIRE_DNS, dial_progress);
        if(error != DIALUP_OK) {
            snprintf(ui.status, sizeof(ui.status), "%s", dial_message(error));
            printf("dreamtelnet: dial failed\n");
            return 0;
        }
    }
    else
#endif
    {
        modem_link = 0;
        if(!net_ethernet_present()) {
            snprintf(ui.status, sizeof(ui.status), "No broadband adapter is connected.");
            return 0;
        }
        while(!net_has_address() && timer_ms_gettime64() - start < 8000)
            thd_sleep(50);
        if(!net_has_address()) {
            snprintf(ui.status, sizeof(ui.status), "The adapter has no address yet.");
            return 0;
        }
    }
    net_ensure_dns();
    net_format_link(link, sizeof(link));
    printf("dreamtelnet: link %s\n", link);
    return 1;
}

static int connect_host(void) {
    char err[80];
    int attempt;
    err[0] = '\0';
    for(attempt = 0; attempt < 2; attempt++) {
        fd = net_connect(call_host, call_port, modem_link ? 20000 : 12000,
                         err, sizeof(err));
        if(fd >= 0 || attempt == 1 || !strstr(err, "DNS"))
            break;
        net_use_public_dns();
    }
    if(fd < 0) {
        snprintf(ui.status, sizeof(ui.status), "Could not call: %s",
                 err[0] ? err : "failed");
        printf("dreamtelnet: %s\n", ui.status);
        return 0;
    }
    return 1;
}

static void begin_call(int index) {
    const pb_entry_t *entry;
    uint64_t now = timer_ms_gettime64();
    if(index < 0 || index >= book.count)
        return;
    if(now < block_until) {
        snprintf(ui.status, sizeof(ui.status), "Wait a moment before calling again.");
        ui.screen = SCR_TITLE;
        ui.dirty = 1;
        return;
    }
    entry = &book.entry[index];
    snprintf(call_name, sizeof(call_name), "%s", entry->name);
    snprintf(call_host, sizeof(call_host), "%s", entry->host);
    call_port = entry->port;
    call_quirks = (entry->flags & PB_FLAG_QUIRKS) ? 1 : 0;
    osk.open = 0;
    if(fd >= 0)
        hangup("");
    line_closed = 0;
    ui.help = 0;
    ui.screen = SCR_TITLE;
    snprintf(ui.status, sizeof(ui.status), "Calling %s", call_name);
    ui.dirty = 1;
    ui_draw(&ui, &book, call_name, 1);
    draw_present();
    if(book.sound)
        sound_dial();
    if(!link_up() || !connect_host()) {
        sound_stop();
        ui.screen = SCR_TITLE;
        ui.dirty = 1;
        return;
    }
    session_init(&session, (uint32_t)timer_ms_gettime64(), book_quiet_ms(&book),
                 call_quirks);
    vmu_banner_show(call_name);
    connected_at = timer_ms_gettime64();
    first_rx_at = 0;
    last_user_at = 0;
    last_rx_change = connected_at;
    ui.screen = SCR_CALL;
    ui.status[0] = '\0';
    ui.dirty = 1;
    book_save(&book);
    printf("dreamtelnet: connected to %s\n", call_name);
}

static void send_user(const uint8_t *data, size_t length) {
    uint8_t wire[256];
    const uint8_t *payload = data;
    size_t payload_len = length;
    uint64_t now = timer_ms_gettime64();
    if(fd < 0 || line_closed || !session_keys_open(&session, (uint32_t)now))
        return;
    if(!call_quirks && length > 0) {
        int escaped = telnet_escape(data, length, wire, sizeof(wire));
        if(escaped > 0) {
            payload = wire;
            payload_len = (size_t)escaped;
        }
    }
    if(net_send(fd, payload, payload_len) < 0) {
        hangup("Could not send.");
        return;
    }
    last_user_at = now;
    session_note_user(&session);
    if(book.local_echo)
        term_feed(&session.term, data, length);
}

static void send_fkey(int number) {
    static const int code[] = {11, 12, 13, 14, 15, 17, 18, 19, 20, 21};
    char seq[8];
    int length;
    if(number < 1 || number > 10)
        return;
    length = snprintf(seq, sizeof(seq), "\033[%d~", code[number - 1]);
    if(length > 0)
        send_user((const uint8_t *)seq, (size_t)length);
}

static void send_key(unsigned char byte) {
    send_user(&byte, 1);
}

static void send_arrow(char letter) {
    uint8_t seq[3] = {0x1b, '[', (uint8_t)letter};
    send_user(seq, 3);
}

static void echo_backspace(void) {
    const uint8_t wipe[] = {0x08, ' ', 0x08};
    if(book.local_echo)
        term_feed(&session.term, wipe, sizeof(wipe));
}

static void handle_call_key(const input_event_t *event) {
    uint64_t now = timer_ms_gettime64();
    if(ui.help) {
        if(event->kind == INPUT_CHAR && (event->byte == 'h' || event->byte == 'H'))
            hangup("Hung up.");
        else if(event->kind == INPUT_CONNECT)
            hangup("Hung up.");
        else if(event->kind == INPUT_MENU || event->kind == INPUT_ESC ||
                event->kind == INPUT_BACK || event->kind == INPUT_QUIT)
            ui.help = 0;
        ui.dirty = 1;
        return;
    }
    if(line_closed) {
        if(event->kind == INPUT_ENTER || event->kind == INPUT_CONNECT ||
           event->kind == INPUT_BACK || event->kind == INPUT_ESC ||
           event->kind == INPUT_QUIT) {
            ui.screen = SCR_TITLE;
            ui.dirty = 1;
        }
        return;
    }
    if(osk.open) {
        unsigned char typed = 0;
        int action = osk_handle(&osk, event, &typed);
        if(action == OSK_CHAR)
            send_key(typed);
        else if(action == OSK_ENTER) {
            send_key(0x0d);
            if(book.local_echo)
                term_feed(&session.term, (const uint8_t *)"\n", 1);
        }
        else if(action == OSK_BACKSPACE) {
            send_key(book.backspace_is_del ? 0x7f : 0x08);
            echo_backspace();
        }
        ui.dirty = 1;
        return;
    }
    if(event->kind == INPUT_MENU || event->kind == INPUT_QUIT) {
        ui.help = 1;
        ui.dirty = 1;
        return;
    }
    if(event->kind == INPUT_PGUP || event->kind == INPUT_LTRIG) {
        term_scroll_view(&session.term, 12);
        return;
    }
    if(event->kind == INPUT_PGDN || event->kind == INPUT_RTRIG) {
        term_scroll_view(&session.term, -12);
        return;
    }
    if(event->kind == INPUT_END) {
        term_view_live(&session.term);
        return;
    }
    if(event->kind == INPUT_Y && !input_keyboard_connected()) {
        osk.open = 1;
        osk.row = 0;
        osk.col = 0;
        ui.dirty = 1;
        return;
    }
    if(event->kind == INPUT_Y || event->kind == INPUT_X) {
        term_scroll_view(&session.term, event->kind == INPUT_Y ? 12 : -12);
        return;
    }
    if(!session_keys_open(&session, (uint32_t)now)) {
        if(event->kind == INPUT_UP)
            term_scroll_view(&session.term, 12);
        else if(event->kind == INPUT_DOWN)
            term_scroll_view(&session.term, -12);
        return;
    }
    term_view_live(&session.term);
    if(event->kind == INPUT_FKEY)
        send_fkey(event->byte);
    else if(event->kind == INPUT_UP)
        send_arrow('A');
    else if(event->kind == INPUT_DOWN)
        send_arrow('B');
    else if(event->kind == INPUT_RIGHT)
        send_arrow('C');
    else if(event->kind == INPUT_LEFT)
        send_arrow('D');
    else if(event->kind == INPUT_ENTER) {
        send_key(0x0d);
        if(book.local_echo)
            term_feed(&session.term, (const uint8_t *)"\n", 1);
    }
    else if(event->kind == INPUT_BACKSPACE) {
        send_key(book.backspace_is_del ? 0x7f : 0x08);
        echo_backspace();
    }
    else if(event->kind == INPUT_DELETE)
        send_key(0x7f);
    else if(event->kind == INPUT_CHAR)
        send_key(event->byte);
}

static void draw_call(int blink_on) {
    term_cell_t cells[TERM_ROWS][TERM_COLS];
    char line[96];
    int scrolled = term_visible(&session.term, cells);
    int crow = scrolled || ui.help ? -1 : session.term.cursor_row;
    int ccol = scrolled || ui.help ? -1 : session.term.cursor_col;
    uint64_t now = timer_ms_gettime64();
    uint64_t idle_base = last_user_at ? last_user_at : first_rx_at;
    draw_set_scheme(book.scheme);
    draw_clear();
    draw_terminal(cells, crow, ccol, !scrolled && !ui.help && !line_closed, blink_on);
    if(line_closed)
        snprintf(line, sizeof(line), "%s", ui.status[0] ? ui.status : "Call ended. Enter returns.");
    else if(!session_keys_open(&session, (uint32_t)now))
        snprintf(line, sizeof(line), "Calling %s", call_name);
    else if(idle_base && now - idle_base > 150000)
        snprintf(line, sizeof(line), "Quiet for a while. Press a key if you are still there.");
    else
        snprintf(line, sizeof(line), "%s", call_name);
    draw_text(16, 8, line, 14, 0);
    if(osk.open)
        osk_draw(&osk);
    else if(!ui.help)
        draw_text(16, 448, scrolled ? "Scrollback. R or Page Down returns." :
                  input_keyboard_connected() ?
                  "F1-F10 functions. L/R scroll. F12 help" :
                  "Y keyboard. Pad sends arrows. L/R scroll. F12 help",
                  8, 0);
    if(ui.help)
        ui_draw_help(&book);
}

static void service_socket(uint64_t now) {
    uint8_t buf[1024];
    uint8_t tx[64];
    int got, out;
    char err[64];
    if(fd < 0)
        return;
    got = net_recv(fd, buf, sizeof(buf), err, sizeof(err));
    if(got == 0 || got == -2) {
        if(!line_closed)
            hangup(session_busy(&session) ?
                   "The line is busy. Wait a minute." : "The other side hung up.");
        if(session_busy(&session) || session_garbage(&session))
            block_until = now + 60000;
        return;
    }
    if(got > 0) {
        session_rx(&session, buf, (size_t)got, (uint32_t)now);
        last_rx_change = now;
        if(!first_rx_at) {
            first_rx_at = now;
            sound_stop();
            printf("dreamtelnet: first byte at %llu ms (%d bytes)\n",
                   (unsigned long long)(now - connected_at), got);
        }
        if(session_garbage(&session)) {
            hangup("The service sent modem setup text. Hung up.");
            block_until = now + 60000;
            return;
        }
    }
    session_poll(&session, (uint32_t)now);
    out = session_take_tx(&session, tx, sizeof(tx));
    if(out > 0 && net_send(fd, tx, (size_t)out) < 0)
        hangup("Could not send.");
    net_flush(fd);
}

#ifdef BBS_CAPTURE
static int capture_started;
static int capture_dumped;
static uint64_t capture_hangup_at;
#ifdef BBS_FIXTURE
static int fixture_step;
static uint64_t fixture_next;
#endif

static void capture_poll(uint64_t now) {
    if(fd < 0 || line_closed)
        return;
    if(!capture_dumped && first_rx_at && session.rx_bytes > 200 &&
       term_live_contains(&session.term, "real name") &&
       (uint32_t)(now - last_rx_change) > 500) {
        printf("dreamtelnet: STATE logo\n");
        printf("dreamtelnet: glyphs high blink check rx=%d\n", session.rx_bytes);
        capture_dumped = 1;
#ifdef BBS_FIXTURE
        fixture_next = now + 2500;
#else
        capture_hangup_at = now + 2000;
#endif
    }
#ifdef BBS_FIXTURE
    if(capture_dumped && now >= fixture_next && fixture_step < 4) {
        if(fixture_step == 0 && term_live_contains(&session.term, "real name")) {
            const uint8_t guest[] = {'G', 'u', 'e', 's', 't', 0x0d};
            send_user(guest, sizeof(guest));
            printf("dreamtelnet: STATE guest-sent\n");
            fixture_step = 1;
            fixture_next = now + 400;
        }
        else if(fixture_step >= 1 && term_live_contains(&session.term, "password")) {
            printf("dreamtelnet: password prompt, not sending one\n");
            capture_hangup_at = now + 200;
            fixture_step = 4;
        }
        else if((fixture_step == 1 || fixture_step == 2) &&
                (term_live_contains(&session.term, "fourm") ||
                 term_live_contains(&session.term, "forum menu"))) {
            send_key('G');
            printf("dreamtelnet: STATE goodbye\n");
            fixture_step = 3;
            fixture_next = now + 400;
        }
        else if(fixture_step == 3 && (term_live_contains(&session.term, "to exit") ||
                                      term_live_contains(&session.term, "<o>"))) {
            send_key('O');
            printf("dreamtelnet: STATE logoff\n");
            fixture_step = 4;
            capture_hangup_at = now + 400;
        }
    }
#endif
    if(capture_hangup_at && now >= capture_hangup_at) {
        printf("dreamtelnet: STATE done\n");
        hangup("capture done");
        running = 0;
    }
}
#endif

#ifdef BBS_TOUR
static void tour(uint64_t now) {
    static int step;
    static const int at[] = {2000, 4000, 6000, 8500, 11000, 13500, 15500};
    static const char *const mark[] = {
        "STATE title", "STATE menu", "STATE book", "STATE edit",
        "STATE settings", "STATE about", "STATE tour-done"
    };
    if(step >= 7 || now < (uint64_t)at[step])
        return;
    if(step == 0) {
        ui.screen = SCR_TITLE;
        ui.menu = 0;
    }
    else if(step == 1) {
        ui.screen = SCR_TITLE;
        ui.menu = 1;
    }
    else if(step == 2) {
        ui.screen = SCR_BOOK;
        ui.list_i = 0;
    }
    else if(step == 3)
        ui_open_edit(&ui, &book, 0, 0);
    else if(step == 4) {
        ui.screen = SCR_SETTINGS;
        ui.field = 0;
    }
    else if(step == 5)
        ui.screen = SCR_ABOUT;
    ui.dirty = 1;
    printf("dreamtelnet: %s\n", mark[step]);
    if(step == 6)
        running = 0;
    step++;
}
#endif

int main(int argc, char **argv) {
    int last_blink = -1;
    (void)argc;
    (void)argv;
    setvbuf(stdout, NULL, _IOLBF, 0);
    vid_set_mode(DM_640x480, PM_RGB565);
    vid_border_color(0, 0, 0);
    book_load(&book);
    ui_init(&ui);
    osk_init(&osk);
    sound_init();
    if(book.sound)
        sound_chime();
    printf("dreamtelnet: ready v%s\n", APP_VERSION);

    while(running) {
        input_event_t events[8];
        int count, i, action, blink_on;
        uint64_t now = timer_ms_gettime64();
        int reset = softreset_poll(ui.screen == SCR_TITLE);

        if(reset == SOFTRESET_QUIT) {
            running = 0;
            break;
        }
        if(reset == SOFTRESET_TITLE && ui.screen == SCR_CALL)
            hangup("Soft reset.");

        service_socket(now);
#ifdef BBS_TOUR
        tour(now);
#endif
#ifdef BBS_CAPTURE
#ifndef BBS_TOUR
        if(!capture_started && fd < 0 && !line_closed && now > 1500) {
            if(book.net_pref != NET_MODEM && net_ethernet_present() &&
               !net_has_address() && now < 12000) {
                snprintf(ui.status, sizeof(ui.status), "Waiting for the adapter.");
            }
            else {
                capture_started = 1;
                begin_call(book.def_index);
            }
        }
        if(ui.screen == SCR_CALL)
            capture_poll(now);
#endif
#endif
        count = input_poll(events, 8);
        for(i = 0; i < count && running; i++) {
            if(ui.screen == SCR_CALL)
                handle_call_key(&events[i]);
            else {
                action = ui_handle(&ui, &book, &events[i]);
                if(action == UI_CALL)
                    begin_call(ui.call_index);
                else if(action == UI_QUIT)
                    running = 0;
            }
        }
        if(ui.screen != SCR_CALL && book.dirty)
            book_save(&book);

#ifdef DREAMTELNET_MODEM
        if(modem_link && ui.screen == SCR_CALL && fd >= 0 && dialup_dropped())
            hangup("The modem hung up.");
#endif

        blink_on = (int)((now / 500) & 1);
        if(ui.screen == SCR_CALL) {
            if(session.term.dirty || ui.dirty || blink_on != last_blink) {
                draw_call(blink_on);
                draw_present();
                session.term.dirty = 0;
                ui.dirty = 0;
                last_blink = blink_on;
            }
        }
        else if(ui.dirty || blink_on != last_blink) {
            ui_draw(&ui, &book, call_name, blink_on);
            draw_present();
            ui.dirty = 0;
            last_blink = blink_on;
        }
        thd_sleep(8);
    }

    if(fd >= 0)
        net_close(fd);
#ifdef DREAMTELNET_MODEM
    if(modem_link)
        dialup_hang_up();
#endif
    sound_stop();
    book_save(&book);
    printf("dreamtelnet: clean shutdown\n");
    softreset_leave();
    return 0;
}
