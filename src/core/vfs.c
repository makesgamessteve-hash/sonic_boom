#include "core/vfs.h"
#include <SDL3/SDL.h>

static char *g_root;

bool sb_vfs_init(const char *override_dir) {
    sb_vfs_shutdown();
    if (override_dir) {
        g_root = SDL_strdup(override_dir);
    } else {
        const char *base = SDL_GetBasePath(); /* ends with a separator; owned by SDL */
        if (!base) return false;
        SDL_asprintf(&g_root, "%sdata", base);
    }
    size_t n = SDL_strlen(g_root);
    while (n > 1 && (g_root[n - 1] == '/' || g_root[n - 1] == '\\')) g_root[--n] = 0;
    SDL_PathInfo info;
    if (!SDL_GetPathInfo(g_root, &info) || info.type != SDL_PATHTYPE_DIRECTORY) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "data folder not found: %s", g_root);
        return false;
    }
    return true;
}

void sb_vfs_shutdown(void) {
    SDL_free(g_root);
    g_root = NULL;
}

const char *sb_vfs_root(void) { return g_root; }

bool sb_vfs_is_safe(const char *rel) {
    if (!rel || !rel[0] || rel[0] == '/' || rel[0] == '\\' || SDL_strchr(rel, ':')) return false;
    const char *p = rel;
    while (*p) {
        const char *end = p;
        while (*end && *end != '/' && *end != '\\') end++;
        if (end - p == 2 && p[0] == '.' && p[1] == '.') return false;
        p = *end ? end + 1 : end;
    }
    return true;
}

char *sb_vfs_path(const char *rel) {
    if (!g_root || !sb_vfs_is_safe(rel)) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "rejected asset path: %s", rel ? rel : "(null)");
        return NULL;
    }
    char *out = NULL;
    SDL_asprintf(&out, "%s/%s", g_root, rel);
    return out;
}

void *sb_vfs_read(const char *rel, size_t *len) {
    char *path = sb_vfs_path(rel);
    if (!path) return NULL;
    void *data = SDL_LoadFile(path, len);
    if (!data) SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "cannot read %s: %s", path, SDL_GetError());
    SDL_free(path);
    return data;
}

int64_t sb_vfs_mtime(const char *rel) {
    char *path = sb_vfs_path(rel);
    if (!path) return -1;
    SDL_PathInfo info;
    bool ok = SDL_GetPathInfo(path, &info);
    SDL_free(path);
    return ok ? (int64_t)info.modify_time : -1;
}
