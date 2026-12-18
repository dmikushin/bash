/* jobs.c - functions that make children, remember them, and handle their termination. */

/* This file works with both POSIX and BSD systems.  It implements job
   control. */

/* Copyright (C) 1989-2025 Free Software Foundation, Inc.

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
#include "trap.h"
#include <stdio.h>
#include <signal.h>
#include <errno.h>

#if defined (HAVE_UNISTD_H)
#  include <unistd.h>
#endif

#include "posixtime.h"

#if defined (HAVE_SYS_RESOURCE_H) && defined (HAVE_WAIT3) && !defined (_POSIX_VERSION) && !defined (RLIMTYPE)
#  include <sys/resource.h>
#endif /* !_POSIX_VERSION && HAVE_SYS_RESOURCE_H && HAVE_WAIT3 && !RLIMTYPE */

#if defined (HAVE_SYS_FILE_H)
#  include <sys/file.h>
#endif

#include "filecntl.h"
#include <sys/ioctl.h>
#if defined (HAVE_SYS_PARAM_H)
#include <sys/param.h>
#endif

#include "input.h"

/* Need to include this up here for *_TTY_DRIVER definitions. */
#include "shtty.h"

/* Define this if your output is getting swallowed.  It's a no-op on
   machines with the termio or termios tty drivers. */
/* #define DRAIN_OUTPUT */

/* For the TIOCGPGRP and TIOCSPGRP ioctl parameters on HP-UX */
#if defined (hpux) && !defined (TERMIOS_TTY_DRIVER)
#  include <bsdtty.h>
#endif /* hpux && !TERMIOS_TTY_DRIVER */

#include "bashansi.h"
#include "bashintl.h"
#include "shell.h"
#include "parser.h"
#include "jobs.h"

#include <sys/wait.h>
#include <sys/eventfd.h>
#include <sys/syscall.h>

#ifndef SYS_pidfd_open
#  define SYS_pidfd_open 434
#endif
#include "execute_cmd.h"
#include "flags.h"

#include "typemax.h"

#include "builtins/builtext.h"
#include "builtins/common.h"


#if !defined (errno)
extern int errno;
#endif /* !errno */

#if !defined (HAVE_KILLPG)
extern int killpg (pid_t, int);
#endif

#if !DEFAULT_CHILD_MAX
#  define DEFAULT_CHILD_MAX 4096
#endif

#if !MAX_CHILD_MAX
#  define MAX_CHILD_MAX 32768
#endif

#if !defined (DEBUG)
#define MAX_JOBS_IN_ARRAY 4096		/* production */
#else
#define MAX_JOBS_IN_ARRAY 128		/* testing */
#endif

/* XXX for now */
                             
#define BGPIDS_TABLE_SZ 512

/* Flag values for second argument to delete_job */
#define DEL_WARNSTOPPED		1	/* warn about deleting stopped jobs */
#define DEL_NOBGPID		2	/* don't add pgrp leader to bgpids */

/* Take care of system dependencies that must be handled when waiting for
   children.  The arguments to the WAITPID macro match those to the Posix.1
   waitpid() function. */

/* stage 6 (DESIGN.md 6, children/pidfd/epoll row): no wait(-1).  Children
   are tracked by pid and pidfd (sh_children, sh_child_epoll); sh_reap_child
   waits on and reaps one of the instance's own children. */

/* getpgrp () varies between systems.  Even systems that claim to be
   Posix.1 compatible lie sometimes (Ultrix, SunOS4, apollo). */
#if defined (GETPGRP_VOID)
#  define getpgid(p) getpgrp ()
#else
#  define getpgid(p) getpgrp (p)
#endif /* !GETPGRP_VOID */

/* If the system needs it, REINSTALL_SIGCHLD_HANDLER will reinstall the
   handler for SIGCHLD. */
#if defined (MUST_REINSTALL_SIGHANDLERS)
#  define REINSTALL_SIGCHLD_HANDLER signal (SIGCHLD, bash_tramp_sigchld)
#else
#  define REINSTALL_SIGCHLD_HANDLER
#endif /* !MUST_REINSTALL_SIGHANDLERS */

/* Some systems let waitpid(2) tell callers about stopped children. */
#if !defined (WCONTINUED) || defined (WCONTINUED_BROKEN)
#  undef WCONTINUED
#  define WCONTINUED 0
#endif
#if !defined (WIFCONTINUED)
#  define WIFCONTINUED(s)	(0)
#endif

/* The number of additional slots to allocate when we run out. */
#define JOB_SLOTS 8

                                                     

/* Variables used here but defined in other files. */
                                      ;

                                    ;

extern void set_original_signal (int, SigHandler *);

                                                                                            
                                                                                 

                                           
                                      

                                        

/* The array of known jobs. */
                          

#if 0
/* The number of slots currently allocated to JOBS. */
int job_slots = 0;
#endif

/* The shell's process group. */
                          

/* The process group of the pipeline currently being made. */
                               


/* Last child made by the shell.  */
                                      

/* Pid of the last asynchronous child. */
                                              

/* The pipeline currently being built. */
                                        

/* We are forking this pipeline (process) to perform a command substitution. */
                                           

/* Call this when you start making children. */
                                

                                              
                                

/* Set to non-zero if you want to force job notifications even in contexts
   where the shell would defer them. */
                               

/* Functions local to this file. */


                                            
                                        

                                 

                                                             
                                                  
                                                 

                                              
                                          
                               
                                                        

                                          
                                      

                                                         
                                  
                                  
                                                     
                                             
                                            
                                      
                                            

                                    
                                      

                                      

                                                       
                                       
                                     
                                     
                                  
                                     
                                   
                                            
                                                         
                                                
                                  
                                 
                                  
                             
                                         
                                             
                                          

/* Hash table manipulation */

                                            
                                         

/* Saved background process status management */
                                            
                              
                             
                              

                                                          

                                      
                              	/* XXX */

#if defined (ARRAY_VARS)
                      		/* list of pipeline statuses */
                    
#endif

/* Used to synchronize between wait_for and other functions and the SIGCHLD
   signal handler. */
                   
                         

#define QUEUE_SIGCHLD(os)	(os) = sigchld, queue_sigchld++

/* We set queue_sigchld around the call to waitchld to protect data structures
   from a SIGCHLD arriving while waitchld is executing. */
#define UNQUEUE_SIGCHLD(os) \
	do { \
	  queue_sigchld--; \
	  if (queue_sigchld == 0 && os != sigchld) \
	    { \
	      queue_sigchld = 1; \
	      waitchld (-1, 0); \
	      queue_sigchld = 0; \
	    } \
	} while (0)


/* A place to temporarily save the current pipeline. */
                                             

/* Set this to 1 whenever you don't want the jobs list to change at
   all: no jobs deleted and no status change notifications.  This is used,
   for example, when executing SIGCHLD traps, which may run arbitrary
   commands. Set to -1 if you allow status change notifications but no
   jobs deleted. 0 means everything is allowed. */
                            

                                    

/* Initialize the global job stats structure and other bookkeeping variables */
void
Bash::init_job_stats (void)
{
  js = zerojs;
}

/* Return the working directory for the current process.  Unlike
   job_working_directory, this does not call malloc (), nor do any
   of the functions it calls.  This is so that it can safely be called
   from a signal handler. */
       char *
Bash::current_working_directory (void)
{
  char *dir;

  dir = get_string_value ("PWD");

  if (dir == 0 && the_current_working_directory && no_symbolic_links)
    dir = the_current_working_directory;

  if (dir == 0)
    {
      dir = getcwd (cwd_buffer, sizeof(cwd_buffer));
      if (dir)
	dir = cwd_buffer;
    }

  return (char *)((dir == 0) ? "<unknown>" : dir);
}

/* Return the working directory for the current process. */
       char *
Bash::job_working_directory (void)
{
  char *dir;

  dir = get_string_value ("PWD");
  if (dir)
    return (savestring (dir));

  dir = get_working_directory ("job-working-directory");
  if (dir)
    return (dir);

  return (savestring ("<unknown>"));
}

void
Bash::making_children (void)
{
  if (already_making_children)
    return;

  already_making_children = 1;
  start_pipeline ();
}

void
Bash::stop_making_children (void)
{
  already_making_children = 0;
}

void
Bash::cleanup_the_pipeline (void)
{
  PROCESS *disposer;
  sigset_t set, oset;

  BLOCK_CHILD (set, oset);
  disposer = the_pipeline;
  the_pipeline = (PROCESS *)NULL;
  UNBLOCK_CHILD (oset);

  if (disposer)
    discard_pipeline (disposer);
}

/* Not used right now */
void
Bash::discard_last_procsub_child (void)
{
  PROCESS *disposer;
  sigset_t set, oset;

  BLOCK_CHILD (set, oset);
  disposer = last_procsub_child;
  last_procsub_child = (PROCESS *)NULL;
  UNBLOCK_CHILD (oset);

  if (disposer)
    discard_pipeline (disposer);
}

       struct pipeline_saver *
Bash::alloc_pipeline_saver (void)
{
  struct pipeline_saver *ret;

  ret = (struct pipeline_saver *)xmalloc (sizeof (struct pipeline_saver));
  ret->pipeline = 0;
  ret->already_making_children = 0;
  ret->next = 0;
  return ret;
}

void
Bash::save_pipeline (int clear)
{
  sigset_t set, oset;
  struct pipeline_saver *saver;

  BLOCK_CHILD (set, oset);
  saver = alloc_pipeline_saver ();
  saver->pipeline = the_pipeline;
  saver->already_making_children = already_making_children;
  saver->next = saved_pipeline;
  saved_pipeline = saver;
  if (clear)
    the_pipeline = (PROCESS *)NULL;
  UNBLOCK_CHILD (oset);
}

PROCESS *
Bash::restore_pipeline (int discard)
{
  PROCESS *old_pipeline;
  sigset_t set, oset;
  struct pipeline_saver *saver;

  BLOCK_CHILD (set, oset);
  old_pipeline = the_pipeline;
  the_pipeline = saved_pipeline->pipeline;
  already_making_children = saved_pipeline->already_making_children;
  saver = saved_pipeline;
  saved_pipeline = saved_pipeline->next;
  free (saver);
  UNBLOCK_CHILD (oset);

  if (discard && old_pipeline)
    {
      discard_pipeline (old_pipeline);
      return ((PROCESS *)NULL);
    }
  return old_pipeline;
}

/* Start building a pipeline.  */
void
Bash::start_pipeline (void)
{
  if (the_pipeline)
    {
      cleanup_the_pipeline ();
      /* pipeline_pgrp is always equal to shell_pgrp. */
      if (pipeline_pgrp != shell_pgrp)
	pipeline_pgrp = 0;
    }

}

/* Stop building a pipeline.  Install the process list in the job array.
   This returns the index of the newly installed job.
   DEFERRED is a command structure to be executed upon satisfactory
   execution exit of this pipeline. */
int
Bash::stop_pipeline (int async, COMMAND *deferred)
{
   int i, j;
  JOB *newjob;
  sigset_t set, oset;

  BLOCK_CHILD (set, oset);


  cleanup_dead_jobs ();

  if (js.j_jobslots == 0)
   {
      js.j_jobslots = JOB_SLOTS;
      jobs = (JOB **)xmalloc (js.j_jobslots * sizeof (JOB *));

      /* Now blank out these new entries. */
      for (i = 0; i < js.j_jobslots; i++)
	jobs[i] = (JOB *)NULL;

      js.j_firstj = js.j_lastj = js.j_njobs = 0;
    }

  /* Scan from the last slot backward, looking for the next free one. */
  /* XXX - revisit this interactive assumption */
  /* XXX - this way for now */
  if (interactive)
    {
      for (i = js.j_jobslots; i; i--)
	if (jobs[i - 1])
	  break;
    }
  else
    {
#if 0
      /* This wraps around, but makes it inconvenient to extend the array */
      for (i = js.j_lastj+1; i != js.j_lastj; i++)
	{
	  if (i >= js.j_jobslots)
	    i = 0;
	  if (jobs[i] == 0)
	    break;
	}	
      if (i == js.j_lastj)
        i = js.j_jobslots;
#else
      /* This doesn't wrap around yet. */
      for (i = js.j_lastj ? js.j_lastj + 1 : js.j_lastj; i < js.j_jobslots; i++)
	if (jobs[i] == 0)
	  break;
#endif
    }

  /* Do we need more room? */

  /* First try compaction */
  if ((interactive_shell == 0 || subshell_environment) && i == js.j_jobslots && js.j_jobslots >= MAX_JOBS_IN_ARRAY)
    i = compact_jobs_list (0);

  /* If we can't compact, reallocate */
  if (i == js.j_jobslots)
    {
      js.j_jobslots += JOB_SLOTS;
      jobs = (JOB **)xrealloc (jobs, (js.j_jobslots * sizeof (JOB *)));

      for (j = i; j < js.j_jobslots; j++)
	jobs[j] = (JOB *)NULL;
    }

  /* Add the current pipeline to the job list. */
  if (the_pipeline)
    {
       PROCESS *p;
      int any_running, any_stopped, n;

      newjob = (JOB *)xmalloc (sizeof (JOB));

      for (n = 1, p = the_pipeline; p->next != the_pipeline; n++, p = p->next)
	;
      p->next = (PROCESS *)NULL;
      newjob->pipe = REVERSE_LIST (the_pipeline, PROCESS *);
      for (p = newjob->pipe; p->next; p = p->next)
	;
      p->next = newjob->pipe;

      the_pipeline = (PROCESS *)NULL;
      newjob->pgrp = pipeline_pgrp;

      /* pipeline_pgrp is shell_pgrp or 0 here. */
      if (pipeline_pgrp != shell_pgrp)
	pipeline_pgrp = 0;

      newjob->flags = 0;
      if (pipefail_opt)
	newjob->flags |= J_PIPEFAIL;

      /* Set the state of this pipeline. */
      p = newjob->pipe;
      any_running = any_stopped = 0;
      do
	{
	  any_running |= PRUNNING (p);
	  any_stopped |= PSTOPPED (p);
	  p = p->next;
	}
      while (p != newjob->pipe);

      newjob->state = any_running ? JRUNNING : (any_stopped ? JSTOPPED : JDEAD);
      newjob->wd = job_working_directory ();
      newjob->deferred = deferred;

      newjob->j_cleanup = (sh_vptrfunc_t )NULL;
      newjob->cleanarg = (PTR_T) NULL;

      jobs[i] = newjob;
      if (newjob->state == JDEAD && (newjob->flags & J_FOREGROUND))
	setjstatus (i);
      if (newjob->state == JDEAD)
	{
	  js.c_reaped += n;	/* wouldn't have been done since this was not part of a job */
	  js.j_ndead++;
	}
      js.c_injobs += n;

      js.j_lastj = i;
      js.j_njobs++;
    }
  else
    newjob = (JOB *)NULL;

  if (newjob)
    js.j_lastmade = newjob;

  if (async)
    {
      if (newjob)
	{
	  newjob->flags &= ~J_FOREGROUND;
	  newjob->flags |= J_ASYNC;
	  js.j_lastasync = newjob;
	}
      reset_current ();
    }
  else
    {
      if (newjob)
	{
	  newjob->flags |= J_FOREGROUND;
	}
    }

  stop_making_children ();
  UNBLOCK_CHILD (oset);
  return (newjob ? i : js.j_current);
}

/* Functions to manage the list of exited background pids whose status has
   been saved.

   pidstat_table:

   The current implementation is a hash table using a single (separate) arena
   for storage that can be allocated and freed as a unit.  The size of the hash
   table is a multiple of PIDSTAT_TABLE_SZ (4096) and multiple PIDs that hash
   to the same value are chained through the bucket_next and bucket_prev
   pointers (basically coalesced hashing for collision resolution).

   bgpids.storage:

   All pid/status storage is done using the circular buffer bgpids.storage.
   This must contain at least js.c_childmax entries.  The circular buffer is
   used to supply the ordered list Posix requires ("the last CHILD_MAX
   processes").  To avoid searching the entire storage table for a given PID,
   the hash table (pidstat_table) holds pointers into the storage arena and
   uses a doubly-linked list of cells (bucket_next/bucket_prev, also pointers
   into the arena) to implement collision resolution. */

/* The number of elements in bgpids.storage always has to be > js.c_childmax for
   the circular buffer to work right. */
       void
Bash::bgp_resize (void)
{
  ps_index_t nsize, nsize_cur, nsize_max;
  ps_index_t psi;

  if (bgpids.nalloc == 0)
    {
      /* invalidate hash table when bgpids table is reallocated */
      for (psi = 0; psi < PIDSTAT_TABLE_SZ; psi++)
        pidstat_table[psi] = NO_PIDSTAT;
      nsize = BGPIDS_TABLE_SZ;	/* should be power of 2 */
      bgpids.head = 0;
    }
  else
    nsize = bgpids.nalloc;

  nsize_max = TYPE_MAXIMUM (ps_index_t);
  nsize_cur = (ps_index_t)js.c_childmax;
  if (nsize_cur < 0)				/* overflow */
    nsize_cur = MAX_CHILD_MAX;

  while (nsize > 0 && nsize < nsize_cur)	/* > 0 should catch overflow */
    nsize <<= 1;
  if (nsize > nsize_max || nsize <= 0)		/* overflow? */
    nsize = nsize_max;
  if (nsize > MAX_CHILD_MAX)
    nsize = nsize_max = MAX_CHILD_MAX;		/* hard cap */

  if (bgpids.nalloc < nsize_cur && bgpids.nalloc < nsize_max)
    {
      bgpids.storage = (struct pidstat *)xrealloc (bgpids.storage, nsize * sizeof (struct pidstat));

      for (psi = bgpids.nalloc; psi < nsize; psi++)
	bgpids.storage[psi].pid = NO_PID;

      bgpids.nalloc = nsize;

    }
  else if (bgpids.head >= bgpids.nalloc)	/* wrap around */
    bgpids.head = 0;
}

       ps_index_t
Bash::bgp_getindex (void)
{
  if (bgpids.nalloc < (ps_index_t)js.c_childmax || bgpids.head >= bgpids.nalloc)
    bgp_resize ();

  pshash_delindex (bgpids.head);		/* XXX - clear before reusing */
  return bgpids.head++;
}

       ps_index_t *
Bash::pshash_getbucket (pid_t pid)
{
  unsigned long hash;		/* XXX - u_bits32_t */

  hash = pid * 0x9e370001UL;
  return (&pidstat_table[hash % PIDSTAT_TABLE_SZ]);
}

       struct pidstat *
Bash::bgp_add (pid_t pid, int status)
{
  ps_index_t *bucket, psi;
  struct pidstat *ps;

  /* bucket == existing chain of pids hashing to same value
     psi = where were going to put this pid/status */

  bucket = pshash_getbucket (pid);	/* index into pidstat_table */
  psi = bgp_getindex ();		/* bgpids.head, index into storage */

  /* XXX - what if psi == *bucket? */
  if (psi == *bucket)
    {
      internal_debug ("hashed pid %d (pid %d) collides with bgpids.head, skipping", psi, pid);
      bgpids.storage[psi].pid = NO_PID;		/* make sure */
      psi = bgp_getindex ();			/* skip to next one */
    }

  ps = &bgpids.storage[psi];

  ps->pid = pid;
  ps->status = status;
  ps->bucket_next = *bucket;
  ps->bucket_prev = NO_PIDSTAT;

  bgpids.npid++;

#if 0
  if (bgpids.npid > js.c_childmax)
    bgp_prune ();
#endif

  if (ps->bucket_next != NO_PIDSTAT)
    bgpids.storage[ps->bucket_next].bucket_prev = psi;

  *bucket = psi;		/* set chain head in hash table */

  return ps;
}

       void
