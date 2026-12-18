/* sig.c - interface for shell signal handlers and signal initialization. */

/* Copyright (C) 1994-2024 Free Software Foundation, Inc.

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

#if defined (HAVE_UNISTD_H)
#  ifdef _MINIX
#    include <sys/types.h>
#  endif
#  include <unistd.h>
#endif

#include <stdio.h>
#include <signal.h>

#include "bashintl.h"

#include "shell.h"
#include "execute_cmd.h"
#include "jobs.h"
#include "siglist.h"
#include "sig.h"
#include "trap.h"

#include "builtins/common.h"
#include "builtins/builtext.h"

/* Free-function trampolines: C APIs (signal, sigaction) need plain function
   pointers; the handlers themselves are Bash members. */
static Bash *bash_signal_owner;
void bash_set_signal_owner (Bash *b) { bash_signal_owner = b; }
void bash_tramp_termsig (int s) { bash_signal_owner->termsig_sighandler (s); }
void bash_tramp_sigint (int s) { bash_signal_owner->sigint_sighandler (s); }
void bash_tramp_sigterm (int s) { bash_signal_owner->sigterm_sighandler (s); }
void bash_tramp_trap (int s) { bash_signal_owner->trap_handler (s); }
void bash_tramp_wait_sigint (int s) { bash_signal_owner->wait_sigint_handler (s); }
void bash_tramp_alrm_catcher (int s) { bash_signal_owner->alrm_catcher (s); }
void bash_tramp_sigalrm (int s) { bash_signal_owner->sigalrm (s); }
void bash_tramp_sigchld (int s) { bash_signal_owner->sigchld_handler (s); }
void bash_impossible_trap_handler (int s) { (void)s; }
void bash_invalid_signal_handler_sentinel (void) {}




extern void initialize_siglist (void);
extern void set_original_signal (int, SigHandler *);


/* Non-zero after SIGINT. */
                                          

/* Non-zero after SIGTERM */
                                           

/* Set to the value of any terminating signal received. */
                                             

                                       

/* The environment at the top-level R-E loop.  We use this in
   the case of error return. */
                    

/* The signal masks that this shell runs with. */
                        

/* When non-zero, we throw_to_top_level (). */
                              

/* When non-zero, we call the terminating signal handler immediately. */
                              

                                            
                             

void
Bash::initialize_signals (int reinit)
{
  initialize_shell_signals ();
#if !defined (HAVE_SYS_SIGLIST) && !defined (HAVE_UNDER_SYS_SIGLIST) && !defined (HAVE_STRSIGNAL)
  if (reinit == 0)
    initialize_siglist ();
#endif /* !HAVE_SYS_SIGLIST && !HAVE_UNDER_SYS_SIGLIST && !HAVE_STRSIGNAL */
}

/* A structure describing a signal that terminates the shell if not
   caught.  The orig_handler member is present so children can reset
   these signals back to their original handlers. */
                
                
                              
                    
                   
  

                                          

/* The list of signals that would terminate the shell if not caught.
   We catch them so that the shell can run its EXIT trap and clean up. */
                                               
             
                             
      

             
                             
      

             
                               
      

              
                                 
      

             
                                
      

                
                                
      

             
                             
      

             
                                
      

             
                                
      

              
                                 
      

             
                                
      

              
                              
      

              
                              
      

              
                              
      

                                                                         
                                 
              
                                 
      

              
                                 
      

                
                                
      

     
              
                              
      
      

              
                              
      

              
                              
      

              
                              
      
  

#define TERMSIGS_LENGTH (sizeof (terminating_signals) / sizeof (struct termsig))

#define XSIG(x) (terminating_signals[x].signum)
#define XHANDLER(x) (terminating_signals[x].orig_handler)
#define XSAFLAGS(x) (terminating_signals[x].orig_flags)
#define XCOREDUMP(x) (terminating_signals[x].core_dump)

                                    

/* Initialize signals that will terminate the shell to do some
   unwind protection.  For non-interactive shells, we only call
   this when a trap is defined for EXIT (0) or when trap is run
   to display signal dispositions. */
