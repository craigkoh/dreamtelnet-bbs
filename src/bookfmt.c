#include "phonebook.h"

#include <stdio.h>
#include <string.h>

typedef struct __attribute__((packed)) v2_entry {
    char name[28];
    char host[60];
    char note[36];
    uint16_t port;
} v2_entry_t;

typedef struct __attribute__((packed)) v2_save {
    char magic[4];
    uint16_t version;
    uint16_t count;
    uint16_t def_index;
    uint16_t scheme;
    uint16_t local_echo;
    uint16_t backspace_is_del;
    uint16_t net_pref;
    uint16_t quiet;
    v2_entry_t entry[12];
    uint16_t sound;
} v2_save_t;

typedef struct __attribute__((packed)) v3_entry {
    char name[28];
    char host[60];
    char note[36];
    uint16_t port;
    uint16_t flags;
} v3_entry_t;

typedef struct __attribute__((packed)) v3_save {
    char magic[4];
    uint16_t version;
    uint16_t count;
    uint16_t def_index;
    uint16_t scheme;
    uint16_t local_echo;
    uint16_t backspace_is_del;
    uint16_t net_pref;
    uint16_t quiet;
    uint16_t sound;
    v3_entry_t entry[PB_MAX];
} v3_save_t;

static int usable_host(const char *host, unsigned port) {
    int i;
    if(!host[0] || port < 1 || port > 65535)
        return 0;
    for(i = 0; host[i]; i++) {
        unsigned char ch = (unsigned char)host[i];
        if(ch < 33 || ch > 126)
            return 0;
    }
    return 1;
}

static void put_entry(book_t *book, const char *name, const char *host,
                      unsigned port, const char *note, unsigned flags) {
    pb_entry_t *entry;
    if(book->count >= PB_MAX)
        return;
    entry = &book->entry[book->count++];
    memset(entry, 0, sizeof(*entry));
    snprintf(entry->name, sizeof(entry->name), "%s", name);
    snprintf(entry->host, sizeof(entry->host), "%s", host);
    snprintf(entry->note, sizeof(entry->note), "%s", note);
    entry->port = (uint16_t)port;
    entry->flags = (uint16_t)flags;
}

static int same_board(const pb_entry_t *entry, const char *host, unsigned port) {
    return entry->port == port && strcmp(entry->host, host) == 0;
}

static void mark_known_quirks(pb_entry_t *entry) {
    if(same_board(entry, "bbs.windowssourcebbs.com", 2323))
        entry->flags = (uint16_t)(entry->flags | PB_FLAG_QUIRKS);
    else
        entry->flags = (uint16_t)(entry->flags & ~PB_FLAG_QUIRKS);
}

void book_builtin_fill(book_t *book) {
    memset(book, 0, sizeof(*book));
    book->quiet = QUIET_UNTIL_DATA;
    book->net_pref = NET_AUTO;
    book->sound = 1;
    put_entry(book, "The Windows Source BBS", "bbs.windowssourcebbs.com",
              2323, "ANSI BBS", PB_FLAG_QUIRKS);
    put_entry(book, "Digicom BBS", "bbs.digicombbs.com",
              2323, "ANSI BBS", 0);
    put_entry(book, "Star Wars", "towel.blinkenlights.nl", 23, "ASCII movie", 0);
    put_entry(book, "Telehack", "telehack.com", 23, "Simulated ARPANET", 0);
    put_entry(book, "Level 29", "bbs.fozztexx.com", 23, "Public BBS", 0);
    put_entry(book, "Synchronet", "bbs.synchro.net", 23, "BBS software demo", 0);
}

void book_add_builtins(book_t *book) {
    book_t stock;
    int i, n;
    book_builtin_fill(&stock);
    for(i = 0; i < stock.count; i++) {
        int found = 0;
        for(n = 0; n < book->count; n++) {
            if(same_board(&book->entry[n], stock.entry[i].host, stock.entry[i].port)) {
                found = 1;
                if(stock.entry[i].flags & PB_FLAG_QUIRKS)
                    book->entry[n].flags =
                        (uint16_t)(book->entry[n].flags | PB_FLAG_QUIRKS);
            }
        }
        if(!found) {
            put_entry(book, stock.entry[i].name, stock.entry[i].host,
                      stock.entry[i].port, stock.entry[i].note,
                      stock.entry[i].flags);
            book->dirty = 1;
        }
    }
}

void book_restore_entries(book_t *book) {
    int scheme = book->scheme;
    int local_echo = book->local_echo;
    int backspace_is_del = book->backspace_is_del;
    int net_pref = book->net_pref;
    int quiet = book->quiet;
    int sound = book->sound;
    book_builtin_fill(book);
    book->scheme = scheme;
    book->local_echo = local_echo;
    book->backspace_is_del = backspace_is_del;
    book->net_pref = net_pref;
    book->quiet = quiet;
    book->sound = sound;
    book->dirty = 1;
}

static int copy_text(char *dest, size_t dest_n, const char *src, size_t src_n) {
    size_t i, n = 0;
    while(n < src_n && src[n])
        n++;
    if(n >= dest_n)
        return 0;
    for(i = 0; i < n; i++)
        dest[i] = src[i];
    dest[n] = '\0';
    return 1;
}

