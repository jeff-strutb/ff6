/* chapters.c: the file of the chapters played (chapters.h). It is read and written whenever it is asked for, so that a
   quick save, which brings back everything else, takes none of them away. */
#include "nshvc/nshvc.h"
#include "system/chapters.h"

enum { FILE_VERSION = 1 };
typedef struct SavedChapters {
    u8 version;                         /* FILE_VERSION */
    u8 won;                             /* a bit for each chapter */
} SavedChapters;

static const char chapters_file[] = "chapters.sav";

u8 chapters_won(void)
{
    SavedChapters file;

    if (nshvc_save_read(chapters_file, &file, sizeof file) != (int)sizeof file || file.version != FILE_VERSION) {
        return 0;
    }
    return file.won;
}

void chapter_won_note(u8 chapter)
{
    SavedChapters file = { .version = FILE_VERSION, .won = (u8)(chapters_won() | 1u << chapter) };

    nshvc_save_write(chapters_file, &file, sizeof file);
}
