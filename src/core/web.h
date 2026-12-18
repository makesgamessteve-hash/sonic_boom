#ifndef SB_WEB_H
#define SB_WEB_H
#include <stdbool.h>

/* Browser services. On other platforms they do nothing and report false. */
void sb_web_persist(void);                              /* flush the user folder to IndexedDB */
bool sb_web_download(const char *path, const char *name); /* offer a file as a browser download */
void sb_web_register_api(void);                          /* sb.web.* */

#endif