void
Bash::initialize_terminating_signals (void)
{
   int i;
#if defined (HAVE_POSIX_SIGNALS)
  struct sigaction act, oact;
#endif

  if (termsigs_initialized)
    return;

  /* The following code is to avoid an expensive call to
     set_signal_handler () for each terminating_signals.  Fortunately,
     this is possible in Posix.  Unfortunately, we have to call signal ()
     on non-Posix systems for each signal in terminating_signals. */
#if defined (HAVE_POSIX_SIGNALS)
  act.sa_handler = bash_tramp_termsig;
  act.sa_flags = 0;
  sigemptyset (&act.sa_mask);
  sigemptyset (&oact.sa_mask);
  for (i = 0; i < TERMSIGS_LENGTH; i++)
    sigaddset (&act.sa_mask, XSIG (i));
  for (i = 0; i < TERMSIGS_LENGTH; i++)
    {
      /* If we've already trapped it, don't do anything. */
      if (signal_is_trapped (XSIG (i)))
	continue;
      if (signal_is_async_ignored (XSIG (i)))
	continue;

      sigaction (XSIG (i), &act, &oact);
      XHANDLER(i) = oact.sa_handler;
      XSAFLAGS(i) = oact.sa_flags;

#if 0
      set_original_signal (XSIG(i), XHANDLER(i));	/* optimization */
#else
      set_original_signal (XSIG(i), act.sa_handler);	/* optimization */
#endif

      /* Don't do anything with signals that are ignored at shell entry
	 if the shell is not interactive. */
      /* XXX - should we do this for interactive shells, too? */
      if (interactive_shell == 0 && XHANDLER (i) == SIG_IGN)
	{
	  sigaction (XSIG (i), &oact, &act);
	  set_signal_hard_ignored (XSIG (i));
	}
#if defined (SIGPROF) && !defined (_MINIX)
      if (XSIG (i) == SIGPROF && XHANDLER (i) != SIG_DFL && XHANDLER (i) != SIG_IGN)
	sigaction (XSIG (i), &oact, (struct sigaction *)NULL);
#endif /* SIGPROF && !_MINIX */
    }
#else /* !HAVE_POSIX_SIGNALS */

  for (i = 0; i < TERMSIGS_LENGTH; i++)
    {
      /* If we've already trapped it, don't do anything. */
      if (signal_is_trapped (XSIG (i)))
	continue;

      XHANDLER(i) = signal (XSIG (i), bash_tramp_termsig);
      XSAFLAGS(i) = 0;
      /* Don't do anything with signals that are ignored at shell entry
	 if the shell is not interactive. */
      /* XXX - should we do this for interactive shells, too? */
      if (interactive_shell == 0 && XHANDLER (i) == SIG_IGN)
	{
	  signal (XSIG (i), SIG_IGN);
	  set_signal_hard_ignored (XSIG (i));
	}
#ifdef SIGPROF
      if (XSIG (i) == SIGPROF && XHANDLER (i) != SIG_DFL && XHANDLER (i) != SIG_IGN)
	signal (XSIG (i), XHANDLER (i));
#endif
    }

#endif /* !HAVE_POSIX_SIGNALS */

  termsigs_initialized = 1;
}

       void
Bash::initialize_shell_signals (void)
{
  if (interactive)
    initialize_terminating_signals ();

  /* All shells use the signal mask they inherit, and pass it along
     to child processes.  Children will never block SIGCHLD, though. */
  sigemptyset (&top_level_mask);
  sigprocmask (SIG_BLOCK, (sigset_t *)NULL, &top_level_mask);
#  if defined (SIGCHLD)
  if (sigismember (&top_level_mask, SIGCHLD))
    {
      sigdelset (&top_level_mask, SIGCHLD);
      sigprocmask (SIG_SETMASK, &top_level_mask, (sigset_t *)NULL);
    }
#  endif

  /* And, some signals that are specifically ignored by the shell. */
  set_signal_handler (SIGQUIT, SIG_IGN);

  if (interactive)
    {
      set_signal_handler (SIGINT, bash_tramp_sigint);
      get_original_signal (SIGTERM);
      set_signal_handler (SIGTERM, SIG_IGN);
    }
}

