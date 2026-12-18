#include "utest.h"
#include "core/vfs.h"
#include <SDL3/SDL.h>

UTEST(vfs, safe_paths) {
    ASSERT_TRUE(sb_vfs_is_safe("scripts/main.lua"));
    ASSERT_TRUE(sb_vfs_is_safe("a/..b/c"));
    ASSERT_TRUE(sb_vfs_is_safe("a/b.."));
    ASSERT_FALSE(sb_vfs_is_safe(NULL));
    ASSERT_FALSE(sb_vfs_is_safe(""));
    ASSERT_FALSE(sb_vfs_is_safe("/etc/passwd"));
    ASSERT_FALSE(sb_vfs_is_safe("\\server\\x"));
    ASSERT_FALSE(sb_vfs_is_safe("C:/x"));
    ASSERT_FALSE(sb_vfs_is_safe(".."));
    ASSERT_FALSE(sb_vfs_is_safe("../x"));
    ASSERT_FALSE(sb_vfs_is_safe("a/../../x"));
    ASSERT_FALSE(sb_vfs_is_safe("a\\..\\x"));
}

UTEST(vfs, override_and_read) {
    ASSERT_TRUE(sb_vfs_init(SB_SOURCE_DATA "/"));
    ASSERT_STREQ(SB_SOURCE_DATA, sb_vfs_root());
    size_t len = 0;
    char *src = sb_vfs_read("scripts/main.lua", &len);
    ASSERT_TRUE(src != NULL);
    ASSERT_TRUE(len > 0);
    ASSERT_EQ(0, (int)src[len]);
    SDL_free(src);
    ASSERT_TRUE(sb_vfs_mtime("scripts/main.lua") > 0);
    ASSERT_EQ(-1, (int)sb_vfs_mtime("scripts/missing.lua"));
    ASSERT_EQ(-1, (int)sb_vfs_mtime("../x"));
    ASSERT_TRUE(sb_vfs_read("missing.txt", &len) == NULL);
    ASSERT_TRUE(sb_vfs_read("../x", &len) == NULL);
    char *p = sb_vfs_path("a/b");
    ASSERT_STREQ(SB_SOURCE_DATA "/a/b", p);
    SDL_free(p);
    sb_vfs_shutdown();
    ASSERT_TRUE(sb_vfs_root() == NULL);
    ASSERT_TRUE(sb_vfs_path("a") == NULL);
}

UTEST(vfs, missing_folders) {
    ASSERT_FALSE(sb_vfs_init(SB_SOURCE_DATA "/does-not-exist"));
    ASSERT_FALSE(sb_vfs_init(SB_SOURCE_DATA "/scripts/main.lua"));
    /* default: <exe dir>/data. The unit test binary has no data folder next to it. */
    ASSERT_FALSE(sb_vfs_init(NULL));
    sb_vfs_shutdown();
}

static void count_name(const char *name, void *ud) {
    if (SDL_strcmp(name, "song.lua") == 0) (*(int *)ud)++;
}

UTEST(vfs, user_copies_shadow_data) {
    const char *user = SB_BINARY_DIR "/vfs-user";
        ASSERT_TRUE(sb_vfs_init(SB_SOURCE_DATA));
    ASSERT_FALSE(sb_vfs_write("songs/x.lua", "x", 1)); /* no user folder yet */
    ASSERT_TRUE(sb_vfs_set_user(user));
    ASSERT_STREQ(user, sb_vfs_user_root());
    ASSERT_FALSE(sb_vfs_is_user("songs/ember/song.lua"));
    ASSERT_FALSE(sb_vfs_remove("songs/ember/song.lua")); /* never touches the data folder */
    ASSERT_TRUE(sb_vfs_write("songs/ember/song.lua", "-- mine", 7));
    ASSERT_TRUE(sb_vfs_is_user("songs/ember/song.lua"));
    size_t len;
    char *src = sb_vfs_read("songs/ember/song.lua", &len);
    ASSERT_STREQ("-- mine", src);
    SDL_free(src);
    int seen = 0;
    sb_vfs_list("songs/ember", count_name, &seen);
    ASSERT_EQ(2, seen); /* once per root */
    sb_vfs_list("../x", count_name, &seen);
    ASSERT_FALSE(sb_vfs_write("../escape.lua", "x", 1));
    ASSERT_FALSE(sb_vfs_is_user("../x"));
    ASSERT_TRUE(sb_vfs_remove("songs/ember/song.lua"));
    ASSERT_FALSE(sb_vfs_is_user("songs/ember/song.lua"));
    src = sb_vfs_read("songs/ember/song.lua", &len);
    ASSERT_TRUE(SDL_strstr(src, "Ember") != NULL); /* the original is back */
    SDL_free(src);
    ASSERT_FALSE(sb_vfs_set_user(SB_SOURCE_DATA "/scripts/main.lua/sub")); /* a file is in the way */
    ASSERT_TRUE(sb_vfs_user_root() == NULL);
    ASSERT_TRUE(sb_vfs_set_user(NULL));
    sb_vfs_shutdown();
}
