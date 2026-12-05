#ifndef DREAMTELNET_PHONEBOOK_H
#define DREAMTELNET_PHONEBOOK_H

#include <stdint.h>

#define PB_MAX 12
#define APP_VERSION "1.0.0"

enum { NET_AUTO = 0, NET_BBA = 1, NET_MODEM = 2 };
enum { QUIET_UNTIL_DATA = 0, QUIET_NONE = 1, QUIET_2S = 2, QUIET_8S = 3 };
enum { SCHEME_CLASSIC = 0, SCHEME_BLUE = 1, SCHEME_AMBER = 2, SCHEME_GREEN = 3 };

typedef struct pb_entry {
    char name[28];
    char host[60];
    char note[36];
    uint16_t port;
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
int book_quiet_ms(const book_t *book);
const char *book_scheme_name(int scheme);
const char *book_quiet_name(int quiet);
const char *book_net_name(int pref);
const char *book_backspace_name(int is_del);

#endif