void
Bash::reset_terminating_signals (void)
{
   int i;
#if defined (HAVE_POSIX_SIGNALS)
  struct sigaction act;
#endif

  if (termsigs_initialized == 0)
    return;

#if defined (HAVE_POSIX_SIGNALS)
  act.sa_flags = 0;
  sigemptyset (&act.sa_mask);
  for (i = 0; i < TERMSIGS_LENGTH; i++)
    {
      /* Skip a signal if it's trapped or handled specially, because the
	 trap code will restore the correct value. */
      if (signal_is_trapped (XSIG (i)) || signal_is_special (XSIG (i)))
	continue;

      act.sa_handler = XHANDLER (i);
      act.sa_flags = XSAFLAGS (i);
      sigaction (XSIG (i), &act, (struct sigaction *) NULL);
    }
#else /* !HAVE_POSIX_SIGNALS */
  for (i = 0; i < TERMSIGS_LENGTH; i++)
    {
      if (signal_is_trapped (XSIG (i)) || signal_is_special (XSIG (i)))
	continue;

      signal (XSIG (i), XHANDLER (i));
    }
#endif /* !HAVE_POSIX_SIGNALS */

  termsigs_initialized = 0;
}
#undef XHANDLER

/* Run some of the cleanups that should be performed when we run
   jump_to_top_level from a builtin command context.  XXX - might want to
   also call reset_parser here. */
void
Bash::top_level_cleanup (void)
{
  /* Clean up string parser environment. */
  while (parse_and_execute_level)
    parse_and_execute_cleanup (-1);

#if defined (PROCESS_SUBSTITUTION)
  unlink_fifo_list ();
#endif /* PROCESS_SUBSTITUTION */

  run_unwind_protects ();
  loop_level = continuing = breaking = funcnest = 0;
  interrupt_execution = retain_fifos = executing_funsub = 0;
  comsub_ignore_return = return_catch_flag = wait_intr_flag = 0;
  variable_context = 0;		/* XXX */
}

/* What to do when we've been interrupted, and it is safe to handle it. */
void
Bash::throw_to_top_level (void)
{
  int print_newline = 0;

  if (interrupt_state)
    {
      if (last_command_exit_value < 128)
	last_command_exit_value = 128 + SIGINT;
      set_pipestatus_from_exit (last_command_exit_value);
      print_newline = 1;
      DELINTERRUPT;
    }

  if (interrupt_state)
    return;

  last_command_exit_signal = (last_command_exit_value > 128) ?
				(last_command_exit_value - 128) : 0;
  last_command_exit_value |= 128;
  set_pipestatus_from_exit (last_command_exit_value);

  /* Run any traps set on SIGINT, mostly for interactive shells */
  if (signal_is_trapped (SIGINT) && signal_is_pending (SIGINT))
    run_interrupt_trap (1);

  /* Clean up string parser environment. */
  while (parse_and_execute_level)
    parse_and_execute_cleanup (-1);

  if (running_trap > 0)
    {
      run_trap_cleanup (running_trap - 1);
      running_trap = 0;
    }

  /* This needs to stay because jobs.c:make_child() uses it without resetting
     the signal mask. */
  restore_sigmask ();  

  reset_parser ();


#if defined (PROCESS_SUBSTITUTION)
  unlink_fifo_list ();
#endif /* PROCESS_SUBSTITUTION */

  run_unwind_protects ();
  loop_level = continuing = breaking = funcnest = 0;
  interrupt_execution = retain_fifos = executing_funsub = 0;
  comsub_ignore_return = return_catch_flag = wait_intr_flag = 0;
  variable_context = 0;

  executing = parsing_command = 0;

  if (interactive && print_newline)
    {
      fflush (sh_stdout);
      fprintf (sh_stderr, "\n");
      fflush (sh_stderr);
    }

  /* An interrupted `wait' command in a script does not exit the script. */
  if (interactive || (interactive_shell && !shell_initialized) ||
      (print_newline && signal_is_trapped (SIGINT)))
    jump_to_top_level (DISCARD);
  else
    jump_to_top_level (EXITPROG);
}

/* This is just here to isolate the longjmp calls. */
void
Bash::jump_to_top_level (int value)
{
  sh_longjmp (top_level, value);
}

void
Bash::restore_sigmask (void)
{
  sigprocmask (SIG_SETMASK, &top_level_mask, (sigset_t *)NULL);
}

                                

