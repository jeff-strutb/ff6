/* own_files.h: the files made of the player's own copies of the game: game.dat, and the movies where there are any. A build
 * with the data in its package has them there; a release has them in the folder that its setup makes (setup/setup.h). */
#ifndef FF6_OWN_FILES_H
#define FF6_OWN_FILES_H

#include "system/types.h"

typedef struct OwnFile OwnFile;

OwnFile *own_file_open(const char *name);       /* NULL: it is not there */
size_t own_file_read(OwnFile *file, void *to, size_t bytes);    /* onwards only; fewer at the end; none of NULL */
void own_file_close(OwnFile *file);

/* Whether the player can add files that this game has not been given: the disc with the movies, the Game Boy Advance
 * version's two ROMs with the bonus content. Then they are asked for at the next start; false if that cannot be noted. */
bool own_files_can_be_added(void);
bool own_files_ask(void);

/* Recorded music (sound/recording.h) is the player's to put into a folder "music" beside the folder of the saved
 * games, in folders of its own or not. The game never makes that folder. The pause screen says how it is done. */
typedef void MusicFound(const char *path);
/* Whether there can be such a folder: not on a phone, nor in a build with its data inside. */
bool own_music_has_place(void);
void own_music_each(MusicFound *found); /* every file there; none without the folder */
OwnFile *own_music_open(const char *path, u64 *bytes);  /* and its size; NULL: it is not there */
bool own_music_seek(OwnFile *file, u64 to);             /* to a byte of the file; false if that cannot be done */

#endif
