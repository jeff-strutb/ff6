/* chapters.c: the file of the chapters played (chapters.h). It is read and written whenever it is asked for, so that a
   quick save, which brings back everything else, takes none of them away. */
#include "nshvc/nshvc.h"
#include "system/chapters.h"

enum { FILE_VERSION = 2, FIRST_VERSION = 1 };
typedef struct SavedChapters {
    u8 version;                         /* FILE_VERSION */
    u8 won;                             /* a bit for each of the first eight; the file of FIRST_VERSION ends here */
    u8 won_later;                       /* and for those from the ninth on */
} SavedChapters;

static const char chapters_file[] = "chapters.sav";

u16 chapters_won(void)
{
    enum { FIRST_SIZE = 2 };
    SavedChapters file = { 0 };
    int size = nshvc_save_read(chapters_file, &file, sizeof file);

    if (size == (int)sizeof file && file.version == FILE_VERSION) {
        return (u16)(file.won | file.won_later << 8);
    }
    if (size == FIRST_SIZE && file.version == FIRST_VERSION) {
        return file.won;
    }
    return 0;
}

void chapter_won_note(u8 chapter)
{
    unsigned won = chapters_won() | 1u << chapter;
    SavedChapters file = { .version = FILE_VERSION, .won = (u8)won, .won_later = (u8)(won >> 8) };

    nshvc_save_write(chapters_file, &file, sizeof file);
}
