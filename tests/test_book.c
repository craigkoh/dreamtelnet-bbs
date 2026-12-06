#include "phonebook.h"

#include <stdio.h>
#include <string.h>

static int failures;

static void expect(int cond, const char *message) {
    if(!cond) {
        fprintf(stderr, "FAIL %s\n", message);
        failures++;
    }
}

static void put_u16(unsigned char *dest, unsigned value) {
    dest[0] = (unsigned char)(value & 0xff);
    dest[1] = (unsigned char)((value >> 8) & 0xff);
}

static void test_v2_migration(void) {
    unsigned char raw[1534];
    book_t book;
    int i;
    const int entry = 20;
    const int stride = 126;

    memset(raw, 0, sizeof(raw));
    memcpy(raw, "DTL2", 4);
    put_u16(raw + 4, 2);
    put_u16(raw + 6, 2);
    put_u16(raw + 8, 0);
    put_u16(raw + 16, NET_BBA);
    put_u16(raw + 18, QUIET_UNTIL_DATA);
    memcpy(raw + entry, "The Windows Source BBS", 22);
    memcpy(raw + entry + 28, "bbs.windowssourcebbs.com", 24);
    put_u16(raw + entry + 124, 2323);
    memcpy(raw + entry + stride, "My board", 8);
    memcpy(raw + entry + stride + 28, "example.test", 12);
    put_u16(raw + entry + stride + 124, 23);
    put_u16(raw + 20 + 12 * stride, 0);

    memset(&book, 0, sizeof(book));
    expect(book_decode(&book, raw, (int)sizeof(raw)), "a v2 save loads");
    expect(book.count == 2, "both saved entries are kept");
    expect(book.entry[0].flags & PB_FLAG_QUIRKS, "the Windows Source entry keeps its quirks");
    expect(strcmp(book.entry[1].host, "example.test") == 0, "a custom entry survives");
    expect(book.net_pref == NET_BBA, "a saved network choice is not replaced");
    expect(book.sound == 0, "a saved sound setting is kept");
    expect(!(book.entry[1].flags & PB_FLAG_QUIRKS), "a custom entry is not given quirks");

    book_add_builtins(&book);
    expect(book.count == 7, "missing built-in boards are added beside the custom one");
    expect(strcmp(book.entry[0].host, "bbs.windowssourcebbs.com") == 0,
           "adding boards does not reorder the saved default");
    expect(book.def_index == 0, "Call still uses the saved default");
    for(i = 0; i < book.count; i++) {
        if(strcmp(book.entry[i].host, "bbs.digicombbs.com") == 0 && book.entry[i].port == 2323)
            break;
    }
    expect(i < book.count, "Digicom is added by hostname");

    book_restore_entries(&book);
    expect(book.count == 6, "restore returns the six built-in boards");
    expect(book.net_pref == NET_BBA, "restore keeps the network setting");
    expect(strcmp(book.entry[0].host, "bbs.windowssourcebbs.com") == 0, "restore puts Windows Source first");
    expect(strcmp(book.entry[1].host, "bbs.digicombbs.com") == 0, "restore puts Digicom second");
    expect(book.entry[0].flags & PB_FLAG_QUIRKS, "restore marks only the Windows Source quirks");
    expect(!(book.entry[1].flags & PB_FLAG_QUIRKS), "Digicom is a normal telnet entry");
    expect(book.def_index == 0, "restore makes Call use Windows Source");
}

static void test_round_trip(void) {
    book_t book, loaded;
    unsigned char raw[4600];
    int n;
    book_builtin_fill(&book);
    book.net_pref = NET_AUTO;
    book.sound = 1;
    n = book_encode(&book, raw, (int)sizeof(raw));
    expect(n > 0, "v3 save encodes");
    memset(&loaded, 0, sizeof(loaded));
    expect(book_decode(&loaded, raw, n), "v3 save decodes");
    expect(loaded.count == 6, "v3 keeps six boards");
    expect(loaded.net_pref == NET_AUTO, "v3 keeps Auto");
    expect(strcmp(loaded.entry[1].host, "bbs.digicombbs.com") == 0, "v3 keeps Digicom");
    expect(loaded.entry[0].flags & PB_FLAG_QUIRKS, "v3 keeps the quirks flag");
}

static void test_fresh_defaults(void) {
    book_t book;
    book_builtin_fill(&book);
    expect(book.net_pref == NET_AUTO, "a new book uses Auto");
    expect(book.count == 6, "a new book has six entries");
    expect(book.def_index == 0, "Call starts on the first entry");
    expect(strcmp(book.entry[0].name, "The Windows Source BBS") == 0, "Windows Source is first");
    expect(book.entry[0].port == 2323, "Windows Source stays on port 2323");
}

int main(void) {
    test_fresh_defaults();
    test_v2_migration();
    test_round_trip();
    if(failures) {
        fprintf(stderr, "%d failure(s)\n", failures);
        return 1;
    }
    printf("book tests passed\n");
    return 0;
}