Bash::pshash_delindex (ps_index_t psi)
{
  struct pidstat *ps;
  ps_index_t *bucket;

  ps = &bgpids.storage[psi];
  if (ps->pid == NO_PID)
    return;

  if (ps->bucket_next != NO_PIDSTAT)
    bgpids.storage[ps->bucket_next].bucket_prev = ps->bucket_prev;
  if (ps->bucket_prev != NO_PIDSTAT)
    bgpids.storage[ps->bucket_prev].bucket_next = ps->bucket_next;
  else
    {
      bucket = pshash_getbucket (ps->pid);
      *bucket = ps->bucket_next;	/* deleting chain head in hash table */
    }

  /* clear out this cell, in case it gets reused. */
  ps->pid = NO_PID;
  ps->bucket_next = ps->bucket_prev = NO_PIDSTAT;
}

       int
Bash::bgp_delete (pid_t pid)
{
  ps_index_t psi, orig_psi;

  if (bgpids.storage == 0 || bgpids.nalloc == 0 || bgpids.npid == 0)
    return 0;

  /* Search chain using hash to find bucket in pidstat_table */
  for (orig_psi = psi = *(pshash_getbucket (pid)); psi != NO_PIDSTAT; psi = bgpids.storage[psi].bucket_next)
    {
      if (bgpids.storage[psi].pid == pid)
	break;
      if (orig_psi == bgpids.storage[psi].bucket_next)	/* catch reported bug */
	{
	  internal_warning (_("bgp_delete: LOOP: psi (%d) == storage[psi].bucket_next"), psi);
	  return 0;
	}
    }

  if (psi == NO_PIDSTAT)
    return 0;		/* not found */

#if 0
  itrace("bgp_delete: deleting %d", pid);
#endif

  pshash_delindex (psi);	/* hash table management */

  bgpids.npid--;
  return 1;
}

/* Clear out the list of saved statuses */
       void
Bash::bgp_clear (void)
{
  if (bgpids.storage == 0 || bgpids.nalloc == 0)
    return;

  free (bgpids.storage);

  bgpids.storage = 0;
  bgpids.nalloc = 0;
  bgpids.head = 0;

  bgpids.npid = 0;
}

/* Search for PID in the list of saved background pids; return its status if
   found.  If not found, return -1.  We hash to the right spot in pidstat_table
   and follow the bucket chain to the end. */
       int
Bash::bgp_search (pid_t pid)
{
  ps_index_t psi, orig_psi;

  if (bgpids.storage == 0 || bgpids.nalloc == 0 || bgpids.npid == 0)
    return -1;

  /* Search chain using hash to find bucket in pidstat_table */
  for (orig_psi = psi = *(pshash_getbucket (pid)); psi != NO_PIDSTAT; psi = bgpids.storage[psi].bucket_next)
    {
      if (bgpids.storage[psi].pid == pid)
	return (bgpids.storage[psi].status);
      if (orig_psi == bgpids.storage[psi].bucket_next)	/* catch reported bug */
	{
	  internal_warning (_("bgp_search: LOOP: psi (%d) == storage[psi].bucket_next"), psi);
	  return -1;
	}
    }

  return -1;
}

#if 0
static void
bgp_prune (void)
{
  return;
}
#endif

/* Find any pid in the bgpids table and return it. It's pretty much random
   because of how the hashing works, so we just return the first one. */
       struct pidstat *
Bash::bgp_findone (void)
{
  ps_index_t psi;

  if (bgpids.storage == 0 || bgpids.nalloc == 0 || bgpids.npid == 0)
    return NULL;
  for (psi = 0; psi < bgpids.nalloc; psi++)
    if (bgpids.storage[psi].pid != NO_PID)
      return (&bgpids.storage[psi]);
  return NULL;
}

/* External interface to bgp_add/bgp_search/bgp_delete; takes care of blocking
   and unblocking SIGCHLD if needed. If retrieve_proc_status or delete_proc_status
   is called with BLOCK non-zero, the caller must block and unblock SIGCHLD. */

void
Bash::save_proc_status (pid_t pid, int status)
{
  sigset_t set, oset;

  BLOCK_CHILD (set, oset);
  bgp_add (pid, process_exit_status (status));
  UNBLOCK_CHILD (oset);  
}

int
Bash::retrieve_proc_status (pid_t pid, int block)
{
  int r;
  sigset_t set, oset;

  if (block)
    BLOCK_CHILD (set, oset);
  r = bgp_search (pid);
  if (block)
    UNBLOCK_CHILD (oset);
  return r;
}

void
Bash::delete_proc_status (pid_t pid, int block)
{
  sigset_t set, oset;

  if (block)
    BLOCK_CHILD (set, oset);
  bgp_delete (pid);
  if (block)
    UNBLOCK_CHILD (oset);
}

#if defined (PROCESS_SUBSTITUTION)
/* Functions to add and remove PROCESS * children from the list of running
   asynchronous process substitutions. The list is currently a simple singly
   linked list of PROCESS *, so it works with the set of callers that want
   a child. subst.c:process_substitute adds to the list, the various wait*
   functions manipulate child->running and child->status, and processes are
   eventually removed from the list and added to the bgpids table. */

       void
Bash::procsub_free (PROCESS *p)
{
  FREE (p->command);
  free (p);
}
    
PROCESS *
Bash::procsub_add (PROCESS *p)
{
  sigset_t set, oset;

  BLOCK_CHILD (set, oset);
  if (procsubs.head == 0)
    {
      procsubs.head = procsubs.end = p;
      procsubs.nproc = 0;
    }
  else
    {
      procsubs.end->next = p;
      procsubs.end = p;
    }
  procsubs.nproc++;
  UNBLOCK_CHILD (oset);

  return p;
}

PROCESS *
Bash::procsub_search (pid_t pid, int block)
{
  PROCESS *p;
  sigset_t set, oset;

  if (block)
    BLOCK_CHILD (set, oset);
  for (p = procsubs.head; p; p = p->next)
    if (p->pid == pid)
      break;
  if (block)
    UNBLOCK_CHILD (oset);

  return p;
}

/* Take the PROCESS * corresponding to PID out of the procsubs list and
   return it. */
PROCESS *
Bash::procsub_delete (pid_t pid, int block)
{
  PROCESS *p, *prev;
  sigset_t set, oset;

  if (block)
    BLOCK_CHILD (set, oset);
  for (p = prev = procsubs.head; p; prev = p, p = p->next)
    if (p->pid == pid)
      {
	prev->next = p->next;
	break;
      }

  if (p == 0)
    {
      if (block)
	UNBLOCK_CHILD (oset);
      return p;
    }

  if (p == procsubs.head)
    procsubs.head = procsubs.head->next;
  else if (p == procsubs.end)
    procsubs.end = prev;

  procsubs.nproc--;
  if (procsubs.nproc == 0)
    procsubs.head = procsubs.end = 0;
  else if (procsubs.nproc == 1)		/* XXX */
    procsubs.end = procsubs.head;

  /* this can't be called anywhere in a signal handling path */
  bgp_add (p->pid, process_exit_status (p->status));

  if (block)
    UNBLOCK_CHILD (oset);
  return (p);  
}

int
Bash::procsub_waitpid (pid_t pid)
{
  PROCESS *p;
  int r;

  p = procsub_search (pid, 1);
  if (p == 0)
    return -1;
  if (p->running == PS_DONE)
    return (p->status);
  r = wait_for (p->pid, 0);
  return (r);			/* defer removing until later */
}

void
Bash::procsub_waitall (void)
{
  PROCESS *p;
  int r;

  for (p = procsubs.head; p; p = p->next)
    {
      if (p->running == PS_DONE)
	continue;
      r = wait_for (p->pid, 0);
    }
}

void
Bash::procsub_clear (void)
{
  PROCESS *p, *ps;
  sigset_t set, oset;

  BLOCK_CHILD (set, oset);
  for (ps = procsubs.head; ps; )
    {
      p = ps;
      ps = ps->next;
      procsub_free (p);
    }
  procsubs.head = procsubs.end = 0;
  procsubs.nproc = 0;

  last_procsub_child = NULL;
  UNBLOCK_CHILD (oset);
}

/* Must be called with SIGCHLD blocked. */
void
Bash::procsub_prune (void)
{
  PROCESS *ohead, *oend, *ps, *p;
  int onproc;

  if (procsubs.nproc == 0)
    return;

  ohead = procsubs.head;
  oend = procsubs.end;
  onproc = procsubs.nproc;

  procsubs.head = procsubs.end = 0;
  procsubs.nproc = 0;

  for (p = ohead; p; )
    {
      ps = p->next;
      p->next = 0;
      if (p->running == PS_DONE)
	{
	  bgp_add (p->pid, process_exit_status (p->status));
	  if (p == last_procsub_child)
	    last_procsub_child = NULL;
	  procsub_free (p);
	}
      else
	procsub_add (p);
      p = ps;
    }
}

void
Bash::procsub_reap (void)
{
  int os;

  QUEUE_SIGCHLD(os);
  procsub_prune ();
  UNQUEUE_SIGCHLD (os);
}

void
Bash::procsub_setflag (pid_t pid, int flag, int block)
{
  sigset_t set, oset;
  PROCESS *p;

  if (block)
    BLOCK_CHILD (set, oset);

  for (p = procsubs.head; p; p = p->next)
    if (p->pid == pid || pid == ANY_PID)
      p->flags |= flag;

  if (block)
    UNBLOCK_CHILD (oset);
}

void
Bash::procsub_unsetflag (pid_t pid, int flag, int block)
{
  sigset_t set, oset;
  PROCESS *p;

  if (block)
    BLOCK_CHILD (set, oset);

  for (p = procsubs.head; p; p = p->next)
    if (p->pid == pid || pid == ANY_PID)
      p->flags &= ~flag;

  if (block)
    UNBLOCK_CHILD (oset);
}
#endif

/* Reset the values of js.j_lastj and js.j_firstj after one or both have
   been deleted.  The caller should check whether js.j_njobs is 0 before
   calling this.  This wraps around, but the rest of the code does not.  At
   this point, it should not matter. */
       void
Bash::reset_job_indices (void)
{
  int old;

  if (jobs[js.j_firstj] == 0)
    {
      old = js.j_firstj++;
      if (old >= js.j_jobslots)
	old = js.j_jobslots - 1;
      while (js.j_firstj != old)
	{
	  if (js.j_firstj >= js.j_jobslots)
	    js.j_firstj = 0;
	  if (jobs[js.j_firstj] || js.j_firstj == old)	/* needed if old == 0 */
	    break;
	  js.j_firstj++;
	}
      if (js.j_firstj == old)
	js.j_firstj = js.j_lastj = js.j_njobs = 0;
    }
  if (jobs[js.j_lastj] == 0)
    {
      old = js.j_lastj--;
      if (old < 0)
	old = 0;
      while (js.j_lastj != old)
	{
	  if (js.j_lastj < 0)
	    js.j_lastj = js.j_jobslots - 1;
	  if (jobs[js.j_lastj] || js.j_lastj == old)	/* needed if old == js.j_jobslots */
	    break;
	  js.j_lastj--;
	}
      if (js.j_lastj == old)
	js.j_firstj = js.j_lastj = js.j_njobs = 0;
    }
}
      
/* Delete all DEAD jobs that the user had received notification about. */
       void
Bash::cleanup_dead_jobs (void)
{
   int i;
  int os;

  /* Even if the jobs list is frozen or there aren't any background jobs,
     clean up any terminated process substitutions. */
  if (js.j_jobslots == 0 || jobs_list_frozen)
    {
#if defined (PROCESS_SUBSTITUTION)
      procsub_reap ();
#endif
      return;
    }

  QUEUE_SIGCHLD(os);

  /* XXX could use js.j_firstj and js.j_lastj here */
  for (i = 0; i < js.j_jobslots; i++)
    {
      if (i < js.j_firstj && jobs[i])
	INTERNAL_DEBUG (("cleanup_dead_jobs: job %d non-null before js.j_firstj (%d)", i, js.j_firstj));
      if (i > js.j_lastj && jobs[i])
	INTERNAL_DEBUG(("cleanup_dead_jobs: job %d non-null after js.j_lastj (%d)", i, js.j_lastj));

      if (jobs[i] == 0 || DEADJOB (i) == 0)
	continue;		/* not a candidate */
      else if (IS_NOTIFIED (i))
	delete_job (i, 0);	/* already notified */
      else if (IS_FOREGROUND (i) && job_killed_by_signal (i) == 0)
	delete_job (i, 0);	/* we won't notify about this */
    }

#if defined (PROCESS_SUBSTITUTION)
  /* Don't need to call procsub_reap() since SIGCHLD is already blocked. */
  procsub_prune ();
#endif

#if defined (COPROCESS_SUPPORT)
  coproc_reap ();
#endif

  UNQUEUE_SIGCHLD(os);
}

       int
Bash::processes_in_job (int job)
{
  int nproc;
   PROCESS *p;

  nproc = 0;
  p = jobs[job]->pipe;
  do
    {
      p = p->next;
      nproc++;
    }
  while (p != jobs[job]->pipe);

  return nproc;
}

       void
Bash::delete_old_job (pid_t pid)
{
  PROCESS *p;
  int job;

  job = find_job (pid, 0, &p);
  if (job != NO_JOB)
    {
      INTERNAL_DEBUG (("delete_old_job: found pid %d in job %d with state %d", pid, job, jobs[job]->state));
      if (JOBSTATE (job) == JDEAD)
	delete_job (job, DEL_NOBGPID);
      else
	{
	  internal_debug (_("forked pid %d appears in running job %d"), pid, job+1);
	  if (p)
	    p->pid = 0;
	}
    }
}

/* Reallocate and compress the jobs list.  This returns with a jobs array
   whose size is a multiple of JOB_SLOTS and can hold the current number of
   jobs.  Heuristics are used to minimize the number of new reallocs. */
       void
Bash::realloc_jobs_list (void)
{
  sigset_t set, oset;
  int nsize, i, j, ncur, nprev;
  JOB **nlist;

  ncur = nprev = NO_JOB;
  nsize = ((js.j_njobs + JOB_SLOTS - 1) / JOB_SLOTS);
  nsize *= JOB_SLOTS;
  i = js.j_njobs % JOB_SLOTS;
  if (i == 0 || i > (JOB_SLOTS >> 1))
    nsize += JOB_SLOTS;

  BLOCK_CHILD (set, oset);
  nlist = (js.j_jobslots == nsize) ? jobs : (JOB **) xmalloc (nsize * sizeof (JOB *));

  js.c_reaped = js.j_ndead = 0;
  for (i = j = 0; i < js.j_jobslots; i++)
    if (jobs[i])
      {
	if (i == js.j_current)
	  ncur = j;
	if (i == js.j_previous)
	  nprev = j;
	nlist[j++] = jobs[i];
	if (jobs[i]->state == JDEAD)
	  {
	    js.j_ndead++;
	    js.c_reaped += processes_in_job (i);
	  }
      }

#if 0
  itrace ("realloc_jobs_list: resize jobs list from %d to %d", js.j_jobslots, nsize);
  itrace ("realloc_jobs_list: j_lastj changed from %d to %d", js.j_lastj, (j > 0) ? j - 1 : 0);
  itrace ("realloc_jobs_list: j_njobs changed from %d to %d", js.j_njobs, j);
  itrace ("realloc_jobs_list: js.j_ndead %d js.c_reaped %d", js.j_ndead, js.c_reaped);
#endif

  js.j_firstj = 0;
  js.j_lastj = (j > 0) ? j - 1 : 0;
  js.j_njobs = j;
  js.j_jobslots = nsize;

  /* Zero out remaining slots in new jobs list */
  for ( ; j < nsize; j++)
    nlist[j] = (JOB *)NULL;

  if (jobs != nlist)
    {
      free (jobs);
      jobs = nlist;
    }

  if (ncur != NO_JOB)
    js.j_current = ncur;
  if (nprev != NO_JOB)
    js.j_previous = nprev;

  /* Need to reset these */
  if (js.j_current == NO_JOB || js.j_previous == NO_JOB || js.j_current > js.j_lastj || js.j_previous > js.j_lastj)
    reset_current ();

#if 0
  itrace ("realloc_jobs_list: reset js.j_current (%d) and js.j_previous (%d)", js.j_current, js.j_previous);
#endif

  UNBLOCK_CHILD (oset);
}

/* Compact the jobs list by removing dead jobs.  Assume that we have filled
   the jobs array to some predefined maximum.  Called when the shell is not
   the foreground process (subshell_environment != 0).  Returns the first
   available slot in the compacted list.  If that value is js.j_jobslots, then
   the list needs to be reallocated.  The jobs array may be in new memory if
   this returns > 0 and < js.j_jobslots.  FLAGS is reserved for future use. */
       int
Bash::compact_jobs_list (int flags)
{
  if (js.j_jobslots == 0 || jobs_list_frozen)
    return js.j_jobslots;

  reap_dead_jobs ();
  realloc_jobs_list ();

#if 0
  itrace("compact_jobs_list: returning %d", (js.j_lastj || jobs[js.j_lastj]) ? js.j_lastj + 1 : 0);
#endif

  return ((js.j_lastj || jobs[js.j_lastj]) ? js.j_lastj + 1 : 0);
}

/* Delete the job at INDEX from the job list.  Must be called
   with SIGCHLD blocked. */
void
Bash::delete_job (int job_index, int dflags)
{
   JOB *temp;
  PROCESS *proc;
  int ndel;

  if (js.j_jobslots == 0 || jobs_list_frozen)
    return;

  if ((dflags & DEL_WARNSTOPPED) && subshell_environment == 0 && STOPPED (job_index))
    internal_warning (_("deleting stopped job %d with process group %ld"), job_index+1, (long)jobs[job_index]->pgrp);
  temp = jobs[job_index];
  if (temp == 0)
    return;

  if ((dflags & DEL_NOBGPID) == 0 && (temp->flags & (J_ASYNC|J_FOREGROUND)) == J_ASYNC)
    {
      proc = find_last_proc (job_index, 0);
      if (proc)
	bgp_add (proc->pid, process_exit_status (proc->status));
    }

  jobs[job_index] = (JOB *)NULL;
  if (temp == js.j_lastmade)
    js.j_lastmade = 0;
  else if (temp == js.j_lastasync)
    js.j_lastasync = 0;

  free (temp->wd);
  ndel = discard_pipeline (temp->pipe);

  js.c_injobs -= ndel;
  if (temp->state == JDEAD)
    {
      /* XXX - save_pipeline and restore_pipeline (e.g., for DEBUG trap) can
	 mess with this total. */
      js.c_reaped -= ndel;	/* assumes proc hadn't been reaped earlier */
      js.j_ndead--;
      if (js.c_reaped < 0)
	{
	  INTERNAL_DEBUG (("delete_job (%d pgrp %d): js.c_reaped (%d) < 0 ndel = %d js.j_ndead = %d", job_index, temp->pgrp, js.c_reaped, ndel, js.j_ndead));
	  js.c_reaped = 0;
	}
    }

  if (temp->deferred)
    dispose_command (temp->deferred);

  free (temp);

  js.j_njobs--;
  if (js.j_njobs == 0)
    js.j_firstj = js.j_lastj = 0;
  else if (jobs[js.j_firstj] == 0 || jobs[js.j_lastj] == 0)
    reset_job_indices ();

  if (job_index == js.j_current || job_index == js.j_previous)
    reset_current ();
}

