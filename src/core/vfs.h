#ifndef SB_VFS_H
#define SB_VFS_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Sets the data root: override if given, else "<executable dir>/data". */
bool sb_vfs_init(const char *override_dir);
void sb_vfs_shutdown(void);
const char *sb_vfs_root(void);

/* True if rel is a safe path inside the data root (relative, no "..", no drive). */
bool sb_vfs_is_safe(const char *rel);

/* Sets the writable user root (created if missing). Files there shadow the data root, so edited
   songs and scripts survive updates of the game. NULL disables user storage. */
bool sb_vfs_set_user(const char *dir);
const char *sb_vfs_user_root(void);

/* Full path for a data-relative path, or NULL if unsafe: the user copy if one exists, else the data
   file. Caller frees with SDL_free. */
char *sb_vfs_path(const char *rel);

/* Writes, removes and detects user copies; the data root is never modified. */
bool sb_vfs_write(const char *rel, const void *data, size_t len);
bool sb_vfs_remove(const char *rel);
bool sb_vfs_is_user(const char *rel);

/* Calls fn(name, userdata) for each entry of a data-relative folder in both roots (names may repeat). */
void sb_vfs_list(const char *rel_dir, void (*fn)(const char *name, void *userdata), void *userdata);

/* Reads a data-relative file, NUL-terminated. Caller frees with SDL_free. NULL on error. */
void *sb_vfs_read(const char *rel, size_t *len);

/* Modification time in ns, or -1 if missing/unsafe. */
int64_t sb_vfs_mtime(const char *rel);

#endif
