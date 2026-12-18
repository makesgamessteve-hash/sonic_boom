#include "core/vfs.h"
#include "core/web.h"
#include <SDL3/SDL.h>

static char *g_root, *g_user;

static void strip_slashes(char *p) {
    size_t n = SDL_strlen(p);
    while (n > 1 && (p[n - 1] == '/' || p[n - 1] == '\\')) p[--n] = 0;
}

bool sb_vfs_init(const char *override_dir) {
    sb_vfs_shutdown();
    if (override_dir) {
        g_root = SDL_strdup(override_dir);
    } else {
        const char *base = SDL_GetBasePath(); /* ends with a separator; owned by SDL */
        if (!base) return false;
        SDL_asprintf(&g_root, "%sdata", base);
    }
    strip_slashes(g_root);
    SDL_PathInfo info;
    if (!SDL_GetPathInfo(g_root, &info) || info.type != SDL_PATHTYPE_DIRECTORY) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "data folder not found: %s", g_root);
        return false;
    }
    return true;
}

void sb_vfs_shutdown(void) {
    SDL_free(g_root);
    SDL_free(g_user);
    g_root = g_user = NULL;
}

const char *sb_vfs_root(void) { return g_root; }
const char *sb_vfs_user_root(void) { return g_user; }

bool sb_vfs_set_user(const char *dir) {
    SDL_free(g_user);
    g_user = NULL;
    if (!dir) return true;
    if (!SDL_CreateDirectory(dir)) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "cannot create user folder %s: %s", dir, SDL_GetError());
        return false;
    }
    g_user = SDL_strdup(dir);
    strip_slashes(g_user);
    return true;
}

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

static char *join(const char *root, const char *rel) {
    if (!root || !sb_vfs_is_safe(rel)) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "rejected asset path: %s", rel ? rel : "(null)");
        return NULL;
    }
    char *out = NULL;
    SDL_asprintf(&out, "%s/%s", root, rel);
    return out;
}

bool sb_vfs_is_user(const char *rel) {
    if (!g_user || !sb_vfs_is_safe(rel)) return false;
    char *path = join(g_user, rel);
    bool ok = SDL_GetPathInfo(path, NULL);
    SDL_free(path);
    return ok;
}

char *sb_vfs_path(const char *rel) { return join(sb_vfs_is_user(rel) ? g_user : g_root, rel); }

bool sb_vfs_write(const char *rel, const void *data, size_t len) {
    char *path = join(g_user, rel);
    if (!path) return false;
    char *slash = SDL_strrchr(path, '/');
    *slash = 0;
    bool ok = SDL_CreateDirectory(path); /* parent folders; succeeds if they exist */
    *slash = '/';
    ok = ok && SDL_SaveFile(path, data, len);
    if (!ok) SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "cannot write %s: %s", path, SDL_GetError());
    SDL_free(path);
    if (ok) sb_web_persist();
    return ok;
}

bool sb_vfs_remove(const char *rel) {
    if (!sb_vfs_is_user(rel)) return false;
    char *path = join(g_user, rel);
    bool ok = SDL_RemovePath(path);
    SDL_free(path);
    if (ok) sb_web_persist();
    return ok;
}

typedef struct { void (*fn)(const char *, void *); void *ud; } list_ctx;

static SDL_EnumerationResult list_one(void *ud, const char *dir, const char *name) {
    (void)dir;
    list_ctx *c = ud;
    c->fn(name, c->ud);
    return SDL_ENUM_CONTINUE;
}

void sb_vfs_list(const char *rel_dir, void (*fn)(const char *, void *), void *userdata) {
    list_ctx c = { fn, userdata };
    const char *roots[2] = { g_root, g_user };
    for (int i = 0; i < 2; i++) {
        if (!roots[i] || !sb_vfs_is_safe(rel_dir)) continue;
        char *path = join(roots[i], rel_dir);
        SDL_EnumerateDirectory(path, list_one, &c); /* a missing folder lists nothing */
        SDL_free(path);
    }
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