/* Must be called with SIGCHLD blocked. */
void
Bash::nohup_job (int job_index)
{
   JOB *temp;

  if (js.j_jobslots == 0)
    return;

  if (temp = jobs[job_index])
    temp->flags |= J_NOHUP;
}

PROCESS *
Bash::alloc_process (char *name, pid_t pid)
{
  PROCESS *t;

  t = (PROCESS *)xmalloc (sizeof (PROCESS));
  t->pid = pid;
  WSTATUS (t->status) = 0;
  t->running = PS_RUNNING;	/* default */
  t->flags = 0;
  t->command = name;
  t->next = (PROCESS *)0;

  return (t);
}

void
Bash::dispose_process (PROCESS *t)
{
  FREE (t->command);
  free (t);
}
  
/* Get rid of the data structure associated with a process chain. */
int
Bash::discard_pipeline (PROCESS *chain)
{
   PROCESS *thisp, *next;
  int n;

  thisp = chain;
  n = 0;
  do
    {
      next = thisp->next;
      dispose_process (thisp);
      n++;
      thisp = next;
    }
  while (thisp != chain);

  return n;
}

/* Add this process to the chain being built in the_pipeline.
   NAME is the command string that will be exec'ed later.
   PID is the process id of the child. Returns the PROCESS *
   we just created if the caller wants to use it or set flags. */
       PROCESS *
Bash::add_process (char *name, pid_t pid)
{
  PROCESS *t, *p;

#if defined (RECYCLES_PIDS)
  int j;
  p = find_process (pid, 0, &j);
  if (p)
    {
      if (j == NO_JOB)
	internal_debug ("add_process: process %5ld (%s) in the_pipeline", (long)p->pid, p->command);
      if (PALIVE (p))
	internal_warning (_("add_process: pid %5ld (%s) marked as still alive"), (long)p->pid, p->command);
      p->running = PS_RECYCLED;		/* mark as recycled */
    }
#endif

  t = alloc_process (name, pid);
  t->next = the_pipeline;
  the_pipeline = t;

  if (t->next == 0)
    t->next = t;
  else
    {
      p = t->next;
      while (p->next != t->next)
	p = p->next;
      p->next = t;
    }

  return t;
}

/* Create a (dummy) PROCESS with NAME, PID, and STATUS, and make it the last
   process in jobs[JID]->pipe.  Used by the lastpipe code. */
void
Bash::append_process (char *name, pid_t pid, int status, int jid)
{
  PROCESS *t, *p;

  t = alloc_process (name, pid);

  /* set process exit status using offset discovered by configure */
  t->status = (status & 0xff) << WEXITSTATUS_OFFSET;
  t->running = PS_DONE;

  js.c_reaped++;	/* XXX */

  for (p = jobs[jid]->pipe; p->next != jobs[jid]->pipe; p = p->next)
    ;
  p->next = t;
  t->next = jobs[jid]->pipe;
}

#if 0
/* Take the last job and make it the first job.  Must be called with
   SIGCHLD blocked. */
int
rotate_the_pipeline (void)
{
  PROCESS *p;

  if (the_pipeline->next == the_pipeline)
    return;
  for (p = the_pipeline; p->next != the_pipeline; p = p->next)
    ;
  the_pipeline = p;
}

/* Reverse the order of the processes in the_pipeline.  Must be called with
   SIGCHLD blocked. */
int
reverse_the_pipeline (void)
{
  PROCESS *p, *n;

  if (the_pipeline->next == the_pipeline)
    return;

  for (p = the_pipeline; p->next != the_pipeline; p = p->next)
    ;
  p->next = (PROCESS *)NULL;

  n = REVERSE_LIST (the_pipeline, PROCESS *);

  the_pipeline = n;
  for (p = the_pipeline; p->next; p = p->next)
    ;
  p->next = the_pipeline;
}
#endif

/* Map FUNC over the list of jobs.  If FUNC returns non-zero,
   then it is time to stop mapping, and that is the return value
   for map_over_jobs.  FUNC is called with a JOB, arg1, arg2,
   and INDEX. */
       int
Bash::map_over_jobs (sh_job_map_func_t func, int arg1, int arg2)
{
   int i;
  int result;
  sigset_t set, oset;

  if (js.j_jobslots == 0)
    return 0;

  BLOCK_CHILD (set, oset);

  /* XXX could use js.j_firstj here */
  for (i = result = 0; i < js.j_jobslots; i++)
    {
      if (i < js.j_firstj && jobs[i])
	INTERNAL_DEBUG (("map_over_jobs: job %d non-null before js.j_firstj (%d)", i, js.j_firstj));
      if (i > js.j_lastj && jobs[i])
	INTERNAL_DEBUG (("map_over_jobs: job %d non-null after js.j_lastj (%d)", i, js.j_lastj));

      if (jobs[i])
	{
	  result = (this->*func) (jobs[i], arg1, arg2, i);
	  if (result)
	    break;
	}
    }

  UNBLOCK_CHILD (oset);

  return (result);
}

/* Cause all the jobs in the current pipeline to exit. */
void
Bash::terminate_current_pipeline (void)
{
  PROCESS *p;

  if (pipeline_pgrp && pipeline_pgrp != shell_pgrp)
    {
      sh_killpg (pipeline_pgrp, SIGTERM);
      sh_killpg (pipeline_pgrp, SIGCONT);
      sh_killpg (pipeline_pgrp, SIGKILL);
    }
  else if (pipeline_pgrp && pipeline_pgrp == shell_pgrp && (p = the_pipeline))
    {
      do
	{
	  sh_kill (p->pid, SIGTERM);
	  sh_kill (p->pid, SIGCONT);
	  sh_kill (p->pid, SIGKILL);
	  p = p->next;
	}
      while (p != the_pipeline);
    }
}

/* Cause all jobs, running or stopped, to receive a hangup signal.  If
   a job is marked J_NOHUP, don't send the SIGHUP. */
void
Bash::hangup_all_jobs (void)
{
   int i;

  /* XXX could use js.j_firstj here */
  for (i = 0; i < js.j_jobslots; i++)
    {
      if (jobs[i])
	{
	  if  (jobs[i]->flags & J_NOHUP)
	    continue;
	  sh_killpg (jobs[i]->pgrp, SIGHUP);
	  if (STOPPED (i))
	    sh_killpg (jobs[i]->pgrp, SIGCONT);
	}
    }
}

void
Bash::kill_current_pipeline (void)
{
  stop_making_children ();
  start_pipeline ();
}

       PROCESS *
Bash::find_pid_in_pipeline (pid_t pid, PROCESS *pipeline, int alive_only)
{
  PROCESS *p;

  p = pipeline;
  do
    {
      /* Return it if we found it.  Don't ever return a recycled pid. */
      if (p->pid == pid && ((alive_only == 0 && PRECYCLED(p) == 0) || PALIVE(p)))
	return (p);

      p = p->next;
    }
  while (p != pipeline);
  return ((PROCESS *)NULL);
}

/* Return the pipeline that PID belongs to.  Note that the pipeline
   doesn't have to belong to a job.  Must be called with SIGCHLD blocked.
   If JOBP is non-null, return the index of the job containing PID, or
   NO_JOB if PID doesn't belong to an existing job. */
       PROCESS *
Bash::find_pipeline (pid_t pid, int alive_only, int *jobp)
{
  int job;
  PROCESS *p;
  struct pipeline_saver *save;

  /* See if this process is in the pipeline that we are building. */
  p = (PROCESS *)NULL;
  if (jobp)
    *jobp = NO_JOB;

  if (the_pipeline && (p = find_pid_in_pipeline (pid, the_pipeline, alive_only)))
    return (p);

  /* Is this process in a saved pipeline? */
  for (save = saved_pipeline; save; save = save->next)
    if (save->pipeline && (p = find_pid_in_pipeline (pid, save->pipeline, alive_only)))
      return (p);

#if defined (PROCESS_SUBSTITUTION)
  if (procsubs.nproc > 0 && (p = procsub_search (pid, 0)) && ((alive_only == 0 && PRECYCLED(p) == 0) || PALIVE(p)))
    return (p);
#endif

  job = find_job (pid, alive_only, &p);
  if (jobp)
    *jobp = job;
  return (job == NO_JOB) ? (PROCESS *)NULL : jobs[job]->pipe;
}

/* Return the PROCESS * describing PID.  If JOBP is non-null return the index
   into the jobs array of the job containing PID or NO_JOB.  Must be called
   with SIGCHLD blocked. */
       PROCESS *
Bash::find_process (pid_t pid, int alive_only, int *jobp)
{
  PROCESS *p;

  p = find_pipeline (pid, alive_only, jobp);
  while (p && p->pid != pid)
    p = p->next;
  return p;
}

/* Return the job index that PID belongs to, or NO_JOB if it doesn't
   belong to any job.  Must be called with SIGCHLD blocked. */
       int
Bash::find_job (pid_t pid, int alive_only, PROCESS **procp)
{
   int i;
  PROCESS *p;

  /* XXX could use js.j_firstj here, and should check js.j_lastj */
  for (i = 0; i < js.j_jobslots; i++)
    {
      if (i < js.j_firstj && jobs[i])
	INTERNAL_DEBUG (("find_job: job %d non-null before js.j_firstj (%d)", i, js.j_firstj));
      if (i > js.j_lastj && jobs[i])
	INTERNAL_DEBUG (("find_job: job %d non-null after js.j_lastj (%d)", i, js.j_lastj));

      if (jobs[i])
	{
	  p = jobs[i]->pipe;

	  do
	    {
	      if (p->pid == pid && ((alive_only == 0 && PRECYCLED(p) == 0) || PALIVE(p)))
		{
		  if (procp)
		    *procp = p;
		  return (i);
		}

	      p = p->next;
	    }
	  while (p != jobs[i]->pipe);
	}
    }

  return (NO_JOB);
}

/* Find a job given a PID.  If BLOCK is non-zero, block SIGCHLD as
   required by find_job. */
int
Bash::get_job_by_pid (pid_t pid, int block, PROCESS **procp)
{
  int job;
  sigset_t set, oset;

  if (pid < 0)
    return (NO_JOB);

  if (block)
    BLOCK_CHILD (set, oset);

  job = find_job (pid, 0, procp);

  if (block)
    UNBLOCK_CHILD (oset);

  return job;
}

/* Print descriptive information about the job with leader pid PID. */
void
Bash::describe_pid (pid_t pid)
{
  int job;
  sigset_t set, oset;

  BLOCK_CHILD (set, oset);

  job = find_job (pid, 0, NULL);

  if (job != NO_JOB)
    fprintf (sh_stderr, "[%d] %ld\n", job + 1, (long)pid);
  else
    programming_error (_("describe_pid: %ld: no such pid"), (long)pid);

  UNBLOCK_CHILD (oset);
}

       char *
Bash::j_strsignal (int s)
{
  char *x;

  x = (char *)sigdescr_np (s);
  if (x == 0)
    {
      x = retcode_name_buffer;
      snprintf (x, sizeof(retcode_name_buffer), _("Signal %d"), s);
    }
  return x;
}

       char *
Bash::printable_job_status (int j, PROCESS *p, int format)
{
  int es;

  job_status_temp = _("Done");

  if (STOPPED (j) && format == 0)
    {
      if (posixly_correct == 0 || p == 0 || (WIFSTOPPED (p->status) == 0))
	job_status_temp = _("Stopped");
      else
	{
	  job_status_temp = retcode_name_buffer;
	  snprintf (job_status_temp, sizeof(retcode_name_buffer), _("Stopped(%s)"), signal_name (WSTOPSIG (p->status)));
	}
    }
  else if (RUNNING (j))
    job_status_temp = _("Running");
  else
    {
      if (WIFSTOPPED (p->status))
	job_status_temp = j_strsignal (WSTOPSIG (p->status));
      else if (WIFSIGNALED (p->status))
	job_status_temp = j_strsignal (WTERMSIG (p->status));
      else if (WIFEXITED (p->status))
	{
	  job_status_temp = retcode_name_buffer;
	  es = WEXITSTATUS (p->status);
	  if (es == 0)
	    {
	      strncpy (job_status_temp, _("Done"), sizeof (retcode_name_buffer) - 1);
	      job_status_temp[sizeof (retcode_name_buffer) - 1] = '\0';
	    }
	  else if (posixly_correct)
	    snprintf (job_status_temp, sizeof(retcode_name_buffer), _("Done(%d)"), es);
	  else
	    snprintf (job_status_temp, sizeof(retcode_name_buffer), _("Exit %d"), es);
	}
      else
	job_status_temp = _("Unknown status");
    }

  return job_status_temp;
}

/* This is the way to print out information on a job if you
   know the index.  FORMAT is:

    JLIST_STANDARD)   [1]+ Running	   emacs
    JLIST_LONG  )   [1]+ 2378 Running      emacs
    -1	  )   [1]+ 2378	      emacs

    JLIST_STANDARD)   [1]+ Stopped	   ls | more
    JLIST_LONG  )   [1]+ 2369 Stopped      ls
			 2367	    | more
    JLIST_PID_ONLY)
	Just list the pid of the process group leader (really
	the process group).
    JLIST_CHANGED_ONLY)
	Use format JLIST_STANDARD, but list only jobs about which
	the user has not been notified.
    JLIST_POSIX)
	Use format JLIST_STANDARD, list all background jobs, running
	and stopped, plus jobs about which the user has not been
	notified (that would be notified)
    JLIST_BGONLY)
	Use format JLIST_STANDARD, but restrict output to background
	jobs only. */

/* Print status for pipeline P.  If JOB_INDEX is >= 0, it is the index into
   the JOBS array corresponding to this pipeline.  FORMAT is as described
   above.  Must be called with SIGCHLD blocked.

   If you're printing a pipeline that's not in the jobs array, like the
   current pipeline as it's being created, pass -1 for JOB_INDEX */
       void
Bash::print_pipeline (PROCESS *p, int job_index, int format, FILE *stream)
{
  PROCESS *first, *last, *show;
  int es, name_padding;
  char *temp;

  if (p == 0)
    return;

  first = last = p;
  while (last->next != first)
    last = last->next;

  for (;;)
    {
      if (p != first)
	fprintf (stream, format ? "     " : " |");

      if (format != JLIST_STANDARD)
	{
	  fprintf (stream, "%5ld", (long)p->pid);
	  if (p == first)
	    fprintf (stream, " ");
	}

      if (p != first)
	fprintf (stream, " ");

      if (format > -1 && job_index >= 0)
	{
	  show = format ? p : last;
	  temp = printable_job_status (job_index, show, format);

	  if (p != first)
	    {
	      if (format)
		{
		  if (show->running == first->running &&
		      WSTATUS (show->status) == WSTATUS (first->status))
		    temp = (char *)"";
		}
	      else
		temp = (char *)NULL;
	    }

	  if (temp)
	    {
	      fprintf (stream, "%s", temp);

	      es = STRLEN (temp);
	      if (es == 0)
		es = 2;	/* strlen ("| ") */
	      name_padding = LONGEST_SIGNAL_DESC - es;

	      fprintf (stream, "%*s", name_padding, "");

	      if ((WIFSTOPPED (show->status) == 0) &&
		  (WIFCONTINUED (show->status) == 0) &&
		  WIFCORED (show->status))
		fprintf (stream, _("(core dumped) "));
	    }
	}

      if (p != first && format)
	fprintf (stream, "| ");

      if (p->command)
	fprintf (stream, "%s", p->command);

      if (p == last && job_index >= 0)
	{
	  temp = current_working_directory ();

	  if (RUNNING (job_index) && (IS_FOREGROUND (job_index) == 0))
	    fprintf (stream, " &");

	  if (strcmp (temp, jobs[job_index]->wd) != 0)
	    fprintf (stream,
	      _("  (wd: %s)"), polite_directory_format (jobs[job_index]->wd));
	}

      if (format || (p == last))
	{
	  /* We need to add a CR only if this is an interactive shell, and
	     we're reporting the status of a completed job asynchronously.
	     We can't really check whether this particular job is being
	     reported asynchronously, so just add the CR if the shell is
	     currently interactive and asynchronous notification is enabled. */
	  if (asynchronous_notification && interactive)
	    putc ('\r', stream);
	  fprintf (stream, "\n");
	}

      if (p == last)
	break;
      p = p->next;
    }
  fflush (stream);
}

/* We want to print information about a job if it's running or terminated in
   the background, if it's stopped, or if it was a foreground job terminated
   due to a signal that we don't ignore (SIGINT and possibly SIGTERM and
   SIGPIPE). If we change this, change the conditions in notify_of_job_status()
   so they stay consistent.

   This is for use by the jobs builtin. */

       int
Bash::should_notify (int job)
{
  /* Background jobs, stopped jobs whether they were in the foreground or
     background. */
  if ((IS_FOREGROUND (job) == 0) || STOPPED (job))
    return 1;

  /* Foreground job killed by a signal we report on. */
  if (DEADJOB (job) && IS_FOREGROUND (job) && job_killed_by_signal (job))
    return 1;

  return 0;		/* catch-all */  
}

/* Print information to STREAM about jobs[JOB_INDEX] according to FORMAT.
   Must be called with SIGCHLD blocked or queued with queue_sigchld */
       void
Bash::pretty_print_job (int job_index, int format, FILE *stream)
{
   PROCESS *p;

  /* If the jobs list is frozen, skip jobs we would remove and not report on */
  if (jobs_list_frozen && should_notify (job_index) == 0)
    return;

  if (format == JLIST_BGONLY && IS_FOREGROUND (job_index))
    return;

  /* Format only pid information about the process group leader? */
  if (format == JLIST_PID_ONLY)
    {
      fprintf (stream, "%ld\n", (long)jobs[job_index]->pipe->pid);
      return;
    }

  if (format == JLIST_CHANGED_ONLY)
    {
      if (IS_NOTIFIED (job_index))
	return;
      format = JLIST_STANDARD;
    }
  else if (format == JLIST_POSIX)
    {
      if (IS_FOREGROUND (job_index) && IS_NOTIFIED (job_index))
	return;
      format = JLIST_STANDARD;
    }

  if (format != JLIST_NONINTERACTIVE)
    fprintf (stream, "[%d]%c ", job_index + 1,
	      (job_index == js.j_current) ? '+':
		(job_index == js.j_previous) ? '-' : ' ');

  if (format == JLIST_NONINTERACTIVE)
    format = JLIST_LONG;

  if (format == JLIST_STANDARD)
    fprintf (stream, "%c", ' ');		/* used to be in print_pipeline */

  p = jobs[job_index]->pipe;
  print_pipeline (p, job_index, format, stream);

  /* We have printed information about this job.  When the job's
     status changes, waitchld () sets the notification flag to 0. */
  jobs[job_index]->flags |= J_NOTIFIED;
}

       int
