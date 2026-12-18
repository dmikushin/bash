/* ufuncs - sleep and alarm functions that understand fractional values */

/* Copyright (C) 2008,2009-2020,2022 Free Software Foundation, Inc.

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

#include <errno.h>
#if !defined (errno)
extern int errno;
#endif /* !errno */

#include "quit.h"

#if defined (HAVE_SELECT)
#  include "posixselect.h"
#  include "trap.h"
#  include "stat-time.h"
#endif

#include "error.h"

/* A version of sleep using fractional seconds and select.  I'd like to use
   `usleep', but it's already taken */

#if defined (HAVE_NANOSLEEP)
       int
Bash::nsleep (unsigned int sec, unsigned int usec)
{
  struct timespec deadline, now, rem;
  int r;

  if (clock_gettime (CLOCK_MONOTONIC, &deadline) < 0)
    return -1;
  deadline.tv_sec += sec;
  deadline.tv_nsec += usec * 1000;
  if (deadline.tv_nsec >= 1000000000)
    {
      deadline.tv_sec++;
      deadline.tv_nsec -= 1000000000;
    }

  for (;;)
    {
      QUIT;
      if (clock_gettime (CLOCK_MONOTONIC, &now) < 0)
	return -1;
      rem.tv_sec = deadline.tv_sec - now.tv_sec;
      rem.tv_nsec = deadline.tv_nsec - now.tv_nsec;
      if (rem.tv_nsec < 0)
	{
	  rem.tv_sec--;
	  rem.tv_nsec += 1000000000;
	}
      if (rem.tv_sec < 0)
	return 0;
      r = sh_poll_fd (-1, &rem, NULL);
      if (r == 0)
	{
	  if (clock_gettime (CLOCK_MONOTONIC, &now) == 0 &&
	      (now.tv_sec > deadline.tv_sec ||
	       (now.tv_sec == deadline.tv_sec && now.tv_nsec >= deadline.tv_nsec)))
	    return 0;
	  continue;
	}
      if (r < 0 && errno != EINTR)
	return -1;
    }
}
#endif

#if defined (HAVE_TIMEVAL) && (defined (HAVE_SELECT) || defined (HAVE_PSELECT))
       int
Bash::ssleep (unsigned int sec, unsigned int usec)
{
  int r;
  sigset_t blocked_sigs;
  struct timespec ts;

  sigemptyset (&blocked_sigs);
#  if defined (SIGCHLD)
  sigaddset (&blocked_sigs, SIGCHLD);
#  endif

  ts.tv_sec = sec;
  ts.tv_nsec = usec * 1000;

  r = sh_poll_fd (-1, &ts, &blocked_sigs);
  return r;
}
#endif

#if !defined (HAVE_SELECT)
static int
ancientsleep(unsigned int sec, unsigned int usec)
{
  if (usec >= 500000)	/* round */
   sec++;
  return (sleep(sec));
}
#endif

int
Bash::fsleep(unsigned int sec, unsigned int usec)
{
#if defined (HAVE_NANOSLEEP)
  return (nsleep (sec, usec));
#elif defined (HAVE_TIMEVAL) && (defined (HAVE_SELECT) || defined (HAVE_PSELECT))
  return (ssleep (sec, usec));
#else /* !HAVE_TIMEVAL || !HAVE_SELECT */
  return (ancientsleep (sec, usec));
#endif /* !HAVE_TIMEVAL || !HAVE_SELECT */
}
