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

/* Full path for a data-relative path, or NULL if unsafe. Caller frees with SDL_free. */
char *sb_vfs_path(const char *rel);

/* Reads a data-relative file, NUL-terminated. Caller frees with SDL_free. NULL on error. */
void *sb_vfs_read(const char *rel, size_t *len);

/* Modification time in ns, or -1 if missing/unsafe. */
int64_t sb_vfs_mtime(const char *rel);

#endif