Bash::print_job (JOB *job, int format, int state, int job_index)
{
  if (state == -1 || (JOB_STATE)state == job->state)
    pretty_print_job (job_index, format, sh_stdout);
  return (0);
}

void
Bash::list_one_job (JOB *job, int format, int ignore, int job_index)
{
  pretty_print_job (job_index, format, sh_stdout);
  cleanup_dead_jobs ();
}

void
Bash::list_stopped_jobs (int format)
{
  cleanup_dead_jobs ();
  map_over_jobs (&Bash::print_job, format, (int)JSTOPPED);
}

void
Bash::list_running_jobs (int format)
{
  cleanup_dead_jobs ();
  map_over_jobs (&Bash::print_job, format, (int)JRUNNING);
}

/* List jobs.  If FORMAT is non-zero, then the long form of the information
   is printed, else just a short version. */
void
Bash::list_all_jobs (int format)
{
  cleanup_dead_jobs ();
  map_over_jobs (&Bash::print_job, format, -1);
}

/* Fork, handling errors.  Returns the pid of the newly made child, or 0.
   COMMAND is just for remembering the name of the command; we don't do
   anything else with it.  ASYNC_P says what to do with the tty.  If
   non-zero, then don't give it away. */
pid_t
Bash::make_child (char *command, int flags)
{
  int async_p;
  unsigned int forksleep;
  sigset_t set, oset, oset_copy;
  pid_t pid;
  PROCESS *child;
  SigHandler *oterm;
  int pidfd;

  pidfd = -1;

  sigemptyset (&oset_copy);
  sh_sigprocmask (SIG_BLOCK, (sigset_t *)NULL, &oset_copy);
  sigaddset (&oset_copy, SIGTERM);

  /* Block SIGTERM here and unblock in child after fork resets the
     set of pending signals. */
  sigemptyset (&set);
  sigaddset (&set, SIGCHLD);
  sigaddset (&set, SIGINT);
  sigaddset (&set, SIGTERM);

  sigemptyset (&oset);
  sh_sigprocmask (SIG_BLOCK, &set, &oset);

  /* Blocked in the parent, child will receive it after unblocking SIGTERM */
  if (interactive_shell)
    oterm = set_signal_handler (SIGTERM, SIG_DFL);

  making_children ();

  async_p = (flags & FORK_ASYNC);
  forksleep = 1;

  /* If default_buffered_input is active, we are reading a script.  If
     the command is asynchronous, we have already duplicated /dev/null
     as fd 0, but have not changed the buffered stream corresponding to
     the old fd 0.  We don't want to sync the stream in this case. */
  if (default_buffered_input != -1 && (!async_p || default_buffered_input > 0))
    sync_buffered_stream (default_buffered_input);

  /* Create the child, handle severe errors.  Retry on EAGAIN. */
  if (flags & FORK_SPAWN)
    {
      /* Stage 5: the spawn child (DESIGN.md 6.2) instead of fork(): the
         caller (spawn_external_command) filled spawn_spec.  pid is the
         child either way; spawn_result says whether it exec'd or which step
         failed, the child having exited with the shell's status for it. */
      if (sh_spawn (&spawn_spec, &spawn_result) != 0)
	{
	  errno = spawn_result.err;
	  pid = -1;
	}
      else
	{
	  pid = spawn_result.pid;
	  pidfd = spawn_result.pidfd;
	  spawn_result.pidfd = -1;
	}
    }
  else if (flags & FORK_CLONE)
    {
      /* stage 7 (DESIGN.md 6.3): shell code runs on a clone of the instance
         in its own thread instead of a fork; see clone.c. */
      struct sh_clone *h = sh_clone_make ();
      if (h == NULL)
	pid = -1;
      else
	{
	  pid = h->vpid;
	  pidfd = -1;
	  this->sh_new_clone = h;
	}
    }
  else
  while ((pid = fork ()) < 0 && errno == EAGAIN && forksleep < FORKSLEEP_MAX)
    {
      /* bash-4.2 */
      /* keep SIGTERM blocked until we reset the handler to SIG_IGN */
      sh_sigprocmask (SIG_SETMASK, &oset_copy, (sigset_t *)NULL);
      /* If we can't create any children, try to reap some dead ones. */
      waitchld (-1, 0);

      errno = EAGAIN;		/* restore errno */
      sys_error ("fork: retry");

      {
	struct timespec fts;
	fts.tv_sec = forksleep;
	fts.tv_nsec = 0;
	if (sh_poll_fd (-1, &fts, NULL) < 0)
	  break;
      }
      forksleep <<= 1;

      if (interrupt_state)
	break;
      sh_sigprocmask (SIG_SETMASK, &set, (sigset_t *)NULL);
    }

  if (pid > 0 && pidfd < 0 && !(flags & FORK_CLONE))
    {
      /* stage 6 (DESIGN.md 6, children/pidfd/epoll row): a pidfd for the
         instance epoll set: the spawn child gets one from clone3, but the
         clone fallback (when clone3 is not available) and a forked child
         do not; pidfd_open(2) supplies it.  -1 (pid-only tracking) if the
         kernel lacks pidfd_open. */
      int e = errno;
      long fd = syscall (SYS_pidfd_open, pid, 0);
      pidfd = (fd >= 0) ? (int)fd : -1;
      errno = e;
    }

  if (pid != 0)
    if (interactive_shell)
      set_signal_handler (SIGTERM, oterm);

  if (pid < 0)
    {
      sys_error ("fork");

      /* Kill all of the processes in the current pipeline. */
      terminate_current_pipeline ();

      /* Discard the current pipeline, if any. */
      if (the_pipeline)
	kill_current_pipeline ();

      set_exit_status (EX_NOEXEC);
      throw_to_top_level ();	/* Reset signals, etc. */
    }

  if (pid == 0)
    {
      /* In the child.  Give this child the right process group, set the
	 signals to the default state for a new process. */
      pid_t mypid;

      /* stage 7: a fork() from a clone thread is an ordinary forked shell
	 child in a new process; it is not the clone any more (sh_exit ends
	 the process via the inherited boundary, see clone_thread_main). */
      if (sh_is_clone)
	{
	  sh_is_clone = 0;
	  sh_clone_thread_active = 0;
	  sh_cl = (struct sh_clone *)NULL;
	  sh_vpid = 0;
	  sh_done_fd = -1;
	  sh_ready_fd = -1;
	  sh_clone_exit_signal = 0;
	  sh_root = this;
	  sh_vpids = (struct sh_vpid_slot *)NULL;
	  sh_nvpids = sh_vpids_cap = 0;
	  sh_vpid_lock = 0;
	  sh_vpid_base = 1;
	  sh_vpid_next = 0;
	  sh_vpid_init_done = 0;
	  subshell_environment &= ~(SUBSHELL_COMSUB|SUBSHELL_PROCSUB|SUBSHELL_RESETTRAP);
	  /* the clone thread physically blocks real signals; this forked
	     child is an ordinary shell process with the top-level mask */
	  pthread_sigmask (SIG_SETMASK, &top_level_mask, (sigset_t *)NULL);
	}

      subshell_environment |= SUBSHELL_IGNTRAP;

      /* Stage 6: the child continues as this shell, so its process state is
	 the instance's: the umask and rlimits the builtins changed live in
	 members now (DESIGN.md 6, umask/rlimits rows). */
      apply_instance_limits_in_child ();
      reset_child_state_in_child ();

      /* If this ends up being changed to modify or use `command' in the
	 child process, go back and change callers who free `command' in
	 the child process when this returns. */
      mypid = getpid ();
      sh_self_pid = mypid;

      /* Close default_buffered_input if it's > 0.  We don't close it if it's
	 0 because that's the file descriptor used when redirecting input,
	 and it's wrong to close the file in that case. */
      unset_bash_input (0);

      CLRINTERRUPT;	/* XXX - children have their own interrupt state */

      /* Restore top-level signal mask, including unblocking SIGTERM */
      restore_sigmask ();
  
      if (pipeline_pgrp == 0)
	pipeline_pgrp = shell_pgrp;


      /* Don't set last_asynchronous_pid in the child */

#if defined (RECYCLES_PIDS)
      if (last_asynchronous_pid == mypid)
	/* Avoid pid aliasing.  1 seems like a safe, unusual pid value. */
	last_asynchronous_pid = 1;
#endif
    }
  else
    {
      /* In the parent.  Remember the pid of the child just created
	 as the proper pgrp if this is the first child. */

      if (pipeline_pgrp == 0)
	pipeline_pgrp = shell_pgrp;

      /* Place all processes into the jobs array. */
      child = add_process (command, pid);

      /* Track the child by pid and pidfd for per-instance waiting. */
      if (flags & FORK_CLONE)
	{
	  sh_child_track_clone (pid, this->sh_new_clone->done_fd, this->sh_new_clone);
	  this->sh_new_clone = (struct sh_clone *)NULL;
	}
      else
	sh_child_track (pid, pidfd);
      pidfd = -1;

      /* Set up the flags based on what the caller provides. */
      if (flags & FORK_PROCSUB)
        child->flags |= PROC_PROCSUB;
      if (flags & FORK_COMSUB)
	child->flags |= PROC_COMSUB;

      if (async_p)
	last_asynchronous_pid = pid;
#if defined (RECYCLES_PIDS)
      else if (last_asynchronous_pid == pid)
	/* Avoid pid aliasing.  1 seems like a safe, unusual pid value. */
	last_asynchronous_pid = 1;
#endif

      /* Delete the saved status for any job containing this PID in case it's
	 been reused. */
      delete_old_job (pid);

      /* Perform the check for pid reuse unconditionally.  Some systems reuse
	 PIDs before giving a process CHILD_MAX/_SC_CHILD_MAX unique ones. */
      bgp_delete (pid);		/* new process, discard any saved status */

      last_made_pid = pid;

      /* keep stats */
      js.c_totforked++;
      js.c_living++;

      /* Unblock SIGTERM, SIGINT, and SIGCHLD unless creating a pipeline, in
	 which case SIGCHLD remains blocked until all commands in the pipeline
	 have been created (execute_cmd.c:execute_pipeline()). */
      sh_sigprocmask (SIG_SETMASK, &oset, (sigset_t *)NULL);
    }

  return (pid);
}

/* Given an index into the jobs array JOB, return the PROCESS struct of the last
   process in that job's pipeline.  This is the one whose exit status
   counts.  Must be called with SIGCHLD blocked or queued. */
       PROCESS *
Bash::find_last_proc (int job, int block)
{
   PROCESS *p;
  sigset_t set, oset;

  if (block)
    BLOCK_CHILD (set, oset);

  p = jobs[job]->pipe;
  while (p && p->next != jobs[job]->pipe)
    p = p->next;

  if (block)
    UNBLOCK_CHILD (oset);

  return (p);
}

       pid_t
Bash::find_last_pid (int job, int block)
{
  PROCESS *p;

  p = find_last_proc (job, block);
  /* Possible race condition here. */
  return p->pid;
}     

/* Wait for a particular child of the shell to finish executing.
   This low-level function prints an error message if PID is not
   a child of this shell.  It returns -1 if it fails, or whatever
   wait_for returns otherwise.  If the child is not found in the
   jobs table, it returns 127.  If FLAGS doesn't include JWAIT_PERROR,
   we suppress the error message if PID isn't found. */

int
Bash::wait_for_single_pid (pid_t pid, int flags)
{
   PROCESS *child;
  sigset_t set, oset;
  int r, job, alive;

  BLOCK_CHILD (set, oset);
  child = find_pipeline (pid, 0, (int *)NULL);
  UNBLOCK_CHILD (oset);

  if (child == 0)
    {
      r = bgp_search (pid);
      if (r >= 0)
	{
	  if (posixly_correct)
	    bgp_delete (pid);
	  return r;
	}
    }

  if (child == 0)
    {
no_child:
      if (flags & JWAIT_PERROR)
	internal_error (_("wait: pid %ld is not a child of this shell"), (long)pid);
      return (257);
    }

  alive = 0;
  do
    {
      r = wait_for (pid, 0);
      if (r == -1 && errno == ECHILD)
	goto no_child;
      if ((flags & JWAIT_FORCE) == 0)
	break;

      BLOCK_CHILD (set, oset);
      alive = PALIVE (child);
      UNBLOCK_CHILD (oset);
    }
  while (alive);

  /* POSIX.2: if we just waited for a job, we can remove it from the jobs
     table. */
  BLOCK_CHILD (set, oset);
  job = find_job (pid, 0, NULL);
  if (job != NO_JOB && jobs[job] && DEADJOB (job))
    jobs[job]->flags |= J_NOTIFIED;
  UNBLOCK_CHILD (oset);

  /* If running in posix mode, remove the job from the jobs table immediately */
  if (posixly_correct)
    {
      cleanup_dead_jobs ();		/* calls procsub_prune */
      bgp_delete (pid);
    }

  /* Check for a trapped signal interrupting the wait builtin and jump out */
  CHECK_WAIT_INTR;

  return r;
}

/* Wait for all of the background processes started by this shell to finish. */
int
Bash::wait_for_background_pids (struct procstat *ps)
{
   int i, r;
  int any_stopped, check_async, njobs;
  sigset_t set, oset;
  pid_t pid;

  for (njobs = any_stopped = 0, check_async = 1;;)
    {
      BLOCK_CHILD (set, oset);

      /* find first running job; if none running in foreground, break */
      /* XXX could use js.j_firstj and js.j_lastj here */
      for (i = 0; i < js.j_jobslots; i++)
	{
	  if (i < js.j_firstj && jobs[i])
	    INTERNAL_DEBUG (("wait_for_background_pids: job %d non-null before js.j_firstj (%d)", i, js.j_firstj));
	  if (i > js.j_lastj && jobs[i])
	    INTERNAL_DEBUG (("wait_for_background_pids: job %d non-null after js.j_lastj (%d)", i, js.j_lastj));

	  if (jobs[i] && STOPPED (i))
	    {
	      builtin_warning ("job %d[%d] stopped", i+1, find_last_pid (i, 0));
	      any_stopped = 1;
	    }

	  if (jobs[i] && RUNNING (i) && IS_FOREGROUND (i) == 0)
	    break;
	}
      if (i == js.j_jobslots)
	{
	  UNBLOCK_CHILD (oset);
	  break;
	}

      /* now wait for the last pid in that job. */
      pid = find_last_pid (i, 0);
      UNBLOCK_CHILD (oset);
      QUIT;
      errno = 0;		/* XXX */
      r = wait_for_single_pid (pid, JWAIT_PERROR);
      if (ps)
	{
	  ps->pid = pid;
	  ps->status = (r < 0 || r > 256) ? 127 : r;
	}
      if ((r < 0 || r > 256) && errno == ECHILD)
	{
	  /* If we're mistaken about job state, compensate. */
	  check_async = 0;
	  mark_all_jobs_as_dead ();
	}
      njobs++;
    }

#if defined (PROCESS_SUBSTITUTION)
#  if defined (WAIT_WAITS_FOR_ALL_PROCSUBS)
  procsub_waitall ();
#  else
  if (last_procsub_child && last_procsub_child->pid != NO_PID && last_procsub_child->pid == last_asynchronous_pid)
    procsub_waitpid (last_procsub_child->pid);
#  endif
  delete_procsubs ();	/* closes fds or unlinks fifos */
#endif

  /* POSIX.2 says the shell can discard the statuses of all completed jobs if
     `wait' is called with no arguments. */
  mark_dead_jobs_as_notified (1);
  cleanup_dead_jobs ();		/* calls procsub_prune */
  bgp_clear ();

  return njobs;
}

/* Make OLD_SIGINT_HANDLER the SIGINT signal handler. */
                                                                     
                                                               

/* The current SIGINT handler as set by restore_sigint_handler. Only valid
   immediately after restore_sigint_handler, used for continuations. */
                                                                  

                                
                               

                      

/* Clean up state after longjmp to wait_intr_buf */
void
Bash::wait_sigint_cleanup (void)
{
  queue_sigchld = 0;
  waiting_for_child = 0;
  restore_sigint_handler ();
}

       void
Bash::restore_sigint_handler (void)
{
  cur_sigint_handler = old_sigint_handler;
  if (old_sigint_handler != INVALID_SIGNAL_HANDLER)
    {
      set_signal_handler (SIGINT, old_sigint_handler);
      old_sigint_handler = INVALID_SIGNAL_HANDLER;
      waiting_for_child = 0;
    }
}

/* Handle SIGINT while we are waiting for children in a script to exit.
   The `wait' builtin should be interruptible, but all others should be
   effectively ignored (i.e. not cause the shell to exit). */
       sighandler
Bash::wait_sigint_handler (int sig)
{
  SigHandler *sigint_handler;

  if (this_shell_builtin && this_shell_builtin == &Bash::wait_builtin)
    {
      set_exit_status (128+SIGINT);
      restore_sigint_handler ();
      /* If we got a SIGINT while in `wait', and SIGINT is trapped, do
	 what POSIX.2 says (see builtins/wait.def for more info). */
      if (signal_is_trapped (SIGINT) &&
	  ((sigint_handler = trap_to_sighandler (SIGINT)) == bash_tramp_trap))
	{
	  trap_handler (SIGINT);	/* set pending_traps[SIGINT] */
	  wait_signal_received = SIGINT;
	  if (wait_intr_flag)
	    sh_longjmp (wait_intr_buf, 1);
	  else
	    /* Let CHECK_WAIT_INTR handle it in wait_for/waitchld */
	    SIGRETURN (0);
	}
      else /* wait_builtin but signal not trapped, treat as interrupt */
	sh_raise (SIGINT);
    }

  /* XXX - should this be interrupt_state?  If it is, the shell will act
     as if it got the SIGINT interrupt. */
  if (waiting_for_child)
    wait_sigint_received = 1;
  else
    {
      set_exit_status (128+SIGINT);
      restore_sigint_handler ();
      if (cur_sigint_handler == INVALID_SIGNAL_HANDLER)
	set_sigint_handler ();		/* XXX - only do this in one place */
      sh_raise (SIGINT);
    }

  /* Otherwise effectively ignore the SIGINT and allow the running job to
     be killed. */
  SIGRETURN (0);
}

       int
Bash::process_exit_signal (WAIT status)
{
  return (WIFSIGNALED (status) ? WTERMSIG (status) : 0);
}

int
Bash::process_exit_status (WAIT status)
{
  if (WIFSIGNALED (status))
    return (128 + WTERMSIG (status));
  else if (WIFSTOPPED (status) == 0)
    return (WEXITSTATUS (status));
  else
    return (EXECUTION_SUCCESS);
}

       WAIT
