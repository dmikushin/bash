/* bash stage 6 (DESIGN.md 6, time zone row): the per-instance time zone API
   of the vendored tzcode (lib/tz/localtime.c).  Only the timezone_t API is
   compiled; the process-global tzset/localtime/gmtime/mktime of tzcode are
   not (see lib/tz/README). */
#ifndef BASH_TZ_TZ_H
#define BASH_TZ_TZ_H

#include <time.h>

struct state;
typedef struct state *timezone_t;

timezone_t tzalloc (const char *name);
void tzfree (timezone_t tz);
struct tm *localtime_rz (timezone_t tz, const time_t *timep, struct tm *tmp);
time_t mktime_z (timezone_t tz, struct tm *tmp);

#endif /* BASH_TZ_TZ_H */
