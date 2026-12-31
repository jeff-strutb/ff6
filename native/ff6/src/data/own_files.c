/* own_files.c: the files made of the player's own copies of the game (own_files.h). */
#include "data/own_files.h"

#ifdef FF6_SETUP
#include <stdio.h>

#include "files.h"
#include "setup.h"

OwnFile *own_file_open(const char *name)
{
    char path[SU_PATH];

    setup_data_path(name, path, sizeof path);
    return (OwnFile *)su_fopen(path, "rb");
}

size_t own_file_read(OwnFile *file, void *to, size_t bytes)
{
    return file == NULL ? 0 : fread(to, 1, bytes, (FILE *)file);
}

void own_file_close(OwnFile *file)
{
    if (file != NULL) {
        fclose((FILE *)file);
    }
}

bool own_files_can_be_added(void)
{
    return !setup_has_all();
}

bool own_files_ask(void)
{
    return setup_want_files();
}

/* What su_each_file calls: found is where own_music_each has its own. */
static int hand_on(void *found, const char *path, const char *name)
{
    MusicFound *const *hand_to = found;

    (void)name;
    (*hand_to)(path);
    return 1;                           /* go on to the next */
}

bool own_music_has_place(void)
{
    return setup_folder()[0] != '\0';
}

void own_music_each(MusicFound *found)
{
    char folder[SU_PATH];

    if (own_music_has_place()) {
        su_join(folder, sizeof folder, setup_folder(), "music");
        su_each_file(folder, "", hand_on, &found);
    }
}

OwnFile *own_music_open(const char *path, u64 *bytes)
{
    *bytes = su_file_size(path);
    return (OwnFile *)su_fopen(path, "rb");
}

bool own_music_seek(OwnFile *file, u64 to)
{
    return su_seek((FILE *)file, to) != 0;
}
#else
#include <stdlib.h>

#include "nshvc/nshvc.h"

struct OwnFile { nshvc_asset asset; };

OwnFile *own_file_open(const char *name)
{
    nshvc_asset asset = nshvc_asset_open(name);
    OwnFile *file = asset.id != 0 ? malloc(sizeof *file) : NULL;

    if (file != NULL) {
        file->asset = asset;
    } else if (asset.id != 0) {
        nshvc_asset_close(asset);
    }
    return file;
}

size_t own_file_read(OwnFile *file, void *to, size_t bytes)
{
    return file == NULL ? 0 : nshvc_asset_read(file->asset, to, (u32)bytes);
}

void own_file_close(OwnFile *file)
{
    if (file != NULL) {
        nshvc_asset_close(file->asset);
        free(file);
    }
}

bool own_files_can_be_added(void)
{
    return false;
}

bool own_files_ask(void)
{
    return false;
}

bool own_music_has_place(void)
{
    return false;
}

void own_music_each(MusicFound *found)
{
    (void)found;
}

OwnFile *own_music_open(const char *path, u64 *bytes)
{
    (void)path;
    *bytes = 0;
    return NULL;
}

bool own_music_seek(OwnFile *file, u64 to)
{
    (void)file;
    (void)to;
    return false;
}
#endif
