#ifndef DREAMTELNET_PHONEBOOK_H
#define DREAMTELNET_PHONEBOOK_H

#include <stdint.h>

#define PB_MAX 32
#define APP_VERSION "1.1.0"
#define PB_FLAG_QUIRKS 1

enum { NET_AUTO = 0, NET_BBA = 1, NET_MODEM = 2 };
enum { QUIET_UNTIL_DATA = 0, QUIET_NONE = 1, QUIET_2S = 2, QUIET_8S = 3 };
enum { SCHEME_CLASSIC = 0, SCHEME_BLUE = 1, SCHEME_AMBER = 2, SCHEME_GREEN = 3 };

typedef struct pb_entry {
    char name[28];
    char host[60];
    char note[36];
    uint16_t port;
    uint16_t flags;
} pb_entry_t;

typedef struct book {
    int scheme;
    int local_echo;
    int backspace_is_del;
    int net_pref;
    int quiet;
    int sound;
    int count;
    int def_index;
    int dirty;
    pb_entry_t entry[PB_MAX];
} book_t;

void book_defaults(book_t *book);
void book_load(book_t *book);
void book_save(book_t *book);
/* Fill settings and the six built-in boards. Does not touch the VMU. */
void book_builtin_fill(book_t *book);
/* Add any built-in board whose host and port are not already listed. */
void book_add_builtins(book_t *book);
/* Replace the entries with the built-in list. Settings stay as they are. */
void book_restore_entries(book_t *book);
/* Read a v2 or v3 VMU image. Returns 1 when the book was replaced. */
int book_decode(book_t *book, const void *data, int length);
/* Write a v3 image. Returns the byte count, or 0 if dest is too small. */
int book_encode(const book_t *book, void *dest, int capacity);
int book_quiet_ms(const book_t *book);
const char *book_scheme_name(int scheme);
const char *book_quiet_name(int quiet);
const char *book_net_name(int pref);
const char *book_backspace_name(int is_del);

#endif