Bash::job_signal_status (int job)
{
   PROCESS *p;
  WAIT s;

  p = jobs[job]->pipe;
  do
    {
      s = p->status;
      if (WIFSIGNALED(s) || WIFSTOPPED(s))
	break;
      p = p->next;
    }
  while (p != jobs[job]->pipe);

  return s;
}
  
/* Return the exit status of the last process in the pipeline for job JOB.
   This is the exit status of the entire job. */
       WAIT
Bash::raw_job_exit_status (int job)
{
   PROCESS *p;
  int fail;
  WAIT ret;

  if (jobs[job]->flags & J_PIPEFAIL)
    {
      fail = 0;
      p = jobs[job]->pipe;
      do
	{
	  if (WSTATUS (p->status) != EXECUTION_SUCCESS)
	    fail = WSTATUS (p->status);
	  p = p->next;
	}
      while (p != jobs[job]->pipe);
      WSTATUS (ret) = fail;
      return ret;
    }

  for (p = jobs[job]->pipe; p->next != jobs[job]->pipe; p = p->next)
    ;
  return (p->status);
}

/* Return the exit status of job JOB.  This is the exit status of the last
   (rightmost) process in the job's pipeline, modified if the job was killed
   by a signal or stopped. */
int
Bash::job_exit_status (int job)
{
  return (process_exit_status (raw_job_exit_status (job)));
}

int
Bash::job_exit_signal (int job)
{
  return (process_exit_signal (raw_job_exit_status (job)));
}

       int
Bash::job_killed_by_signal (int job)
{
  int termsig;

  termsig = job_exit_signal (job);
#if !defined (DONT_REPORT_SIGPIPE)
  return (termsig && termsig != SIGINT);
#else
  return (termsig && termsig != SIGINT && termsig != SIGPIPE);
#endif
}

#define FIND_CHILD(pid, child) \
  do \
    { \
      child = find_pipeline (pid, 0, (int *)NULL); \
      if (child == 0) \
	{ \
	  UNBLOCK_CHILD (oset); \
	  internal_error (_("wait_for: No record of process %ld"), (long)pid); \
	  restore_sigint_handler (); \
	  return (termination_state = 127); \
	} \
    } \
  while (0)

/* Wait for pid (one of our children) to terminate, then
   return the termination state.  Returns 127 if PID is not found in
   the jobs table.  Returns -1 if waitchld() returns -1, indicating
   that there are no unwaited-for child processes. */
int
Bash::wait_for (pid_t pid, int flags)
{
  int job, termination_state, r;
  WAIT s;
   PROCESS *child;
  sigset_t set, oset;

  /* In the case that this code is interrupted, and we longjmp () out of it,
     we are relying on the code in throw_to_top_level () to restore the
     top-level signal mask. */
  child = 0;
  BLOCK_CHILD (set, oset);

  /* Ignore interrupts while waiting for a job to finish.  We don't want
     the shell to exit if an interrupt is received, only if one of the jobs
     run is killed via SIGINT.  Every job runs in the shell's process group,
     so the shell sees any signals the job gets. */

  /* This is possibly a race condition -- should it go in stop_pipeline? */
  wait_sigint_received = child_caught_sigint = 0;
  {
    SigHandler *temp_sigint_handler;

    temp_sigint_handler = old_sigint_handler;
    old_sigint_handler = set_signal_handler (SIGINT, bash_tramp_wait_sigint);
    if (old_sigint_handler == bash_tramp_wait_sigint)
      {
	internal_debug ("wait_for: recursively setting old_sigint_handler to wait_sigint_handler: running_trap = %d", running_trap);
	old_sigint_handler = temp_sigint_handler;
      }
    waiting_for_child = 0;
    if (old_sigint_handler == SIG_IGN)
      set_signal_handler (SIGINT, old_sigint_handler);
  }

  termination_state = last_command_exit_value;

  if (interactive)
    QUIT;
  /* Check for terminating signals and exit the shell if we receive one */
  CHECK_TERMSIG;

  /* Check for a trapped signal interrupting the wait builtin and jump out */
  CHECK_WAIT_INTR;

  /* If we say wait_for (), then we have a record of this child somewhere.
     If it and none of its peers are running, don't call waitchld(). */

  job = NO_JOB;
  do
    {
      if (pid != ANY_PID)
	FIND_CHILD (pid, child);

      /* If this child is part of a job, then we are really waiting for the
	 job to finish.  Otherwise, we are waiting for the child to finish.
	 We check for JDEAD in case the job state has been set by waitchld
	 after receipt of a SIGCHLD. */
      if (job == NO_JOB && pid != ANY_PID)	/* XXX -- && pid != ANY_PID ? */
	job = find_job (pid, 0, NULL);

      /* waitchld() takes care of setting the state of the job.  If the job
	 has already exited before this is called, sigchld_handler will have
	 called waitchld and the state will be set to JDEAD. */

      if (pid == ANY_PID || PRUNNING(child) || (job != NO_JOB && RUNNING (job)))
	{
	  int old_waiting;

	  queue_sigchld = 1;
	  old_waiting = waiting_for_child;
	  waiting_for_child = 1;
	  /* XXX - probably not strictly necessary but we want to catch
	     everything that happened before we switch the behavior of
	     trap_handler to longjmp on a trapped signal (waiting_for_child) */
	  CHECK_WAIT_INTR;
	  r = waitchld (pid, 1);	/* XXX */
	  waiting_for_child = old_waiting;
#if 0
itrace("wait_for: blocking wait for %d returns %d child = %p", (int)pid, r, child);
#endif
	  queue_sigchld = 0;
	  if (r == -1 && errno == ECHILD && this_shell_builtin == &Bash::wait_builtin)
	    {
	      termination_state = -1;
	      /* XXX - restore sigint handler here */
	      restore_sigint_handler ();
	      goto wait_for_return;
	    }

	  /* If child is marked as running, but waitpid() returns -1/ECHILD,
	     there is something wrong.  Somewhere, wait should have returned
	     that child's pid.  Mark the child as not running and the job,
	     if it exists, as JDEAD. */
	  if (r == -1 && errno == ECHILD)
	    {
	      if (child)
		{
		  child->running = PS_DONE;
		  WSTATUS (child->status) = 0;	/* XXX -- can't find true status */
		}
	      js.c_living = 0;		/* no living child processes */
	      if (job != NO_JOB)
		{
		  jobs[job]->state = JDEAD;
		  js.c_reaped++;
		  js.j_ndead++;
		}
	      if (pid == ANY_PID)
		{
		  termination_state = -1;
		  break;
		}
	    }
	}

      /* If the shell is interactive, see if the foreground process has
	 died due to SIGINT and jump out of the wait loop if it has.
	 waitchld has already restored the old SIGINT signal handler. */
      if (interactive)
	QUIT;
      /* Check for terminating signals and exit the shell if we receive one */
      CHECK_TERMSIG;

      /* Check for a trapped signal interrupting the wait builtin and jump out */
      CHECK_WAIT_INTR;

      if (pid == ANY_PID)
	{
	  /* XXX - could set child but we don't have a handle on what waitchld
	    reaps.  Leave termination_state alone. */
	  restore_sigint_handler ();
	  goto wait_for_return;
	}
    }
  while (PRUNNING (child) || (job != NO_JOB && RUNNING (job)));

  /* Restore the original SIGINT signal handler before we return. */
  restore_sigint_handler ();

  /* The exit state of the command is either the termination state of the
     child, or the termination state of the job.  If a job, the status
     of the last child in the pipeline is the significant one.  If the command
     or job was terminated by a signal, note that value also. */
  termination_state = (job != NO_JOB) ? job_exit_status (job)
				      : (child ? process_exit_status (child->status) : EXECUTION_SUCCESS);
  last_command_exit_signal = (job != NO_JOB) ? job_exit_signal (job)
					     : (child ? process_exit_signal (child->status) : 0);

  /* XXX */
  if ((job != NO_JOB && JOBSTATE (job) == JSTOPPED) || (child && WIFSTOPPED (child->status)))
    termination_state = 128 + WSTOPSIG (child->status);

  if (job != NO_JOB)
    {
      if ((subshell_environment & (SUBSHELL_COMSUB|SUBSHELL_PIPE)) && wait_sigint_received)
	{
	  /* If waiting for a job in a subshell started to do command
	     substitution or to run a pipeline element that consists of
	     something like a while loop or a for loop, simulate getting
	     and being killed by the SIGINT to pass the status back to our
	     parent. */
	  if (child_caught_sigint == 0 && signal_is_trapped (SIGINT) == 0)
	    {
	      UNBLOCK_CHILD (oset);
	      old_sigint_handler = set_signal_handler (SIGINT, SIG_DFL);
	      if (old_sigint_handler == SIG_IGN)
		restore_sigint_handler ();
	      else
		sh_raise (SIGINT);
	    }
	}

      /* Moved here from set_job_status_and_cleanup, which is in the SIGCHLD
	 signal handler path */
      if (DEADJOB (job) && IS_FOREGROUND (job) /*&& subshell_environment == 0*/)
	setjstatus (job);

      /* If this job is dead, notify the user of the status.  If the shell
	 is interactive, this will display a message on the terminal.  If
	 the shell is not interactive, make sure we turn on the notify bit
	 so we don't get an unwanted message about the job's termination,
	 and so delete_job really clears the slot in the jobs table. */
      if (posixly_correct == 0 || interactive_shell == 0 || interactive == 0)
	notify_and_cleanup (job);
    }

wait_for_return:

  UNBLOCK_CHILD (oset);

  return (termination_state);
}

/* Wait for the last process in the pipeline for JOB.  Returns whatever
   wait_for returns: the last process's termination state or -1 if there
   are no unwaited-for child processes or an error occurs.  If FLAGS
   includes JWAIT_FORCE, we wait for the job to terminate, no just change
   state */
int
Bash::wait_for_job (int job, int flags, struct procstat *ps)
{
  pid_t pid;
  int r, state;
  sigset_t set, oset;

  BLOCK_CHILD(set, oset);
  state = JOBSTATE (job);
  if (state == JSTOPPED)
    internal_warning (_("wait_for_job: job %d is stopped"), job+1);

  pid = find_last_pid (job, 0);
  UNBLOCK_CHILD(oset);

  do
    {
      r = wait_for (pid, 0);
      if (r == -1 && errno == ECHILD)
	mark_all_jobs_as_dead ();

      CHECK_WAIT_INTR;

      if ((flags & JWAIT_FORCE) == 0)
	break;

      BLOCK_CHILD (set, oset);
      state = (job != NO_JOB && jobs[job]) ? JOBSTATE (job) : JDEAD;
      UNBLOCK_CHILD (oset);
    }
  while (state != JDEAD);

  /* POSIX.2: we can remove the job from the jobs table if we just waited
     for it. */
  BLOCK_CHILD (set, oset);
  if (job != NO_JOB && jobs[job] && DEADJOB (job))
    jobs[job]->flags |= J_NOTIFIED;
  UNBLOCK_CHILD (oset);

  if (ps)
    {
      ps->pid = pid;
      ps->status = (r < 0) ? 127 : r;
    }
  return r;
}

/* Wait for any background job started by this shell to finish, including
   process substitutions.
   Very similar to wait_for_background_pids().  Returns the exit status of
   the next exiting job, -1 if there are no background jobs. If we are in
   posix mode, we can take a pid from bgpids since we will delete it.

   The caller is responsible for translating -1 into the right return value.
   PS, if non-null, gets the pid and status of the job's process leader. */
int
Bash::wait_for_any_job (int flags, struct procstat *ps)
{
  pid_t pid;
  int i, r;
  sigset_t set, oset;
  struct pidstat *t;
  PROCESS *p, *child;

  /* Allow funsubs to run this, but don't remove jobs from the jobs table. */
  if (jobs_list_frozen > 0)
    return -1;

  /* First see if there are any unnotified dead jobs that we can report on */
  BLOCK_CHILD (set, oset);
  for (i = 0; i < js.j_jobslots; i++)
    {
      if ((flags & JWAIT_WAITING) && jobs[i] && IS_WAITING (i) == 0)
	continue;		/* if we don't want it, skip it */
      if (jobs[i] && DEADJOB (i) && IS_NOTIFIED (i) == 0 && IS_FOREGROUND (i) == 0)
	{
return_job:
	  r = job_exit_status (i);
	  pid = find_last_pid (i, 0);
	  if (ps)
	    {
	      ps->pid = pid;
	      ps->status = r;
	    }
	  if (jobs_list_frozen == 0)		/* must be running a funsub to get here */
	    {
	      notify_of_job_status (i);		/* XXX */

	      /* kre@munnari.oz.au 01/30/2024 */
	      delete_job (i, posixly_correct ? DEL_NOBGPID : 0);
	    }
	  else /* if (jobs_list_frozen < 0) */	/* status changes only */
	    jobs[i]->flags |= J_NOTIFIED;	/* clean up later */
#if defined (COPROCESS_SUPPORT)
	  coproc_reap ();
#endif
	  UNBLOCK_CHILD (oset);
	  return r;
	}
    }

#if defined (PROCESS_SUBSTITUTION)
  /* We don't have any dead jobs, but let's see if we have a dead procsub. */
  for (p = procsubs.head; p; p = p->next)
    {
      /* If we're waiting for specific pids, skip over ones we're not interested in. */
      if ((flags & JWAIT_WAITING) && (p->flags & PROC_WAITING) == 0)
	continue;
#if defined (WAIT_N_WAITS_FOR_LAST_PROCSUB)
      /* If we want to restrict wait -n without pid arguments to only wait
	 for last_procsub_child->pid, uncomment this. */
      if ((flags & JWAIT_WAITING) == 0 && p != last_procsub_child)
	continue;
#endif
      if (p->running == PS_DONE)
	{
return_procsub:
	  if (p == last_procsub_child)
	    last_procsub_child = (PROCESS *)NULL;
	  r = process_exit_status (p->status);
	  pid = p->pid;
	  if (ps)
	    {
	      ps->pid = pid;
	      ps->status = r;
	    }
	  child = procsub_delete (pid, 0);		/* XXX - procsub_reap? */
	  if (child == last_procsub_child)
	    last_procsub_child = NULL;
	  procsub_free (child);
	  if (posixly_correct)
	    bgp_delete (pid);
	  UNBLOCK_CHILD (oset);
	  return r;
	}
    }
#endif

  /* There aren't any dead jobs in the jobs table, but let's see if there's
     one in bgpids. We can do this in posix mode because we'll remove any
     one we find from the table, preserving existing semantics. */
  if (posixly_correct && (flags & JWAIT_WAITING) == 0 && (t = bgp_findone ()))
    {
      pid = t->pid;
      r = t->status;
      if (ps)
	{
	  ps->pid = pid;
	  ps->status = r;
	}
      bgp_delete (pid);
      UNBLOCK_CHILD (oset);
      return r;
    }

  UNBLOCK_CHILD (oset);

  /* At this point, we have no dead jobs in the jobs table.  Wait until we
     get one, even if it takes multiple pids exiting. */
  for (;;)
    {
      /* Make sure there is a background job to wait for */
      BLOCK_CHILD (set, oset);
      for (i = 0; i < js.j_jobslots; i++)
	{
	  if (jobs[i] && RUNNING (i) && IS_FOREGROUND (i) == 0)
	    break;
	  /* It's possible for there to be a dead job that was reaped when
	     SIGCHLD was unblocked before this loop started. */
	  else if ((flags & JWAIT_WAITING) && jobs[i] && IS_WAITING (i) == 0)
	    continue;
	  else if (jobs[i] && DEADJOB (i) && IS_NOTIFIED (i) == 0 && IS_FOREGROUND (i) == 0)
	    goto return_job;
	}

      p = NULL;
#if defined (PROCESS_SUBSTITUTION)
      /* Do we have any procsubs that are still candidates? */
      for (p = procsubs.head; p; p = p->next)
	{
	  if ((flags & JWAIT_WAITING) && (p->flags & PROC_WAITING) == 0)
	    continue;
#if 0
	  /* If we want to restrict wait -n without pid arguments to only wait
	     for last_procsub_child->pid, uncomment this. */
	  if ((flags & JWAIT_WAITING) == 0 && p != last_procsub_child && p->running == PS_DONE)
	    continue;
#endif
	  else if (p->running == PS_DONE)
	    goto return_procsub;
	  else if (p->running == PS_RUNNING)		/* still got one */
	    break;
	}
#endif

      if (i == js.j_jobslots && p == NULL)
	{
	  UNBLOCK_CHILD (oset);
	  return -1;
	}

      UNBLOCK_CHILD (oset);

      QUIT;
      CHECK_TERMSIG;
      CHECK_WAIT_INTR;

      errno = 0;
      r = wait_for (ANY_PID, 0);	/* special sentinel value for wait_for */
      if (r == -1 && errno == ECHILD)
	mark_all_jobs_as_dead ();
	
      /* Now we see if we have any dead jobs and return the first one */
      BLOCK_CHILD (set, oset);
      for (i = 0; i < js.j_jobslots; i++)
	{
	  if ((flags & JWAIT_WAITING) && jobs[i] && IS_WAITING (i) == 0)
	    continue;		/* if we don't want it, skip it */
	  if (jobs[i] && DEADJOB (i))
	    goto return_job;
	}
#if defined (PROCESS_SUBSTITUTION)
      for (p = procsubs.head; p; p = p->next)
	{
	  if ((flags & JWAIT_WAITING) && (p->flags & PROC_WAITING) == 0)
	    continue;
	  else if (p->running == PS_DONE)
	    goto return_procsub;
	}
#endif
      UNBLOCK_CHILD (oset);
    }

  return -1;
}

/* Print info about dead jobs, and then delete them from the list
   of known jobs.  This does not actually delete jobs when the
   shell is not interactive, because the dead jobs are not marked
   as notified.
   If JOB is >= 0, only print info about that job and then clean it up. */
void
Bash::notify_and_cleanup (int job)
{
  if (jobs_list_frozen > 0)
    return;

  sh_reap_ready ();
  maybe_print_job_notifications (job);

  if (jobs_list_frozen < 0)
    return;		/* status changes only */

  cleanup_dead_jobs ();
}

/* Make dead jobs disappear from the jobs array without notification.
   This is used when the shell is not interactive. */
void
Bash::reap_dead_jobs (void)
{
  mark_dead_jobs_as_notified (0);
  cleanup_dead_jobs ();
}

/* Return the next closest (chronologically) job to JOB which is in
   STATE.  STATE can be JSTOPPED, JRUNNING.  NO_JOB is returned if
   there is no next recent job. */
       int
Bash::most_recent_job_in_state (int job, JOB_STATE state)
{
   int i, result;
  sigset_t set, oset;

  BLOCK_CHILD (set, oset);

  for (result = NO_JOB, i = job - 1; i >= 0; i--)
    {
      if (jobs[i] && (JOBSTATE (i) == state))
	{
	  result = i;
	  break;
	}
    }

  UNBLOCK_CHILD (oset);

  return (result);
}

/* Return the newest *stopped* job older than JOB, or NO_JOB if not
   found. */
       int
Bash::job_last_stopped (int job)
{
  return (most_recent_job_in_state (job, JSTOPPED));
}

/* Return the newest *running* job older than JOB, or NO_JOB if not
   found. */
       int
