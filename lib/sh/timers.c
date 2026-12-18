/* timers - functions to manage shell timers */

/* Copyright (C) 2021,2022 Free Software Foundation, Inc.

   This file is part of GNU Bash, the Bourne Again SHell.

   Bash is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

   Bash is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with Bash.  If not, see <http://www.gnu.org/licenses/>.
*/

#include "bash_class.h"

#include "bashtypes.h"
#include "posixtime.h"

#if defined (HAVE_UNISTD_H)
#include <unistd.h>
#endif

#if defined (HAVE_SELECT)
#  include "posixselect.h"
#  include "stat-time.h"
#endif

#include "sig.h"
#include "bashjmp.h"
#include "xmalloc.h"

#include "timer.h"

#include <errno.h>
#if !defined (errno)
extern int errno;
#endif /* !errno */

#ifndef FREE
#define FREE(s)  do { if (s) free (s); } while (0)
#endif

#ifndef USEC_PER_SEC
#  define USEC_PER_SEC 1000000
#endif

                                      

       void
Bash::shtimer_zero (sh_timer *t)
{
  t->tmout.tv_sec = 0;
  t->tmout.tv_usec = 0;

  t->fd = -1;
  t->flags = t->alrmflag = 0;

  t->alrm_handler = t->old_handler = 0;

  memset (t->jmpenv, '\0', sizeof (t->jmpenv));

  t->tm_handler = 0;
  t->data = 0;
}

sh_timer *
Bash::shtimer_alloc (void)
{
  sh_timer *t;

  t = (sh_timer *)xmalloc (sizeof (sh_timer));
  shtimer_zero (t);
  return t;
}

void
Bash::shtimer_flush (sh_timer *t)
{
  /* The caller can manage t->data arbitrarily as long as it frees and sets
     t->data to 0 before calling this function. Otherwise, we do what we can
     to avoid memleaks. */
  FREE (t->data);
  shtimer_zero (t);
}

void
Bash::shtimer_dispose (sh_timer *t)
{
  free (t);
}

/* We keep the timer as an absolute deadline, for every mode: no process
   SIGALRM is used (stage 6 blocking points row). */
void
Bash::shtimer_set (sh_timer *t, time_t sec, long usec)
{
  struct timeval now;

  t->alrmflag = 0;
  if (gettimeofday (&now, 0) < 0)
    timerclear (&now);

  t->tmout.tv_sec = now.tv_sec + sec;
  t->tmout.tv_usec = now.tv_usec + usec;
  if (t->tmout.tv_usec > USEC_PER_SEC)
    {
      t->tmout.tv_sec++;
      t->tmout.tv_usec -= USEC_PER_SEC;
    }
}

void
Bash::shtimer_unset (sh_timer *t)
{
  t->tmout.tv_sec = 0;
  t->tmout.tv_usec = 0;
  t->alrmflag = 0;
}

void
Bash::shtimer_cleanup (sh_timer *t)
{
  shtimer_unset (t);
}

void
Bash::shtimer_clear (sh_timer *t)
{
  shtimer_unset (t);
  shtimer_dispose (t);
}

int
Bash::shtimer_chktimeout (sh_timer *t)
{
  struct timeval now;
  int r;

  /* Could check a flag for this */
  if (t->tmout.tv_sec == 0 && t->tmout.tv_usec == 0)
    return 0;

  if (gettimeofday (&now, 0) < 0)
    return 0;
  r = ((now.tv_sec > t->tmout.tv_sec) ||
	(now.tv_sec == t->tmout.tv_sec && now.tv_usec >= t->tmout.tv_usec));

  return r;
}

#if defined (HAVE_SELECT) || defined (HAVE_PSELECT)
int
Bash::shtimer_select (sh_timer *t)
{
  int r;
  sigset_t blocked_sigs;
  struct timeval now, tv;
  struct timespec ts;

  /* We don't want a SIGCHLD to interrupt this */
  sigemptyset (&blocked_sigs);
#  if defined (SIGCHLD)
  sigaddset (&blocked_sigs, SIGCHLD);
#  endif

  if (gettimeofday (&now, 0) < 0)
    {
      if (t->flags & SHTIMER_LONGJMP)
	sh_longjmp (t->jmpenv, 1);
      else
	return -1;
    }

  /* If the timer has already expired, return immediately */    
  if ((now.tv_sec > t->tmout.tv_sec) ||
	(now.tv_sec == t->tmout.tv_sec && now.tv_usec >= t->tmout.tv_usec))
    {
      if (t->flags & SHTIMER_LONGJMP)
	sh_longjmp (t->jmpenv, 1);
      else if (t->tm_handler)
	return ((*t->tm_handler) (t));
      else
	return 0;
    }

  /* compute timeout */
  tv.tv_sec = t->tmout.tv_sec - now.tv_sec;
  tv.tv_usec = t->tmout.tv_usec - now.tv_usec;
  if (tv.tv_usec < 0)
    {
      tv.tv_sec--;
      tv.tv_usec += USEC_PER_SEC;
    }
  ts.tv_sec = tv.tv_sec;
  ts.tv_nsec = tv.tv_usec * 1000;

  r = sh_poll_fd (t->fd, &ts, &blocked_sigs);

  if (r < 0)
    return r;		/* caller will handle */
  else if (r == 0 && (t->flags & SHTIMER_LONGJMP))
    sh_longjmp (t->jmpenv, 1);
  else if (r == 0 && t->tm_handler)
    return ((*t->tm_handler) (t));
  else
    return r;
}
#endif /* !HAVE_TIMEVAL || !HAVE_SELECT */

int
Bash::shtimer_alrm (sh_timer *t)
{
  /* posix-mode read timeouts use the same deadline select, not SIGALRM */
  return (shtimer_select (t));
}
