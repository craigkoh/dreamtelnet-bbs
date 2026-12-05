#include "phonebook.h"
#include "bbs_flags.h"
#include "vmusave.h"

#include <kos.h>
#include <stdio.h>
#include <string.h>

/* Checked from this network on 5 Dec 2026. Each public service accepted a TCP
   connection and sent a banner. The Windows Source is the shipped default and
   is not probed with a connect-and-close (that can disturb its one line). */
static void add_entry(book_t *book, const char *name, const char *host,
                      unsigned port, const char *note) {
    pb_entry_t *entry;
    if(book->count >= PB_MAX)
        return;
    entry = &book->entry[book->count++];
    memset(entry, 0, sizeof(*entry));
    snprintf(entry->name, sizeof(entry->name), "%s", name);
    snprintf(entry->host, sizeof(entry->host), "%s", host);
    snprintf(entry->note, sizeof(entry->note), "%s", note);
    entry->port = (uint16_t)port;
}

void book_defaults(book_t *book) {
    memset(book, 0, sizeof(*book));
    book->quiet = QUIET_UNTIL_DATA;
    book->net_pref = NET_BBA;
    book->sound = 1;
    add_entry(book, "The Windows Source BBS", "bbs.windowssourcebbs.com",
              2323, "ANSI BBS");
    add_entry(book, "Star Wars", "towel.blinkenlights.nl", 23, "ASCII movie");
    add_entry(book, "Telehack", "telehack.com", 23, "Simulated ARPANET");
    add_entry(book, "Level 29", "bbs.fozztexx.com", 23, "Public BBS");
    add_entry(book, "Synchronet", "bbs.synchro.net", 23, "BBS software demo");
#ifdef BBS_HOST
    snprintf(book->entry[0].host, sizeof(book->entry[0].host), "%s", BBS_HOST);
#endif
#ifdef BBS_PORT
    book->entry[0].port = BBS_PORT;
#endif
}

static int usable(const pb_entry_t *entry) {
    int i;
    if(!entry->name[0] || !entry->host[0] || entry->port < 1)
        return 0;
    for(i = 0; entry->host[i]; i++) {
        unsigned char ch = (unsigned char)entry->host[i];
        if(ch < 33 || ch > 126)
            return 0;
    }
    return 1;
}

typedef struct book_save {
    char magic[4];
    uint16_t version;
    uint16_t count;
    uint16_t def_index;
    uint16_t scheme;
    uint16_t local_echo;
    uint16_t backspace_is_del;
    uint16_t net_pref;
    uint16_t quiet;
    pb_entry_t entry[PB_MAX];
    uint16_t sound;
} book_save_t;

void book_load(book_t *book) {
    maple_device_t *card;
    book_save_t saved;
    int port = -1, unit = -1, got, i, count;

    book_defaults(book);
    card = vmusave_card(&port, &unit);
    if(!card)
        return;
    memset(&saved, 0, sizeof(saved));
    got = vmusave_read(card, "DTELNET", &saved, sizeof(saved));
    if(got < 16 || memcmp(saved.magic, "DTL2", 4) || saved.version != 2)
        return;
    count = saved.count;
    if(count < 1 || count > PB_MAX)
        return;
    book->count = 0;
    for(i = 0; i < count; i++) {
        if(!usable(&saved.entry[i]))
            continue;
        book->entry[book->count++] = saved.entry[i];
    }
    if(!book->count) {
        book_defaults(book);
        return;
    }
    book->def_index = saved.def_index < book->count ? saved.def_index : 0;
    book->scheme = saved.scheme <= SCHEME_GREEN ? saved.scheme : SCHEME_CLASSIC;
    book->local_echo = saved.local_echo ? 1 : 0;
    book->backspace_is_del = saved.backspace_is_del ? 1 : 0;
    book->net_pref = saved.net_pref <= NET_MODEM ? saved.net_pref : NET_BBA;
    book->quiet = saved.quiet <= QUIET_8S ? saved.quiet : QUIET_UNTIL_DATA;
    book->sound = 1;
    if(got >= (int)sizeof(saved))
        book->sound = saved.sound ? 1 : 0;
    book->dirty = 0;
    printf("dreamtelnet: loaded phone book from VMU %c%d\n", 'A' + port, unit);
}

void book_save(book_t *book) {
    maple_device_t *card;
    vmu_pkg_t pkg;
    book_save_t saved;
    int port = -1, unit = -1;

    if(!book->dirty)
        return;
    card = vmusave_card(&port, &unit);
    if(!card)
        return;
    memset(&saved, 0, sizeof(saved));
    memcpy(saved.magic, "DTL2", 4);
    saved.version = 2;
    saved.count = (uint16_t)book->count;
    saved.def_index = (uint16_t)book->def_index;
    saved.scheme = (uint16_t)book->scheme;
    saved.local_echo = (uint16_t)book->local_echo;
    saved.backspace_is_del = (uint16_t)book->backspace_is_del;
    saved.net_pref = (uint16_t)book->net_pref;
    saved.quiet = (uint16_t)book->quiet;
    saved.sound = (uint16_t)(book->sound ? 1 : 0);
    memcpy(saved.entry, book->entry, sizeof(saved.entry));
    vmusave_header(&pkg, "DREAMTELNET", "DreamTelnet BBS", "DreamTelnet BBS");
    if(vmusave_write(card, "DTELNET", &pkg, &saved, sizeof(saved)) == 0) {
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