Bash::job_last_running (int job)
{
  return (most_recent_job_in_state (job, JRUNNING));
}

/* Make JOB be the current job, and make previous be useful.  Must be
   called with SIGCHLD blocked. */
       void
Bash::set_current_job (int job)
{
  int candidate;

  if (js.j_current != job)
    {
      js.j_previous = js.j_current;
      js.j_current = job;
    }

  /* First choice for previous job is the old current job. */
  if (js.j_previous != js.j_current &&
      js.j_previous != NO_JOB &&
      jobs[js.j_previous] &&
      STOPPED (js.j_previous))
    return;

  /* Second choice:  Newest stopped job that is older than
     the current job. */
  candidate = NO_JOB;
  if (STOPPED (js.j_current))
    {
      candidate = job_last_stopped (js.j_current);

      if (candidate != NO_JOB)
	{
	  js.j_previous = candidate;
	  return;
	}
    }

  /* If we get here, there is either only one stopped job, in which case it is
     the current job and the previous job should be set to the newest running
     job, or there are only running jobs and the previous job should be set to
     the newest running job older than the current job.  We decide on which
     alternative to use based on whether or not JOBSTATE(js.j_current) is
     JSTOPPED. */

  candidate = RUNNING (js.j_current) ? job_last_running (js.j_current)
				    : job_last_running (js.j_jobslots);

  if (candidate != NO_JOB)
    {
      js.j_previous = candidate;
      return;
    }

  /* There is only a single job, and it is both `+' and `-'. */
  js.j_previous = js.j_current;
}

/* Make current_job be something useful, if it isn't already. */

/* Here's the deal:  The newest non-running job should be `+', and the
   next-newest non-running job should be `-'.  If there is only a single
   stopped job, the js.j_previous is the newest non-running job.  If there
   are only running jobs, the newest running job is `+' and the
   next-newest running job is `-'.  Must be called with SIGCHLD blocked. */

       void
Bash::reset_current (void)
{
  int candidate;

  if (js.j_jobslots && js.j_current != NO_JOB && jobs[js.j_current] && STOPPED (js.j_current))
    candidate = js.j_current;
  else
    {
      candidate = NO_JOB;

      /* First choice: the previous job. */
      if (js.j_previous != NO_JOB && jobs[js.j_previous] && STOPPED (js.j_previous))
	candidate = js.j_previous;

      /* Second choice: the most recently stopped job. */
      if (candidate == NO_JOB)
	candidate = job_last_stopped (js.j_jobslots);

      /* Third choice: the newest running job. */
      if (candidate == NO_JOB)
	candidate = job_last_running (js.j_jobslots);
    }

  /* If we found a job to use, then use it.  Otherwise, there
     are no jobs period. */
  if (candidate != NO_JOB)
    set_current_job (candidate);
  else
    js.j_current = js.j_previous = NO_JOB;
}

/* Set up the job structures so we know the job and its processes are
   all running. */
       void
Bash::set_job_running (int job)
{
   PROCESS *p;

  /* Each member of the pipeline is now running. */
  p = jobs[job]->pipe;

  do
    {
      if (WIFSTOPPED (p->status))
	p->running = PS_RUNNING;	/* XXX - could be PS_STOPPED */
      p = p->next;
    }
  while (p != jobs[job]->pipe);

  /* This means that the job is running. */
  JOBSTATE (job) = JRUNNING;
}

/* Give PID SIGNAL.  This determines what job the pid belongs to (if any).
   If PID does belong to a job, and the job is stopped, then CONTinue the
   job after giving it SIGNAL.  Returns -1 on failure.  If GROUP is non-null,
   then kill the process group associated with PID. */
int
Bash::kill_pid (pid_t pid, int sig, int group)
{
   PROCESS *p;
  int job, result, negative;
  sigset_t set, oset;

  if (pid < -1)
    {
      pid = -pid;
      group = negative = 1;
    }
  else
    negative = 0;

  result = EXECUTION_SUCCESS;
  if (group)
    {
      BLOCK_CHILD (set, oset);
      p = find_pipeline (pid, 0, &job);

      if (job != NO_JOB)
	{
	  jobs[job]->flags &= ~J_NOTIFIED;

	  /* Kill process in backquotes or one started without job control? */

	  /* If we're passed a pid < -1, just call killpg and see what happens  */
	  if (negative && jobs[job]->pgrp == shell_pgrp)
	    result = sh_killpg (pid, sig);
	  /* If we're killing using job control notification, for example,
	     without job control active, we have to do things ourselves. */
	  else if (jobs[job]->pgrp == shell_pgrp)
	    {
	      p = jobs[job]->pipe;
	      do
		{
		  if (PALIVE (p) == 0)
		    continue;		/* avoid pid recycling problem */
		  sh_kill (p->pid, sig);
		  if (PEXITED (p) && (sig == SIGTERM || sig == SIGHUP))
		    sh_kill (p->pid, SIGCONT);
		  p = p->next;
		}
	      while  (p != jobs[job]->pipe);
	    }
	  else
	    {
	      result = sh_killpg (jobs[job]->pgrp, sig);
	      if (p && STOPPED (job) && (sig == SIGTERM || sig == SIGHUP))
		sh_killpg (jobs[job]->pgrp, SIGCONT);
	      /* If we're continuing a stopped job via kill rather than bg or
		 fg, emulate the `bg' behavior. */
	      if (p && STOPPED (job) && (sig == SIGCONT))
		{
		  set_job_running (job);
		  jobs[job]->flags &= ~J_FOREGROUND;
		  jobs[job]->flags |= J_NOTIFIED;
		}
	    }
	}
      else
	result = sh_killpg (pid, sig);

      UNBLOCK_CHILD (oset);
    }
  else if (pid == sh_self_pid)
    {
      /* stage 6: signalling this instance's own shell is virtual */
      sh_raise (sig);
      result = EXECUTION_SUCCESS;
    }
  else
    result = sh_kill (pid, sig);

  return (result);
}

/* sigchld_handler () flushes at least one of the children that we are
   waiting for.  It gets run when we have gotten a SIGCHLD signal. */
       sighandler
Bash::sigchld_handler (int sig)
{
  int n, oerrno;

  oerrno = errno;
  REINSTALL_SIGCHLD_HANDLER;
  sigchld++;
  n = 0;
  if (queue_sigchld == 0)
    n = waitchld (-1, 0);
  errno = oerrno;
  SIGRETURN (n);
}

/* A forked child continues as this shell: it starts with no children of
   its own, a fresh eventfd and epoll set (the parent's are shared file
   descriptions and must not be used) and zero child CPU accounting. */
void
Bash::reset_child_state_in_child (void)
{
  int i;

  for (i = 0; i < sh_nchildren; i++)
    {
      if (sh_children[i].pidfd >= 0)
	close (sh_children[i].pidfd);
      if (sh_children[i].done_fd >= 0)
	close (sh_children[i].done_fd);
    }
  free (sh_children);
  sh_children = (struct sh_child_entry *)NULL;
  sh_nchildren = sh_children_cap = 0;
  if (sh_child_epoll >= 0)
    close (sh_child_epoll);
  if (sh_event_fd >= 0)
    close (sh_event_fd);
  sh_child_epoll = epoll_create1 (EPOLL_CLOEXEC);
  sh_event_fd = eventfd (0, EFD_CLOEXEC | EFD_NONBLOCK);
  sh_child_utime.tv_sec = sh_child_utime.tv_usec = 0;
  sh_child_stime.tv_sec = sh_child_stime.tv_usec = 0;
  {
    int k;
    for (k = 0; k < NSIG; k++)
      sh_sig_pending[k] = 0;
  }
}

/* stage 6 (DESIGN.md 6, children/pidfd/epoll row): the instance's child
   list.  Every child is made by make_child, which records its pid and the
   pidfd (CLONE_PIDFD from spawn, pidfd_open(2) for a forked child) here and
   adds the pidfd to the instance epoll set. */
void
Bash::sh_child_track (pid_t pid, int pidfd)
{
  struct epoll_event ev;

  if (pid <= 0)
    {
      if (pidfd >= 0)
	close (pidfd);
      return;
    }
  if (sh_nchildren >= sh_children_cap)
    {
      int ncap = sh_children_cap ? sh_children_cap * 2 : 16;
      sh_children = (struct sh_child_entry *)realloc ((void *)sh_children,
		      ncap * sizeof (struct sh_child_entry));
      if (sh_children == 0)
	{
	  sh_children_cap = sh_nchildren = 0;
	  if (pidfd >= 0)
	    close (pidfd);
	  return;
	}
      sh_children_cap = ncap;
    }
  sh_children[sh_nchildren].pid = pid;
  sh_children[sh_nchildren].pidfd = pidfd;
  sh_children[sh_nchildren].done_fd = -1;
  sh_children[sh_nchildren].cl = (struct sh_clone *)NULL;
  sh_nchildren++;
  if (pidfd >= 0 && sh_child_epoll >= 0)
    {
      memset (&ev, 0, sizeof ev);
      ev.events = EPOLLIN;
      ev.data.fd = pidfd;
      if (epoll_ctl (sh_child_epoll, EPOLL_CTL_ADD, pidfd, &ev) < 0)
	{
	  close (pidfd);
	  sh_children[sh_nchildren - 1].pidfd = -1;
	}
    }
}

/* stage 7: track a clone child: its completion eventfd wakes the epoll
   set like a pidfd does, and the clone handle holds the thread/status. */
void
Bash::sh_child_track_clone (pid_t pid, int done_fd, struct sh_clone *cl)
{
  struct epoll_event ev;

  if (pid <= 0)
    {
      if (done_fd >= 0)
	close (done_fd);
      return;
    }
  if (sh_nchildren >= sh_children_cap)
    {
      int ncap = sh_children_cap ? sh_children_cap * 2 : 16;
      sh_children = (struct sh_child_entry *)realloc ((void *)sh_children,
		      ncap * sizeof (struct sh_child_entry));
      if (sh_children == 0)
	{
	  sh_children_cap = sh_nchildren = 0;
	  if (done_fd >= 0)
	    close (done_fd);
	  return;
	}
      sh_children_cap = ncap;
    }
  sh_children[sh_nchildren].pid = pid;
  sh_children[sh_nchildren].pidfd = -1;
  sh_children[sh_nchildren].done_fd = done_fd;
  sh_children[sh_nchildren].cl = cl;
  sh_nchildren++;
  if (done_fd >= 0 && sh_child_epoll >= 0)
    {
      memset (&ev, 0, sizeof ev);
      ev.events = EPOLLIN;
      ev.data.fd = done_fd;
      if (epoll_ctl (sh_child_epoll, EPOLL_CTL_ADD, done_fd, &ev) < 0)
	{
	  close (done_fd);
	  sh_children[sh_nchildren - 1].done_fd = -1;
	}
    }
}

int
Bash::sh_child_index (pid_t pid)
{
  int i;

  for (i = 0; i < sh_nchildren; i++)
    if (sh_children[i].pid == pid)
      return i;
  return -1;
}

void
Bash::sh_child_untrack (int idx)
{
  if (idx < 0 || idx >= sh_nchildren)
    return;
  if (sh_children[idx].pidfd >= 0)
    {
      if (sh_child_epoll >= 0)
	epoll_ctl (sh_child_epoll, EPOLL_CTL_DEL, sh_children[idx].pidfd, (struct epoll_event *)NULL);
      close (sh_children[idx].pidfd);
    }
  if (sh_children[idx].done_fd >= 0)
    {
      if (sh_child_epoll >= 0)
	epoll_ctl (sh_child_epoll, EPOLL_CTL_DEL, sh_children[idx].done_fd, (struct epoll_event *)NULL);
      close (sh_children[idx].done_fd);
    }
  sh_children[idx] = sh_children[sh_nchildren - 1];
  sh_nchildren--;
}

/* CPU ticks from a /proc/PID/stat line: fields 14 (utime) and 15 (stime)
   after the comm in parentheses.  Used for a child's CPU when the kernel's
   waitid siginfo_t leaves si_utime/si_stime zero. */
static int
sh_parse_stat_cpu (const char *buf, long *ut, long *st)
{
  const char *p, *q;
  unsigned long v[13];
  int k;

  p = strrchr (buf, ')');
  if (p == 0)
    return -1;
  q = p + 1;
  for (k = 0; k < 13; k++)
    {
      while (*q == ' ')
	q++;
      if (*q == '\0')
	return -1;
      if (k == 0)
	{
	  while (*q && *q != ' ')
	    q++;
	  v[0] = 0;
	}
      else
	{
	  char *e;
	  v[k] = strtoul (q, &e, 10);
	  if (e == q)
	    return -1;
	  q = e;
	}
    }
  *ut = (long)v[11];
  *st = (long)v[12];
  return 0;
}

/* The zombie child PID's CPU ticks from /proc/PID/stat (before reaping). */
static int
sh_read_proc_cpu (int cwdfd, pid_t pid, long *ut, long *st)
{
  char path[64], buf[1024];
  ssize_t n;
  int fd;

  snprintf (path, sizeof path, "/proc/%ld/stat", (long)pid);
  fd = openat (cwdfd, path, O_RDONLY | O_CLOEXEC);
  if (fd < 0)
    return -1;
  n = read (fd, buf, sizeof (buf) - 1);
  close (fd);
  if (n <= 0)
    return -1;
  buf[n] = '\0';
  return sh_parse_stat_cpu (buf, ut, st);
}

/* Turn waitid's siginfo_t into the wait status bash's W* macros expect. */
static int
sh_waitid_status (const siginfo_t *si)
{
  int st;

  if (si->si_code == CLD_EXITED)
    st = (si->si_status & 0xff) << 8;
  else
    {
      st = si->si_status & 0x7f;
      if (si->si_code == CLD_DUMPED)
	st |= 0x80;
    }
  return st;
}

/* Reap one of this instance's children, WPID (or any child when WPID < 0),
   with waitid (P_PIDFD, falling back to P_PID when no pidfd).  OPTIONS may
   include WNOHANG.  Returns the child's pid, 0 when none is ready (WNOHANG),
   -1 on error (errno EINTR when a signal or the eventfd woke a blocking
   wait).  Stage 7: a clone child is ready when its handle says done; it is
   joined and its status returned in the wait-status encoding. */
pid_t
Bash::sh_reap_child (pid_t wpid, int *statusp, int options)
{
  siginfo_t si;
  struct pollfd pf[2];
  struct epoll_event ev;
  int i, r, ready, any_pidfd;
  idtype_t idtype;
  id_t id;
  struct timespec ts;
  long ut, st;

  for (;;)
    {
      if (wpid > 0)
	{
	  i = sh_child_index (wpid);
	  if (i < 0)
	    {
	      /* not tracked (e.g. a child of a forked shell copy): targeted wait */
	      memset (&si, 0, sizeof si);
	      if (waitid (P_PID, (id_t)wpid, &si, WEXITED | WNOWAIT | (options & WNOHANG)) < 0)
		return -1;
	      if (si.si_pid == 0)
		{
		  if (options & WNOHANG)
		    return 0;
		  memset (&si, 0, sizeof si);
		  if (waitid (P_PID, (id_t)wpid, &si, WEXITED | WNOWAIT) < 0)
		    return -1;
		}
	      {
		long ut = (long)si.si_utime, st = (long)si.si_stime;
		siginfo_t si2;
		memset (&si2, 0, sizeof si2);
		waitid (P_PID, (id_t)si.si_pid, &si2, WEXITED);
		sh_child_cputime_add (ut, st);
	      }
	      *statusp = sh_waitid_status (&si);
	      return si.si_pid;
	    }
	  if (sh_children[i].cl)
	    {
	      struct sh_clone *cl = sh_children[i].cl;
	      if (!__atomic_load_n (&cl->done, __ATOMIC_ACQUIRE))
		{
		  if (options & WNOHANG)
		    return 0;
		  pf[0].fd = cl->done_fd;
		  pf[0].events = POLLIN;
		  pf[0].revents = 0;
		  pf[1].fd = sh_event_fd;
		  pf[1].events = POLLIN;
		  pf[1].revents = 0;
		  r = ppoll (pf, pf[1].fd >= 0 ? 2 : 1, (const struct timespec *)NULL, (const sigset_t *)NULL);
		  if (r < 0)
		    return -1;
		  if (pf[1].fd >= 0 && pf[1].revents)
		    {
		      uint64_t v;
		      while (read (sh_event_fd, &v, sizeof v) > 0)
			;
		      if (sh_sig_pending_any)
			sh_process_pending_signals ();
		      errno = EINTR;
		      return -1;
		    }
		  continue;
		}
	      {
		int st;
		Bash *ch = cl->child;
		pthread_join (cl->thread, (void **)NULL);
		st = __atomic_load_n (&cl->status, __ATOMIC_ACQUIRE);
		sh_children[i].cl = (struct sh_clone *)NULL;
		sh_child_untrack (i);
		if (ch)
		  {
		    ch->clone_dispose ();
		    ch->~Bash ();
		    free (ch);
		  }
		free (cl);
		*statusp = st;
		return wpid;
	      }
	    }
	  if (sh_children[i].pidfd >= 0)
	    {
	      idtype = (idtype_t) 3;	/* P_PIDFD */
	      id = (id_t)sh_children[i].pidfd;
	    }
	  else
	    {
	      idtype = P_PID;
	      id = (id_t)wpid;
	    }
	  memset (&si, 0, sizeof si);
	  if (waitid (idtype, id, &si, WEXITED | WNOWAIT | WNOHANG) < 0)
	    return -1;
	  if (si.si_pid != 0)
	    goto got;
	  if (options & WNOHANG)
	    return 0;
	  /* blocking wait for one child */
	  if (sh_children[i].pidfd >= 0)
	    {
	      pf[0].fd = sh_children[i].pidfd;
	      pf[0].events = POLLIN;
	      pf[0].revents = 0;
	      pf[1].fd = sh_event_fd;
	      pf[1].events = POLLIN;
	      pf[1].revents = 0;
	      r = ppoll (pf, pf[1].fd >= 0 ? 2 : 1, (const struct timespec *)NULL, (const sigset_t *)NULL);
	      if (r < 0)
		return -1;
	      if (pf[1].fd >= 0 && pf[1].revents)
		{
		  uint64_t v;
		  while (read (sh_event_fd, &v, sizeof v) > 0)
		    ;
		  if (sh_sig_pending_any)
		    sh_process_pending_signals ();
		  errno = EINTR;
		  return -1;
		}
	      continue;	/* pidfd ready: loop to waitid */
	    }
	  memset (&si, 0, sizeof si);
	  if (waitid (P_PID, id, &si, WEXITED | WNOWAIT) < 0)
	    {
	      if (errno == EINTR)
		return -1;
	      if (errno == ECHILD)
		{
		  sh_child_untrack (i);
		  errno = ECHILD;
		  return -1;
		}
	      return -1;
	    }
	  if (si.si_pid == 0)
	    continue;
	  goto got;
	}

      /* any child */
      if (sh_nchildren == 0)
	{
	  errno = ECHILD;
	  return -1;
	}
      any_pidfd = 0;
      for (i = 0; i < sh_nchildren; i++)
	if (sh_children[i].pidfd >= 0 || sh_children[i].done_fd >= 0)
	  {
	    any_pidfd = 1;
	    break;
	  }
      if (sh_child_epoll >= 0 && any_pidfd && !(options & WNOHANG))
	{
	  r = epoll_wait (sh_child_epoll, &ev, 1, 0);
	  if (r < 0)
	    return -1;
	  if (r == 0)
	    {
	      pf[0].fd = sh_child_epoll;
	      pf[0].events = POLLIN;
	      pf[0].revents = 0;
	      pf[1].fd = sh_event_fd;
	      pf[1].events = POLLIN;
	      pf[1].revents = 0;
	      r = ppoll (pf, pf[1].fd >= 0 ? 2 : 1, (const struct timespec *)NULL, (const sigset_t *)NULL);
	      if (r < 0)
		return -1;
	      if (pf[1].fd >= 0 && pf[1].revents)
		{
		  uint64_t v;
		  while (read (sh_event_fd, &v, sizeof v) > 0)
		    ;
		  if (sh_sig_pending_any)
		    sh_process_pending_signals ();
		  errno = EINTR;
		  return -1;
		}
	      if (pf[0].revents == 0)
		continue;
	    }
	}
      ready = 0;
      for (i = 0; i < sh_nchildren; i++)
	{
	  if (sh_children[i].cl)
	    {
	      struct sh_clone *cl = sh_children[i].cl;
	      if (__atomic_load_n (&cl->done, __ATOMIC_ACQUIRE))
		{
		  int st = __atomic_load_n (&cl->status, __ATOMIC_ACQUIRE);
		  Bash *ch = cl->child;
		  pid_t vp = cl->vpid;
		  pthread_join (cl->thread, (void **)NULL);
		  sh_children[i].cl = (struct sh_clone *)NULL;
		  sh_child_untrack (i);
		  if (ch)
		    {
		      ch->clone_dispose ();
		      ch->~Bash ();
		      free (ch);
		    }
		  free (cl);
		  *statusp = st;
		  return vp;
		}
	      continue;
	    }
	  if (sh_children[i].pidfd >= 0)
	    {
	      idtype = (idtype_t) 3;	/* P_PIDFD */
	      id = (id_t)sh_children[i].pidfd;
	    }
	  else
	    {
	      idtype = P_PID;
	      id = (id_t)sh_children[i].pid;
	    }
	  memset (&si, 0, sizeof si);
	  if (waitid (idtype, id, &si, WEXITED | WNOWAIT | WNOHANG) < 0)
	    continue;
	  if (si.si_pid != 0)
	    {
	      ready = 1;
	      break;
	    }
	}
      if (ready)
	goto got;
      if (options & WNOHANG)
	return 0;
      if (sh_child_epoll < 0 || !any_pidfd)
	{
	  /* no pidfd/epoll: poll the instance's children briefly */
	  ts.tv_sec = 0;
	  ts.tv_nsec = 10 * 1000 * 1000;
	  ppoll ((struct pollfd *)NULL, 0, &ts, (const sigset_t *)NULL);
	}
      continue;

    got:
      ut = (long)si.si_utime;
      st = (long)si.si_stime;
      if (ut == 0 && st == 0 && si.si_pid > 0)
	sh_read_proc_cpu (sh_cwd_fd, si.si_pid, &ut, &st);
      i = sh_child_index (si.si_pid);
      {
	siginfo_t si2;
	memset (&si2, 0, sizeof si2);
	if (i >= 0 && sh_children[i].pidfd >= 0)
	  waitid ((idtype_t)3, (id_t)sh_children[i].pidfd, &si2, WEXITED);
	else
	  waitid (P_PID, (id_t)si.si_pid, &si2, WEXITED);
      }
      *statusp = sh_waitid_status (&si);
      if (i >= 0)
	sh_child_untrack (i);
      sh_child_cputime_add (ut, st);
      return si.si_pid;
    }
}

