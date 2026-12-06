#include "phonebook.h"
#include "bbs_flags.h"
#include "vmusave.h"

#include <kos.h>
#include <stdio.h>
#include <string.h>

/* The Windows Source stays the default. It is not probed with a
   connect-and-close. Digicom is listed by hostname only. */
void book_defaults(book_t *book) {
    book_builtin_fill(book);
#ifdef BBS_HOST
    snprintf(book->entry[0].host, sizeof(book->entry[0].host), "%s", BBS_HOST);
#endif
#ifdef BBS_PORT
    book->entry[0].port = BBS_PORT;
#endif
}

void book_load(book_t *book) {
    maple_device_t *card;
    unsigned char raw[4600];
    int port = -1, unit = -1, got;

    book_defaults(book);
    card = vmusave_card(&port, &unit);
    if(!card)
        return;
    memset(raw, 0, sizeof(raw));
    got = vmusave_read(card, "DTELNET", raw, sizeof(raw));
    if(!book_decode(book, raw, got))
        return;
    printf("dreamtelnet: loaded phone book from VMU %c%d\n", 'A' + port, unit);
}

void book_save(book_t *book) {
    maple_device_t *card;
    vmu_pkg_t pkg;
    unsigned char raw[4600];
    int port = -1, unit = -1, bytes;

    if(!book->dirty)
        return;
    card = vmusave_card(&port, &unit);
    if(!card)
        return;
    bytes = book_encode(book, raw, (int)sizeof(raw));
    if(bytes < 1)
        return;
    vmusave_header(&pkg, "DREAMTELNET", "DreamTelnet BBS", "DreamTelnet BBS");
    if(vmusave_write(card, "DTELNET", &pkg, raw, (size_t)bytes) == 0) {
        book->dirty = 0;
        printf("dreamtelnet: saved phone book on VMU %c%d\n", 'A' + port, unit);
    }
}

int book_quiet_ms(const book_t *book) {
    switch(book->quiet) {
        case QUIET_NONE: return -1;
        case QUIET_2S: return 2000;
        case QUIET_8S: return 8000;
        default: return 0;
    }
}

const char *book_scheme_name(int scheme) {
    switch(scheme) {
        case SCHEME_BLUE: return "Blue";
        case SCHEME_AMBER: return "Amber";
        case SCHEME_GREEN: return "Green";
        default: return "Classic";
    }
}

const char *book_quiet_name(int quiet) {
    switch(quiet) {
        case QUIET_NONE: return "Type at once";
        case QUIET_2S: return "Wait 2 seconds";
        case QUIET_8S: return "Wait 8 seconds";
        default: return "Wait until they speak";
    }
}

const char *book_net_name(int pref) {
    switch(pref) {
        case NET_BBA: return "Broadband";
        case NET_MODEM: return "Modem";
        default: return "Auto";
    }
}

const char *book_backspace_name(int is_del) {
    return is_del ? "Delete" : "Backspace";
}