sighandler
Bash::termsig_sighandler (int sig)
{
  /* If we get called twice with the same signal before handling it,
     terminate right away. */
  if (
#ifdef SIGHUP
    sig != SIGHUP &&
#endif
#ifdef SIGINT
    sig != SIGINT &&
#endif
#ifdef SIGDANGER
    sig != SIGDANGER &&
#endif
#ifdef SIGPIPE
    sig != SIGPIPE &&
#endif
#ifdef SIGALRM
    sig != SIGALRM &&
#endif
#ifdef SIGTERM
    sig != SIGTERM &&
#endif
#ifdef SIGXCPU
    sig != SIGXCPU &&
#endif
#ifdef SIGXFSZ
    sig != SIGXFSZ &&
#endif
#ifdef SIGVTALRM
    sig != SIGVTALRM &&
#endif
#ifdef SIGLOST
    sig != SIGLOST &&
#endif
#ifdef SIGUSR1
    sig != SIGUSR1 &&
#endif
#ifdef SIGUSR2
   sig != SIGUSR2 &&
#endif
   sig == terminating_signal)
    terminate_immediately = 1;

  /* If we are currently handling a terminating signal, we have a couple of
     choices here. We can ignore this second terminating signal and let the
     shell exit from the first one, or we can exit immediately by killing
     the shell with this signal. This code implements the latter; to implement
     the former, replace the kill_shell(sig) with return. */
  if (handling_termsig)
    kill_shell (sig);		/* just short-circuit now */

  terminating_signal = sig;

  if (terminate_immediately)
    {
      terminate_immediately = 0;
      termsig_handler (sig);
    }


  SIGRETURN (0);
}

void
Bash::termsig_handler (int sig)
{
  /* Simple semaphore to keep this function from being executed multiple
     times.  Since we no longer are running as a signal handler, we don't
     block multiple occurrences of the terminating signals while running. */
  if (handling_termsig)
    return;

  handling_termsig = terminating_signal;	/* for termsig_sighandler */
  terminating_signal = 0;	/* keep macro from re-testing true. */

  if (sig == SIGPIPE && builtin_catch_sigpipe)
    sigpipe_handler (sig);

  /* I don't believe this condition ever tests true. */
  if (sig == SIGINT && signal_is_trapped (SIGINT))
    run_interrupt_trap (0);


  if (this_shell_builtin == &Bash::read_builtin)
    read_tty_cleanup ();

  if (sig == SIGHUP && (interactive || (subshell_environment & (SUBSHELL_COMSUB|SUBSHELL_PROCSUB))))
    hangup_all_jobs ();

#if defined (PROCESS_SUBSTITUTION)
  unlink_all_fifos ();
  procsub_clear ();
#endif /* PROCESS_SUBSTITUTION */

  /* Reset execution context */
  loop_level = continuing = breaking = funcnest = 0;
  interrupt_execution = retain_fifos = executing_funsub = 0;
  comsub_ignore_return = return_catch_flag = wait_intr_flag = 0;

  /* Don't run the exit trap if we're supposed to be ignoring traps in a
     subshell environment. */
  if ((subshell_environment & SUBSHELL_IGNTRAP) == 0)
    run_exit_trap ();	/* XXX - run exit trap possibly in signal context? */

  kill_shell (sig);
}

       void
Bash::kill_shell (int sig)
{
  int i, core;
  sigset_t mask;

  /* We don't change the set of blocked signals. If a user starts the shell
     with a terminating signal blocked, we won't get here (and if by some
     magic chance we do, we'll exit below). What we do is to restore the
     top-level signal mask, in case this is called from a terminating signal
     handler context, in which case the signal is blocked. */
  restore_sigmask ();

  set_signal_handler (sig, SIG_DFL);

  kill (getpid (), sig);

  if (dollar_dollar_pid != 1)
    sh_exit (128+sig);		/* just in case the kill fails? */

  /* We get here only under extraordinarily rare circumstances. */

  /* We are PID 1, and the kill above failed to kill the process. We assume
     this means that we are running as an init process in a pid namespace
     on Linux. In this case, we can't send ourselves a fatal signal, so we
     determine whether or not we should have generated a core dump with the
     kill call and attempt to trick the kernel into generating one if
     necessary. */
  sigprocmask (SIG_SETMASK, (sigset_t *)NULL, &mask);
  for (i = core = 0; i < TERMSIGS_LENGTH; i++)
    {
      set_signal_handler (XSIG (i), SIG_DFL);
      sigdelset (&mask, XSIG (i));
      if (sig == XSIG (i))
	core = XCOREDUMP (i);
    }
  sigprocmask (SIG_SETMASK, &mask, (sigset_t *)NULL);

  if (core)
    *((volatile unsigned long *) NULL) = 0xdead0000 + sig;	/* SIGSEGV */

  sh_exit (128+sig);
}
#undef XSIG