/* Reap any children that have exited, without blocking (called at safe
   points where the old SIGCHLD handler would have reaped them). */
void
Bash::sh_reap_ready (void)
{
  struct epoll_event ev;

  if (sh_reaping || sh_child_epoll < 0 || sh_nchildren == 0)
    return;
  if (epoll_wait (sh_child_epoll, &ev, 1, 0) <= 0)
    return;
  sh_reaping = 1;
  waitchld (-1, 0);
  sh_reaping = 0;
}

/* waitchld() reaps dead or stopped children.  It's called by wait_for and
   sigchld_handler, and runs until there aren't any children terminating any
   more.
   If BLOCK is 1, this is to be a blocking wait for a single child, although
   an arriving SIGCHLD could cause the wait to be non-blocking.  It returns
   the number of children reaped, or -1 if there are no unwaited-for child
   processes. */
       int
Bash::waitchld (pid_t wpid, int block)
{
  WAIT status;
  PROCESS *child;
  pid_t pid;
  int wstatus;
  int reaped_any;
  int ind, sighandler_context;

  int call_set_current, last_stopped_job, job, children_exited, waitpid_flags;

  call_set_current = children_exited = 0;
  reaped_any = 0;
  last_stopped_job = NO_JOB;

  /* We save this because we modify sigchld below */
  sighandler_context = sigchld != 0;

  do
    {
      /* There is no job control, so we are not notified about jobs
	 stopping or continuing. */
      waitpid_flags = 0;
      if (sigchld || block == 0 || reaped_any)
	waitpid_flags |= WNOHANG;

      /* Check for terminating signals and exit the shell if we receive one */
      if (sh_sig_pending_any)
	sh_process_pending_signals ();
      if (sighandler_context && terminating_signal)
	break;
      CHECK_TERMSIG;
      /* Check for a trapped signal interrupting the wait builtin and jump out */
      CHECK_WAIT_INTR;

      if (block == 1 && queue_sigchld == 0 && (waitpid_flags & WNOHANG) == 0)
	{
	  internal_warning (_("waitchld: turning on WNOHANG to avoid indefinite block"));
	  waitpid_flags |= WNOHANG;
	}

      pid = sh_reap_child (-1, &wstatus, waitpid_flags);
      (void) wpid;
      status = wstatus;
      if (pid > 0)
	reaped_any = 1;

#if 0
if (wpid != -1 && block)
  itrace("waitchld: blocking waitpid returns %d", pid);
#endif
#if 0
if (wpid != -1)
  itrace("waitchld: %s waitpid returns %d", block?"blocking":"non-blocking", pid);
#endif
      /* The check for WNOHANG is to make sure we decrement sigchld only
	 if it was non-zero before we called waitpid. */
      if (sigchld > 0 && (waitpid_flags & WNOHANG))
	sigchld--;

      /* If waitpid returns -1 with errno == ECHILD, there are no more
	 unwaited-for child processes of this shell. */
      if (pid < 0 && errno == ECHILD)
	{
	  if (children_exited == 0)
	    return -1;
	  else
	    break;
	}

#if 0
itrace("waitchld: waitpid returns %d block = %d children_exited = %d", pid, block, children_exited);
#endif
      /* If waitpid returns 0, there are running children.  If it returns -1,
	 the only other error POSIX says it can return is EINTR. */
      if (sighandler_context && terminating_signal)
	break;
      CHECK_TERMSIG;
      CHECK_WAIT_INTR;

      /* If waitpid returns -1/EINTR and the shell saw a SIGINT, then we
	 assume the child has blocked or handled SIGINT.  In that case, we
	 require the child to actually die due to SIGINT to act on the
	 SIGINT we received; otherwise we assume the child handled it and
	 let it go. */
      if (pid < 0 && errno == EINTR && wait_sigint_received)
	child_caught_sigint = 1;

      if (pid <= 0)
	continue;	/* jumps right to the test */

      /* Linux kernels appear to signal the parent but not interrupt the
	 waitpid() (or restart it even without SA_RESTART) on SIGINT, so if
	 we saw a SIGINT and the process exited or died due to some other
	 signal, assume the child caught the SIGINT. */
      if (wait_sigint_received && (WIFSIGNALED (status) == 0 || WTERMSIG (status) != SIGINT))
	child_caught_sigint = 1;

      /* If the child process did die due to SIGINT, forget our assumption
	 that it caught or otherwise handled it. */
      if (WIFSIGNALED (status) && WTERMSIG (status) == SIGINT)
	child_caught_sigint = 0;

      /* children_exited is used to run traps on SIGCHLD.  We don't want to
	 run the trap if a process is just being continued. */
      if (WIFCONTINUED(status) == 0)
	{
	  children_exited++;
	  js.c_living--;
	}

      /* Locate our PROCESS for this pid. */
      child = find_process (pid, 1, &job);	/* want living procs only */

#if defined (COPROCESS_SUPPORT)
      coproc_pidchk (pid, status);
#endif

#if defined (PROCESS_SUBSTITUTION)
      /* Only manipulate the list of process substitutions while SIGCHLD
	 is blocked. We only use this as a hint that we can remove FIFOs
	 or close file descriptors corresponding to terminated process
	 substitutions. */
      /* XXX - should combine this list with procsub_add, etc. */
      if ((ind = find_procsub_child (pid)) >= 0 && (WIFEXITED (status) || WIFSIGNALED (status)))
	set_procsub_status (ind, pid, WSTATUS (status));
#endif

      /* It is not an error to have a child terminate that we did
	 not have a record of.  This child could have been part of
	 a pipeline in backquote substitution.  Even so, I'm not
	 sure child is ever non-zero. */
      if (child == 0)
	{
	  if (WIFEXITED (status) || WIFSIGNALED (status))
	    {
	      js.c_reaped++;
	      js.c_totreaped++;
	      if (pid == wpid)		/* but we're waiting for it?? */
		internal_debug ("waitchld: pid == wpid but child == 0");		
	    }
	  continue;
	}

      /* Remember status, and whether or not the process is running. */
      child->status = status;
      child->running = WIFCONTINUED(status) ? PS_RUNNING : PS_DONE;

      if (PEXITED (child))
	{
	  js.c_totreaped++;
	  if (job != NO_JOB)
	    js.c_reaped++;
	}

      if (job == NO_JOB)
	continue;

      call_set_current += set_job_status_and_cleanup (job);

      if (STOPPED (job))
	last_stopped_job = job;
      else if (DEADJOB (job) && last_stopped_job == job)
	last_stopped_job = NO_JOB;
    }
  while (pid > (pid_t)0);

  /* If a job was running and became stopped, then set the current
     job.  Otherwise, don't change a thing. */
  if (call_set_current)
    {
      if (last_stopped_job != NO_JOB)
	set_current_job (last_stopped_job);
      else
	reset_current ();
    }

  /* Call a SIGCHLD trap handler for each child that exits, if one is set. */
  if (children_exited &&
      (signal_is_trapped (SIGCHLD) || trap_list[SIGCHLD] == (char *)IMPOSSIBLE_TRAP_HANDLER) &&
      trap_list[SIGCHLD] != (char *)IGNORE_SIG)
    {
      if (posixly_correct && this_shell_builtin && this_shell_builtin == &Bash::wait_builtin)
	{
	  /* This was trap_handler (SIGCHLD) but that can lose traps if
	     children_exited > 1 */
	  queue_sigchld_trap (children_exited);
	  wait_signal_received = SIGCHLD;
	  /* If we're in a signal handler, let CHECK_WAIT_INTR pick it up;
	     run_pending_traps will call run_sigchld_trap later  */
	  if (sigchld == 0 && wait_intr_flag)
	    sh_longjmp (wait_intr_buf, 1);
	}
      /* If not in posix mode and not executing the wait builtin, queue the
	 signal for later handling.  Run the trap immediately if we are
	 executing the wait builtin, but don't break out of `wait'. */
      else if (sigchld)	/* called from signal handler */
	queue_sigchld_trap (children_exited);
      else if (signal_in_progress (SIGCHLD))
	queue_sigchld_trap (children_exited);     
      else if (trap_list[SIGCHLD] == (char *)IMPOSSIBLE_TRAP_HANDLER)
	queue_sigchld_trap (children_exited);
      else if (running_trap)
	queue_sigchld_trap (children_exited);
      else if (this_shell_builtin == &Bash::wait_builtin)
	{
	  int o;
	  o = jobs_list_frozen;
	  jobs_list_frozen = 1;
	  run_sigchld_trap (children_exited);	/* XXX */
	  jobs_list_frozen = o;
	}
      else
	queue_sigchld_trap (children_exited);
    }

  /* We have successfully recorded the useful information about this process
     that has just changed state.  If we notify asynchronously, and the job
     that this process belongs to is no longer running, then notify the user
     of that fact now. */
  if (children_exited && asynchronous_notification && interactive && executing_builtin == 0)
    notify_of_job_status (-1);

  return (children_exited);
}

/* Set the status of JOB and perform any necessary cleanup if the job is
   marked as JDEAD.

   Currently, the cleanup activity is restricted to handling any SIGINT
   received while waiting for a foreground job to finish. */
       int
Bash::set_job_status_and_cleanup (int job)
{
  PROCESS *child;
  int tstatus, job_state, any_stopped, call_set_current;
  SigHandler *temp_handler;

  child = jobs[job]->pipe;
  jobs[job]->flags &= ~J_NOTIFIED;

  call_set_current = 0;

  /*
   * COMPUTE JOB STATUS
   */

  /* If all children are not running, but any of them is  stopped, then
     the job is stopped, not dead. */
  job_state = any_stopped = 0;
  do
    {
      job_state |= PRUNNING (child);
#if 0
      if (PEXITED (child) && (WIFSTOPPED (child->status)))
#else
      /* Only checking for WIFSTOPPED now, not for PS_DONE */
      if (PSTOPPED (child))
#endif
	{
	  any_stopped = 1;
	}
      child = child->next;
    }
  while (child != jobs[job]->pipe);

  /* If job_state != 0, the job is still running, so don't bother with
     setting the process exit status and job state unless we're
     transitioning from stopped to running. */
  if (job_state != 0 && JOBSTATE(job) != JSTOPPED)
    return 0;

  /*
   * SET JOB STATUS
   */

  /* The job is either stopped or dead.  Set the state of the job accordingly. */
  if (any_stopped)
    {
      jobs[job]->state = JSTOPPED;
      jobs[job]->flags &= ~J_FOREGROUND;
      call_set_current++;
    }
  else if (job_state != 0)	/* was stopped, now running */
    {
      jobs[job]->state = JRUNNING;
      call_set_current++;
    }
  else
    {
      jobs[job]->state = JDEAD;
      js.j_ndead++;

#if 0
      if (IS_FOREGROUND (job))
	setjstatus (job);
#endif

      /* If this job has a cleanup function associated with it, call it
	 with `cleanarg' as the single argument, then set the function
	 pointer to NULL so it is not inadvertently called twice.  The
	 cleanup function is responsible for deallocating cleanarg. */
      if (jobs[job]->j_cleanup)
	{
	  (this->*jobs[job]->j_cleanup) (jobs[job]->cleanarg);
	  jobs[job]->j_cleanup = (sh_vptrfunc_t )NULL;
	}
    }

  /*
   * CLEANUP
   *
   * Currently, we just do special things if we got a SIGINT while waiting
   * for a foreground job to complete
   */

  if (JOBSTATE (job) == JDEAD)
    {
      /* If we're running a shell script and we get a SIGINT with a
	 SIGINT trap handler, but the foreground job handles it and
	 does not exit due to SIGINT, run the trap handler but do not
	 otherwise act as if we got the interrupt. */
      if (wait_sigint_received && interactive_shell == 0 &&
	  child_caught_sigint && IS_FOREGROUND (job) &&
	  signal_is_trapped (SIGINT))
	{
	  int old_frozen;
	  wait_sigint_received = 0;
	  last_command_exit_value = process_exit_status (child->status);

	  old_frozen = jobs_list_frozen;
	  jobs_list_frozen = 1;
	  tstatus = maybe_call_trap_handler (SIGINT);
	  jobs_list_frozen = old_frozen;
	}

      /* If the foreground job is killed by SIGINT when job control is not
	 active, we need to perform some special handling.

	 The check of wait_sigint_received is a way to determine if the
	 SIGINT came from the keyboard (in which case the shell has already
	 seen it, and wait_sigint_received is non-zero, because keyboard
	 signals are sent to process groups) or via sh_kill (2) to the foreground
	 process by another process (or itself).  If the shell did receive the
	 SIGINT, it needs to perform normal SIGINT processing.  XXX - should
	 this change its behavior depending on whether the last command in an
	 pipeline exited due to SIGINT, or any process in the pipeline?  Right
	 now it does this if any process in the pipeline exits due to SIGINT. */
      else if (wait_sigint_received &&
	      child_caught_sigint == 0 &&
	      IS_FOREGROUND (job))
	{
	  int old_frozen;

	  wait_sigint_received = 0;

	  /* If SIGINT is trapped, set the exit status so that the trap
	     handler can see it. */
	  if (signal_is_trapped (SIGINT))
	    last_command_exit_value = process_exit_status (child->status);

	  /* If the signal is trapped, let the trap handler get it no matter
	     what and simply return if the trap handler returns.
	     maybe_call_trap_handler() may cause dead jobs to be removed from
	     the job table because of a call to execute_command.  We work
	     around this by setting JOBS_LIST_FROZEN. */
	  old_frozen = jobs_list_frozen;
	  jobs_list_frozen = 1;
	  tstatus = maybe_call_trap_handler (SIGINT);
	  jobs_list_frozen = old_frozen;
	  if (tstatus == 0 && old_sigint_handler != INVALID_SIGNAL_HANDLER)
	    {
	      /* wait_sigint_handler () has already seen SIGINT and
		 allowed the wait builtin to jump out.  We need to
		 call the original SIGINT handler, if necessary.  If
		 the original handler is SIG_DFL, we need to resend
		 the signal to ourselves. */

	      temp_handler = old_sigint_handler;

	      /* Bogus.  If we've reset the signal handler as the result
		 of a trap caught on SIGINT, then old_sigint_handler
		 will point to trap_handler, which now knows nothing about
		 SIGINT (if we reset the sighandler to the default).
		 In this case, we have to fix things up.  What a crock. */
	      if (temp_handler == bash_tramp_trap && signal_is_trapped (SIGINT) == 0)
		temp_handler = trap_to_sighandler (SIGINT);
	      restore_sigint_handler ();
	      if (temp_handler == SIG_DFL)
		termsig_handler (SIGINT);	/* XXX */
	      else if (temp_handler != SIG_IGN)
		(*temp_handler) (SIGINT);
	    }
	}
    }

  return call_set_current;
}

/* Build the array of values for the $PIPESTATUS variable from the set of
   exit statuses of all processes in the job J. */
       void
Bash::setjstatus (int j)
{
#if defined (ARRAY_VARS)
   int i;
   PROCESS *p;

  for (i = 1, p = jobs[j]->pipe; p->next != jobs[j]->pipe; p = p->next, i++)
    ;
  i++;
  if (statsize < i)
    {
      pstatuses = (int *)xrealloc (pstatuses, i * sizeof (int));
      statsize = i;
    }
  i = 0;
  p = jobs[j]->pipe;
  do
    {
      pstatuses[i++] = process_exit_status (p->status);
      p = p->next;
    }
  while (p != jobs[j]->pipe);

  pstatuses[i] = -1;	/* sentinel */
  set_pipestatus_array (pstatuses, i);
#endif
}

