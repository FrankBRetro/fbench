/* the FBench of the folder above: see PORT.H of SpIDE */
#include <port.h>
#include <portform.h>
#include "../rexxst.h"

void app_quit(void);

static long with_quit(void *user, char *line, RxsResult *out);
#define rxs_open(name, id, fn, user) (rxs_open)(name, id, with_quit, user)
#include "../fbrexx.c"

static long with_quit(void *user, char *line, RxsResult *out)
{
    long rc = fb_command(user, line, out);
    if (quit_app)                       /* QUIT: the loop that looked at it is SpIDE's here */
    {
        app_quit();
    }
    return rc;
}