static int take_v2_entry(pb_entry_t *dest, const v2_entry_t *src) {
    memset(dest, 0, sizeof(*dest));
    if(!copy_text(dest->name, sizeof(dest->name), src->name, sizeof(src->name)))
        return 0;
    if(!copy_text(dest->host, sizeof(dest->host), src->host, sizeof(src->host)))
        return 0;
    if(!copy_text(dest->note, sizeof(dest->note), src->note, sizeof(src->note)))
        return 0;
    dest->port = src->port;
    mark_known_quirks(dest);
    return usable_host(dest->host, dest->port) && dest->name[0];
}

static void apply_settings(book_t *book, unsigned scheme, unsigned echo,
                           unsigned backspace, unsigned net, unsigned quiet,
                           unsigned sound, unsigned def_index) {
    book->scheme = scheme <= SCHEME_GREEN ? (int)scheme : SCHEME_CLASSIC;
    book->local_echo = echo ? 1 : 0;
    book->backspace_is_del = backspace ? 1 : 0;
    book->net_pref = net <= NET_MODEM ? (int)net : NET_AUTO;
    book->quiet = quiet <= QUIET_8S ? (int)quiet : QUIET_UNTIL_DATA;
    book->sound = sound ? 1 : 0;
    book->def_index = (int)def_index < book->count ? (int)def_index : 0;
    book->dirty = 0;
}

int book_decode(book_t *book, const void *data, int length) {
    book_t next;
    const unsigned char *raw = (const unsigned char *)data;
    int i;

    if(!data || length < 20)
        return 0;
    book_builtin_fill(&next);
    next.count = 0;
    if(memcmp(raw, "DTL2", 4) == 0 && length >= (int)sizeof(v2_save_t)) {
        const v2_save_t *saved = (const v2_save_t *)raw;
        int count = saved->count;
        if(saved->version != 2 || count < 1 || count > 12)
            return 0;
        for(i = 0; i < count; i++) {
            pb_entry_t entry;
            if(!take_v2_entry(&entry, &saved->entry[i]))
                continue;
            next.entry[next.count++] = entry;
        }
        if(!next.count)
            return 0;
        apply_settings(&next, saved->scheme, saved->local_echo,
                       saved->backspace_is_del, saved->net_pref, saved->quiet,
                       saved->sound, saved->def_index);
        *book = next;
        return 1;
    }
    if(memcmp(raw, "DTL3", 4) == 0 && length >= (int)sizeof(v3_save_t)) {
        const v3_save_t *saved = (const v3_save_t *)raw;
        int count = saved->count;
        if(saved->version != 3 || count < 1 || count > PB_MAX)
            return 0;
        for(i = 0; i < count; i++) {
            pb_entry_t entry;
            memset(&entry, 0, sizeof(entry));
            if(!copy_text(entry.name, sizeof(entry.name), saved->entry[i].name,
                          sizeof(saved->entry[i].name)) ||
               !copy_text(entry.host, sizeof(entry.host), saved->entry[i].host,
                          sizeof(saved->entry[i].host)) ||
               !copy_text(entry.note, sizeof(entry.note), saved->entry[i].note,
                          sizeof(saved->entry[i].note)))
                continue;
            entry.port = saved->entry[i].port;
            entry.flags = saved->entry[i].flags;
            mark_known_quirks(&entry);
            if(!usable_host(entry.host, entry.port) || !entry.name[0])
                continue;
            next.entry[next.count++] = entry;
        }
        if(!next.count)
            return 0;
        apply_settings(&next, saved->scheme, saved->local_echo,
                       saved->backspace_is_del, saved->net_pref, saved->quiet,
                       saved->sound, saved->def_index);
        *book = next;
        return 1;
    }
    return 0;
}

int book_encode(const book_t *book, void *dest, int capacity) {
    v3_save_t saved;
    int i;
    if(!dest || capacity < (int)sizeof(saved))
        return 0;
    memset(&saved, 0, sizeof(saved));
    memcpy(saved.magic, "DTL3", 4);
    saved.version = 3;
    saved.count = (uint16_t)(book->count < 0 ? 0 :
                             book->count > PB_MAX ? PB_MAX : book->count);
    saved.def_index = (uint16_t)book->def_index;
    saved.scheme = (uint16_t)book->scheme;
    saved.local_echo = (uint16_t)(book->local_echo ? 1 : 0);
    saved.backspace_is_del = (uint16_t)(book->backspace_is_del ? 1 : 0);
    saved.net_pref = (uint16_t)book->net_pref;
    saved.quiet = (uint16_t)book->quiet;
    saved.sound = (uint16_t)(book->sound ? 1 : 0);
    for(i = 0; i < saved.count; i++) {
        memcpy(saved.entry[i].name, book->entry[i].name, sizeof(saved.entry[i].name));
        memcpy(saved.entry[i].host, book->entry[i].host, sizeof(saved.entry[i].host));
        memcpy(saved.entry[i].note, book->entry[i].note, sizeof(saved.entry[i].note));
        saved.entry[i].port = book->entry[i].port;
        saved.entry[i].flags = book->entry[i].flags;
    }
    memcpy(dest, &saved, sizeof(saved));
    return (int)sizeof(saved);
}