void
Bash::run_sigchld_trap (int nchild)
{
  char *trap_command;
  int i;

  /* Turn off the trap list during the call to parse_and_execute ()
     to avoid potentially infinite recursive calls.  Preserve the
     values of last_command_exit_value, last_made_pid, and the_pipeline
     around the execution of the trap commands. */
  trap_command = savestring (trap_list[SIGCHLD]);

  begin_unwind_frame ((char *)"SIGCHLD trap");
  unwind_protect_int (last_command_exit_value);
  unwind_protect_int (last_command_exit_signal);
  unwind_protect_var (last_made_pid);
  unwind_protect_int (jobs_list_frozen);
  unwind_protect_pointer (the_pipeline);
  unwind_protect_pointer (subst_assign_varlist);
  unwind_protect_pointer (this_shell_builtin);
  unwind_protect_pointer (temporary_env);

  /* We have to add the commands this way because they will be run
     in reverse order of adding.  We don't want maybe_set_sigchld_trap ()
     to reference freed memory. */
  add_unwind_protect (&Bash::xfree, trap_command);
  add_unwind_protect (&Bash::uw_maybe_set_sigchld_trap, trap_command);

  subst_assign_varlist = (WORD_LIST *)NULL;
  the_pipeline = (PROCESS *)NULL;
  temporary_env = 0;	/* traps should not run with temporary env */

  running_trap = SIGCHLD + 1;

  set_impossible_sigchld_trap ();
  for (i = 0; i < nchild; i++)
    {
      parse_and_execute (savestring (trap_command), "trap", SEVAL_RESETLINE|SEVAL_NOOPTIMIZE);
    }

  run_unwind_frame ((char *)"SIGCHLD trap");
  running_trap = 0;
}

/* Function to call when you want to notify people of changes
   in job status.  This prints out all requested jobs which are
   pending notification to stderr, and marks those printed as
   notified, thus making them candidates for cleanup.
   if WANTED is >=0, we print information only about that job;
   otherwise we print all jobs whose status has changed. */
       void
Bash::notify_of_job_status (int wanted)
{
   int job, termsig;
  char *dir;
  WAIT s;

  if (jobs == 0 || js.j_jobslots == 0)
    return;

  queue_sigchld++;

  /* XXX could use js.j_firstj here */
  for (job = 0, dir = NULL; job < js.j_jobslots; job++)
    {
      if (wanted >= 0 && job != wanted)
	continue;

      if (jobs[job] && IS_NOTIFIED (job) == 0)
	{
	  s = raw_job_exit_status (job);
	  termsig = WTERMSIG (s);

	  /* POSIX.2 says we have to hang onto the statuses of at most the
	     last CHILD_MAX background processes if the shell is running a
	     script.  If the shell is running a script, either from a file
	     or standard input, don't print anything unless the job was
	     killed by a signal. */
	  if (startup_state == 0 && WIFSIGNALED (s) == 0 &&
		((DEADJOB (job) && IS_FOREGROUND (job) == 0) || STOPPED (job)))
	    continue;

	  /* Do the same thing and don't print anything or mark as notified
	     for the signals we're not going to report on. This is the opposite
	     of the first two cases under case JDEAD below. */
	  else if (interactive_shell == 0 && DEADJOB (job) && IS_FOREGROUND (job) == 0 &&
		WIFSIGNALED (s) && (termsig == SIGINT
#if defined (DONT_REPORT_SIGTERM)
		|| termsig == SIGTERM
#endif
#if defined (DONT_REPORT_SIGPIPE)
		|| termsig == SIGPIPE
#endif
		|| signal_is_trapped (termsig)))
	    continue;

	  /* hang onto the status if the shell is running -c command */
	  else if (startup_state == 2 && subshell_environment == 0 &&
		WIFSIGNALED (s) == 0 &&
		((DEADJOB (job) && IS_FOREGROUND (job) == 0) || STOPPED (job)))
	    continue;

	  /* An interactive shell does not print the status messages (there is
	     no job control).  Mark dead jobs as notified so that they get
	     cleaned up.  If
	     startup_state == 2 and subshell_environment has the
	     SUBSHELL_COMSUB bit turned on, we were started to run a command
	     substitution, so don't print anything.
	     Otherwise, if the shell is not interactive, POSIX says that `jobs'
	     is the only way to notify of job status. */
	  if (interactive_shell ||
	      (startup_state == 2 && (subshell_environment & SUBSHELL_COMSUB)) ||
	      (startup_state == 2 && posixly_correct && (subshell_environment & SUBSHELL_COMSUB) == 0))
	    {
	      /* POSIX.2 compatibility:  if the shell is not interactive,
		 hang onto the job corresponding to the last asynchronous
		 pid until the user has been notified of its status or does
		 a `wait'. */
	      if (DEADJOB (job) && (interactive_shell || (find_last_pid (job, 0) != last_asynchronous_pid)))
		jobs[job]->flags |= J_NOTIFIED;
	      continue;
	    }

	  /* Print info on jobs that are running in the background,
	     and on foreground jobs that were killed by anything
	     except SIGINT (and possibly SIGTERM and SIGPIPE). */
	  switch (JOBSTATE (job))
	    {
	    case JDEAD:
	      if (interactive_shell == 0 && termsig && WIFSIGNALED (s) &&
		  termsig != SIGINT &&
#if defined (DONT_REPORT_SIGTERM)
		  termsig != SIGTERM &&
#endif
#if defined (DONT_REPORT_SIGPIPE)
		  termsig != SIGPIPE &&
#endif
		  signal_is_trapped (termsig) == 0)
		{
		  /* Don't print `0' for a line number. */
		  fprintf (sh_stderr, _("%s: line %d: "), get_name_for_error (), (line_number == 0) ? 1 : line_number);
		  pretty_print_job (job, JLIST_NONINTERACTIVE, sh_stderr);
		}
	      else if (IS_FOREGROUND (job))
		{
		  /* foreground jobs, interactive and non-interactive shells */
#if !defined (DONT_REPORT_SIGPIPE)
		  if (termsig && WIFSIGNALED (s) && termsig != SIGINT)
#else
		  if (termsig && WIFSIGNALED (s) && termsig != SIGINT && termsig != SIGPIPE)
#endif
		    {
#if 0
		      fprintf (sh_stderr, "%s", j_strsignal (termsig));

		      if (WIFCORED (s))
			fprintf (sh_stderr, _(" (core dumped)"));

		      fprintf (sh_stderr, "\n");
#else
		      print_pipeline (jobs[job]->pipe, job, JLIST_STANDARD, sh_stderr);
#endif
		    }
		  /* foreground jobs that exit cleanly or due to a signal we
		     don't report on */
		  jobs[job]->flags |= J_NOTIFIED;
		}

	      /* Interactive shells are handled above. */
	      /* XXX - this is a catch-all in case we missed a state */
	      else
{
internal_debug("notify_of_job_status: catch-all setting J_NOTIFIED on job %d (%d), startup state = %d", job, jobs[job]->flags, startup_state);
		jobs[job]->flags |= J_NOTIFIED;
}
	      break;

	    case JSTOPPED:
	      fprintf (sh_stderr, "\n");
	      if (dir == 0)
		dir = current_working_directory ();
	      pretty_print_job (job, JLIST_STANDARD, sh_stderr);
	      if (dir && (strcmp (dir, jobs[job]->wd) != 0))
		fprintf (sh_stderr,
			 _("(wd now: %s)\n"), polite_directory_format (dir));
	      jobs[job]->flags |= J_NOTIFIED;
	      break;

	    case JRUNNING:
	    case JMIXED:
	      break;

	    default:
	      programming_error ("notify_of_job_status");
	    }
	}
    }
  queue_sigchld--;
}

/* Use this to determine when to conditionally print job notifications. We
   print notifications if another part of the shell forces it, if we are
   currently interactive, or if we are not an interactive shell. For
   compatibility, we can also print notifications if we are sourcing a file
   in an interactive shell.
   In a separate inline function so the conditions are in one place. */
              void
Bash::maybe_print_job_notifications (int job)
{
  if (want_job_notifications || interactive || interactive_shell == 0)
    notify_of_job_status (job);
}

/* Initialize the job table's process-wide state: the shell's process group
   (every child stays in it) and the SIGCHLD handler. */
void
Bash::initialize_jobs (void)
{
  shell_pgrp = getpgid (0);

  if (shell_pgrp == -1)
    {
      sys_error (_("initialize_jobs: getpgrp failed"));
      sh_exit (1);
    }

  set_maxchild (0);
}

/* Clear out any jobs in the job array.  This is intended to be used by
   children of the shell, who should not have any job structures as baggage
   when they start executing (forking subshells for parenthesized execution
   and functions with pipes are the two that spring to mind).  If RUNNING_ONLY
   is nonzero, only running jobs are removed from the table. */
void
Bash::delete_all_jobs (int running_only)
{
   int i;
  sigset_t set, oset;

  BLOCK_CHILD (set, oset);

  /* XXX - need to set j_lastj, j_firstj appropriately if running_only != 0. */
  if (js.j_jobslots)
    {
      js.j_current = js.j_previous = NO_JOB;

      /* XXX could use js.j_firstj here */
      for (i = 0; i < js.j_jobslots; i++)
	{
	  if (i < js.j_firstj && jobs[i])
	    INTERNAL_DEBUG (("delete_all_jobs: job %d non-null before js.j_firstj (%d)", i, js.j_firstj));
	  if (i > js.j_lastj && jobs[i])
	    INTERNAL_DEBUG (("delete_all_jobs: job %d non-null after js.j_lastj (%d)", i, js.j_lastj));

	  if (jobs[i] && (running_only == 0 || (running_only && RUNNING(i))))
	    /* We don't want to add any of these pids to bgpids.  If running_only
	       is non-zero, we don't want to add running jobs to the list.
	       If we are interested in all jobs, not just running jobs, and
	       we are going to clear the bgpids list below (bgp_clear()), we
	       don't need to bother. */
	    delete_job (i, DEL_WARNSTOPPED|DEL_NOBGPID);
	}
      if (running_only == 0)
	{
	  free ((char *)jobs);
	  js.j_jobslots = 0;
	  js.j_firstj = js.j_lastj = js.j_njobs = js.j_ndead = 0;
	  js.c_reaped = js.c_injobs = js.c_living = 0;
	}
    }

  if (running_only == 0)
    bgp_clear ();

  UNBLOCK_CHILD (oset);
}

/* Mark all jobs in the job array so that they don't get a SIGHUP when the
   shell gets one.  If RUNNING_ONLY is nonzero, mark only running jobs. */
void
Bash::nohup_all_jobs (int running_only)
{
   int i;
  sigset_t set, oset;

  BLOCK_CHILD (set, oset);

  if (js.j_jobslots)
    {
      /* XXX could use js.j_firstj here */
      for (i = 0; i < js.j_jobslots; i++)
	if (jobs[i] && (running_only == 0 || (running_only && RUNNING(i))))
	  nohup_job (i);
    }

  UNBLOCK_CHILD (oset);
}

int
Bash::count_all_jobs (void)
{
  int i, n;
  sigset_t set, oset;

  /* This really counts all non-dead jobs. */
  BLOCK_CHILD (set, oset);
  /* XXX could use js.j_firstj here */
  for (i = n = 0; i < js.j_jobslots; i++)
    {
      if (i < js.j_firstj && jobs[i])
	INTERNAL_DEBUG (("count_all_jobs: job %d non-null before js.j_firstj (%d)", i, js.j_firstj));
      if (i > js.j_lastj && jobs[i])
	INTERNAL_DEBUG (("count_all_jobs: job %d non-null after js.j_lastj (%d)", i, js.j_lastj));

      if (jobs[i] && DEADJOB(i) == 0)
	n++;
    }
  UNBLOCK_CHILD (oset);
  return n;
}

       void
Bash::mark_all_jobs_as_dead (void)
{
   int i;
  sigset_t set, oset;

  if (js.j_jobslots == 0)
    return;

  BLOCK_CHILD (set, oset);

  /* XXX could use js.j_firstj here */
  for (i = js.j_ndead = 0; i < js.j_jobslots; i++)
    if (jobs[i])
      {
	jobs[i]->state = JDEAD;
	js.j_ndead++;
      }

  UNBLOCK_CHILD (oset);
}

/* Mark all dead jobs as notified, so delete_job () cleans them out
   of the job table properly.  POSIX.2 says we need to save the
   status of the last CHILD_MAX jobs, so we count the number of dead
   jobs and mark only enough as notified to save CHILD_MAX statuses. */
       void
Bash::mark_dead_jobs_as_notified (int force)
{
   int i, ndead, ndeadproc;
  sigset_t set, oset;

  if (js.j_jobslots == 0)
    return;

  BLOCK_CHILD (set, oset);

  /* If FORCE is non-zero, we don't have to keep CHILD_MAX statuses
     around; just run through the array. */
  if (force)
    {
    /* XXX could use js.j_firstj here */
      for (i = 0; i < js.j_jobslots; i++)
	{
	  if (jobs[i] && DEADJOB (i) && (interactive_shell || (find_last_pid (i, 0) != last_asynchronous_pid)))
	    jobs[i]->flags |= J_NOTIFIED;
	}
      UNBLOCK_CHILD (oset);
      return;
    }

  /* Mark enough dead jobs as notified to keep CHILD_MAX processes left in the
     array with the corresponding not marked as notified.  This is a better
     way to avoid pid aliasing and reuse problems than keeping the POSIX-
     mandated CHILD_MAX jobs around.  delete_job() takes care of keeping the
     bgpids list regulated. */

  /* Count the number of dead jobs */
  /* XXX could use js.j_firstj here */
  for (i = ndead = ndeadproc = 0; i < js.j_jobslots; i++)
    {
      if (i < js.j_firstj && jobs[i])
	INTERNAL_DEBUG (("mark_dead_jobs_as_notified: job %d non-null before js.j_firstj (%d)", i, js.j_firstj));
      if (i > js.j_lastj && jobs[i])
	INTERNAL_DEBUG (("mark_dead_jobs_as_notified: job %d non-null after js.j_lastj (%d)", i, js.j_lastj));

      if (jobs[i] && DEADJOB (i))
	{
	  ndead++;
	  ndeadproc += processes_in_job (i);
	}
    }

# if 0
  if (ndeadproc != js.c_reaped)
    itrace("mark_dead_jobs_as_notified: ndeadproc (%d) != js.c_reaped (%d)", ndeadproc, js.c_reaped);
# endif
  if (ndead != js.j_ndead)
    INTERNAL_DEBUG (("mark_dead_jobs_as_notified: ndead (%d) != js.j_ndead (%d)", ndead, js.j_ndead));

  if (js.c_childmax < 0)
    set_maxchild (0);

  /* Don't do anything if the number of dead processes is less than CHILD_MAX
     and we're not forcing a cleanup. */
  if (ndeadproc <= js.c_childmax)
    {
      UNBLOCK_CHILD (oset);
      return;
    }

#if 0
itrace("mark_dead_jobs_as_notified: child_max = %d ndead = %d ndeadproc = %d", js.c_childmax, ndead, ndeadproc);
#endif

  /* Mark enough dead jobs as notified that we keep CHILD_MAX jobs in
     the list.  This isn't exactly right yet; changes need to be made
     to stop_pipeline so we don't mark the newer jobs after we've
     created CHILD_MAX slots in the jobs array.  This needs to be
     integrated with a way to keep the jobs array from growing without
     bound.  Maybe we wrap back around to 0 after we reach some max
     limit, and there are sufficient job slots free (keep track of total
     size of jobs array (js.j_jobslots) and running count of number of jobs
     in jobs array.  Then keep a job index corresponding to the `oldest job'
     and start this loop there, wrapping around as necessary.  In effect,
     we turn the list into a circular buffer. */
  /* XXX could use js.j_firstj here */
  for (i = 0; i < js.j_jobslots; i++)
    {
      if (jobs[i] && DEADJOB (i) && (interactive_shell || (find_last_pid (i, 0) != last_asynchronous_pid)))
	{
	  if (i < js.j_firstj && jobs[i])
	    INTERNAL_DEBUG (("mark_dead_jobs_as_notified: job %d non-null before js.j_firstj (%d)", i, js.j_firstj));
	  if (i > js.j_lastj && jobs[i])
	    INTERNAL_DEBUG (("mark_dead_jobs_as_notified: job %d non-null after js.j_lastj (%d)", i, js.j_lastj));

	  /* If marking this job as notified would drop us down below
	     child_max, don't mark it so we can keep at least child_max
	     statuses.  XXX -- need to check what Posix actually says
	     about keeping statuses. */
	  if ((ndeadproc -= processes_in_job (i)) <= js.c_childmax)
	    break;
	  jobs[i]->flags |= J_NOTIFIED;
	}
    }

  UNBLOCK_CHILD (oset);
}

/* Here to allow other parts of the shell (like the trap stuff) to
   freeze and unfreeze the jobs list. */
int
Bash::freeze_jobs_list (int n)
{
  int o;

  o = jobs_list_frozen;
  jobs_list_frozen = n;
  return o;
}

int
Bash::unfreeze_jobs_list (void)
{
  int o;

  o = jobs_list_frozen;
  jobs_list_frozen = 0;
  return 0;
}

void
Bash::set_jobs_list_frozen (int s)
{
  jobs_list_frozen = s;
}

int
Bash::jobs_list_frozen_status (void)
{
  return jobs_list_frozen;
}

/* Forget the parent's jobs.  This is run by children of the shell which
   are going to do shellsy things, like wait (), etc. */
void
Bash::without_job_control (void)
{
  stop_making_children ();
  start_pipeline ();
  delete_all_jobs (0);
}

/* Set the maximum number of background children we keep track of to NCHILD.
   If the caller passes NCHILD as 0 or -1, this ends up setting it to
   LMAXCHILD, which is initialized the first time through. */
void
Bash::set_maxchild (int nchild)
{

  /* Initialize once. */
  if (lmaxchild_limit < 0)
    {
      errno = 0;
      lmaxchild_limit = getmaxchild ();
      if (lmaxchild_limit < 0 && errno == 0)
        lmaxchild_limit = MAX_CHILD_MAX;		/* assume unlimited */
    }
  if (lmaxchild_limit < 0)
    lmaxchild_limit = DEFAULT_CHILD_MAX;

  /* Clamp value we set.  Minimum is what Posix requires, maximum is defined
     above as MAX_CHILD_MAX. */
  if (nchild < lmaxchild_limit)
    nchild = lmaxchild_limit;
  else if (nchild > MAX_CHILD_MAX)
    nchild = MAX_CHILD_MAX;

  js.c_childmax = nchild;
}

/* Set the handler to run when the shell receives a SIGCHLD signal. */
void
Bash::set_sigchld_handler (void)
{
  /* stage 6 (DESIGN.md 6, children/pidfd/epoll row): no SIGCHLD handler;
     children are tracked by pidfd in sh_child_epoll and reaped by
     sh_reap_child(). */
}