/* What we really do when SIGINT occurs. */
sighandler
Bash::sigint_sighandler (int sig)
{
#if defined (MUST_REINSTALL_SIGHANDLERS)
  signal (sig, bash_tramp_sigint);
#endif

  /* interrupt_state needs to be set for the stack of interrupts to work
     right.  Should it be set unconditionally? */
  if (interrupt_state == 0)
    ADDINTERRUPT;

  /* Allow an interactive wait to be interrupted.  wait_intr_flag is only set during
     the execution of the wait builtin and when wait_intr_buf is valid. */
  if (wait_intr_flag)
    {
      last_command_exit_value = 128 + sig;
      set_pipestatus_from_exit (last_command_exit_value);
      wait_signal_received = sig;
      SIGRETURN (0);
    }

  /* In interactive shells, we will get here instead of trap_handler() so
     note that we have a trap pending. */
  if (signal_is_trapped (sig))
    set_trap_state (sig);

  /* This is no longer used, but this code block remains as a reminder. */
  if (interrupt_immediately)
    {
      interrupt_immediately = 0;
      set_exit_status (128 + sig);
      throw_to_top_level ();
    }


  SIGRETURN (0);
}

sighandler
Bash::sigterm_sighandler (int sig)
{
  sigterm_received = 1;		/* XXX - counter? */
  SIGRETURN (0);
}

void
Bash::sigpipe_handler (int sig)
{
  handling_termsig = 0;
  builtin_catch_sigpipe = 0;
  last_command_exit_value = 128 + sig;
  throw_to_top_level ();
}  

/* Signal functions used by the rest of the code. */
#if !defined (HAVE_POSIX_SIGNALS)

/* Perform OPERATION on NEWSET, perhaps leaving information in OLDSET. */
sigprocmask (int operation, int *newset, int *oldset)
{
  int old, newp;

  if (newset)
    newp = *newset;
  else
    newp = 0;

  switch (operation)
    {
    case SIG_BLOCK:
      old = sigblock (newp);
      break;

    case SIG_SETMASK:
      old = sigsetmask (newp);
      break;

    default:
      internal_error (_("sigprocmask: %d: invalid operation"), operation);
    }

  if (oldset)
    *oldset = old;
}

#else

#if !defined (SA_INTERRUPT)
#  define SA_INTERRUPT 0
#endif

#if !defined (SA_RESTART)
#  define SA_RESTART 0
#endif

SigHandler *
Bash::set_signal_handler (int sig, SigHandler *handler)
{
  struct sigaction act, oact;

  act.sa_handler = handler;
  act.sa_flags = 0;

  /* XXX - bash-4.2 */
  /* We don't want a child death to interrupt interruptible system calls, even
     if we take the time to reap children */
#if defined (SIGCHLD)
  if (sig == SIGCHLD)
    act.sa_flags |= SA_RESTART;		/* XXX */
#endif
  /* Let's see if we can keep SIGWINCH from interrupting interruptible system
     calls, like openat (sh_cwd_fd, 2)/read(2)/write(2) */
#if defined (SIGWINCH)
  if (sig == SIGWINCH)
    act.sa_flags |= SA_RESTART;		/* XXX */
#endif
  /* If we're installing a SIGTERM handler for interactive shells, we want
     it to be as close to SIG_IGN as possible. */
  if (sig == SIGTERM && handler == bash_tramp_sigterm)
    act.sa_flags |= SA_RESTART;		/* XXX */

  sigemptyset (&act.sa_mask);
  sigemptyset (&oact.sa_mask);
  if (sigaction (sig, &act, &oact) == 0)
    return (oact.sa_handler);
  else
    return (SIG_DFL);
}
#endif /* HAVE_POSIX_SIGNALS */
