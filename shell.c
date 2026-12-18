/* shell.c -- GNU's idea of the POSIX shell specification. */

/* Copyright (C) 1987-2025 Free Software Foundation, Inc.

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

/*
  Birthdate:
  Sunday, January 10th, 1988.
  Initial author: Brian Fox
*/
#define INSTALL_DEBUG_MODE

#include "bash_class.h"

#include "bashtypes.h"
#if !defined (_MINIX) && defined (HAVE_SYS_FILE_H)
#  include <sys/file.h>
#endif
#include "posixstat.h"
#include "posixtime.h"
#include "bashansi.h"
#include <stdio.h>
#include <signal.h>
#include <sys/eventfd.h>
#include <errno.h>
#include "filecntl.h"
#if defined (HAVE_PWD_H)
#  include <pwd.h>
#endif

#if defined (HAVE_UNISTD_H)
#  include <unistd.h>
#endif

#include "bashintl.h"

#define NEED_SH_SETLINEBUF_DECL		/* used in externs.h */

#include "shell.h"
#include "parser.h"
#include "flags.h"
#include "trap.h"
#include "builtins.h"
#include "builtins/common.h"

#include "jobs.h"

#include "input.h"
#include "execute_cmd.h"
#include "findcmd.h"

#include <tilde/tilde.h>
#include <glob/strmatch.h>

#if defined (__OPENNT)
#  include <opennt/opennt.h>
#endif

#if !defined (HAVE_GETPW_DECLS)
extern struct passwd *getpwuid (uid_t);
#endif /* !HAVE_GETPW_DECLS */

#if !defined (errno)
extern int errno;
#endif

#if defined (NO_MAIN_ENV_ARG)
extern char **environ;	/* used if no third argument to main() */
#endif

/* Non-zero means that this shell has already been run; i.e. you should
   call shell_reinitialize () if you need to start afresh. */
                          
                              

                                          

/* Information about the current user. */
                               
 
                                  
                                  
                                          
  

/* The current host's name. */
                                       

/* Non-zero means that this shell is a login shell.
   Specifically:
   0 = not login shell.
   1 = login shell from getty (or equivalent fake out)
  -1 = login shell from "--login" (or -l) flag.
  -2 = both from getty, and from flag.
 */
                    

/* Non-zero if this shell is being run by `su'. */
                 

/* Non-zero means that at this moment, the shell is interactive.  In
   general, this means that the shell is at this moment reading input
   from the keyboard. */
                    

/* Non-zero means that the shell was started as an interactive shell. */
                          

/* Non-zero means to send a SIGHUP to all jobs when an interactive login
   shell exits. */
                    

/* Non-zero means to list status of running and stopped jobs at shell exit */
                           

/* Non-zero means to change to a directory name supplied as a command name */
               

/* Tells what state the shell was in when it started:
	0 = non-interactive shell script
	1 = interactive
	2 = -c command
	3 = wordexp evaluation
   This is a superset of the information provided by interactive_shell.
*/
                      
                             

                                  

/* Special debugging helper. */
                              

/* The environment that the shell passes to other commands. */
                         

/* Non-zero when we are parsing a command, managed by parse_command/parse_comsub */
                        

/* Non-zero when we are executing a top-level command. */
                  

/* The number of commands executed so far. */
                               

/* Non-zero is the recursion depth for commands. */
                          

/* The name of this shell, as taken from argv[0]. */
                                

/* time in seconds when the shell was started */
                        
                          

/* Do we have /dev/fd? */
#ifdef HAVE_DEV_FD
                             
#else
int have_devfd = 0;
#endif

/* The name of the .(shell)rc file, DEFAULT_BASHRC is sourced by default */
                         

/* Non-zero means to act more like the Bourne shell on startup. */
                       

/* Non-zero if we have already expanded and sourced $ENV. */
                       

/* Is this shell running setuid? */
                          

/* Values for the long-winded argument names. */
                     			/* Do debugging things. */
                 			/* Don't execute ~/.bashrc */
                      			/* Don't execute .profile */
                      			/* Display interesting version info. */
                            		/* Make this shell be a `-bash' shell. */
                             		/* --help option */

                       		/* In debugging mode with --debugger */
/* --noediting is still accepted (callers such as dario-agent pass it); there
   is no line editing, so it has no effect. */
                           
#if defined (TRANSLATABLE_STRINGS)
                              	/* Dump strings in $"...", don't execute. */
                    		/* Dump strings in $"..." in po format */
#endif
                     		/* Do word expansion only */
                       		/* No command substitution with --wordexp */

                          	/* pretty-print a shell script */

#if defined (STRICT_POSIX)
int posixly_correct = 1;	/* Non-zero means posix.2 superset. */
#else
                        	/* Non-zero means posix.2 superset. */
#endif

/* Some long-winded argument names.  These are obviously new. */
#define Int 1
#define Charp 2
                     
                   
           
                 
                    
                 
                                             
                      
                                                     
      
                                  
                                                             
                                                                    
      
                                                    
                                                   
                                                    
                                                       
                                                  
                                        
                                                   
                                                            
                            
                                                      
      
                                                
                              
                                                   
      
                                                  
                                                
                            
                                                  
      
                                                
  

/* These are extern so execute_simple_command can set them, and then
   longjmp back to main to execute a shell script, instead of calling
   main () again and resulting in indefinite, possibly fatal, stack
   growth. */
                             
                  
                     
                     

                 

/* The file descriptor from which the shell is reading input. */
                                

/* The following two variables are not static so they can show up in $-. */
                    		/* -s flag supplied */
                         	/* -c flag supplied */

/* This variable is not static so it can be bound to $BASH_EXECUTION_STRING */
                               	/* argument to -c option */
                             	/* shell script */

                                   

                           

                                     
                                        

                                                  
                                                   
                                              

                                  

                                             
                                   

                                      
                                        
                                       
                                     
                                      
                                  
                                    
#if defined (WORDEXP_OPTION)
static int run_wordexp (char *);
#endif

                         

                                    
                                       
                                           

                                    
                                    
                                      

                                           

#ifdef __CYGWIN__
static void
_cygwin32_check_tmp (void)
{
  struct stat sb;

  if (sh_fstatat (sh_cwd_fd, "/tmp", &sb, 0) < 0)
    internal_warning (_("could not find /tmp, please create!"));
  else
    {
      if (S_ISDIR (sb.st_mode) == 0)
	internal_warning (_("/tmp must be a valid directory name"));
    }
}
#endif /* __CYGWIN__ */

#if defined (NO_MAIN_ENV_ARG)
/* systems without third argument to main() */
int
Bash::main (int argc, char **argv)
#else /* !NO_MAIN_ENV_ARG */
/* stage 6: the instance's exit boundary (DESIGN.md 6, exit row).  sh_exit
   longjmps to sh_exit_jmp and main returns the status; the shell never
   calls exit() (a forked child inherits the boundary and returns from its
   copy of main the same way). */
int
Bash::main (int argc, char **argv, char **env)
{
  if (setjmp_nosigs (sh_exit_jmp) != 0)
    {
      return (sh_exit_status);
    }
  int r = run_main (argc, argv, env);
  return (r);
}

int
Bash::run_main (int argc, char **argv, char **env)
#endif /* !NO_MAIN_ENV_ARG */
{
   int i;
  init_syntaxtab ();
  builtins_table_setup ();
  sh_launch_env = env;
  init_stdio ();
  init_cwd ();
  init_ids ();
  init_umask ();
  init_rlimits ();
  init_tz ();
  init_events ();
  int code, old_errexit_flag;
#if defined (RESTRICTED_SHELL)
  int saverst;
#endif
  volatile int locally_skip_execution;
  volatile int arg_index, top_level_arg_index;
#if defined (__OPENNT) || defined (__MVS__)
  char **env;

  env = environ;
#endif /* __OPENNT || __MVS__ */

  USE_VAR(argc);
  USE_VAR(argv);
  USE_VAR(env);
  USE_VAR(code);
  USE_VAR(old_errexit_flag);
#if defined (RESTRICTED_SHELL)
  USE_VAR(saverst);
#endif

  /* Catch early SIGINTs. */
  code = setjmp_nosigs (top_level);
  if (code)
    sh_exit (2);

  xtrace_init ();

  check_dev_tty ();

#ifdef __CYGWIN__
  _cygwin32_check_tmp ();
#endif /* __CYGWIN__ */

  /* Wait forever if we are debugging a login shell. */
  while (debugging_login_shell) fsleep (3, 0);

  set_default_locale ();

  running_setuid = uidget ();

  if (getenv ("POSIXLY_CORRECT") || getenv ("POSIX_PEDANTIC"))
    posixly_correct = 1;

#if defined (USE_GNU_MALLOC_LIBRARY)
  mcheck (programming_error, (void (*) ())0);
#endif /* USE_GNU_MALLOC_LIBRARY */

  if (setjmp_sigs (subshell_top_level))
    {
      argc = subshell_argc;
      argv = subshell_argv;
      env = subshell_envp;
      sourced_env = 0;
    }

  shell_reinitialized = 0;

  /* Initialize `local' variables for all `invocations' of main (). */
  arg_index = 1;
  if (arg_index > argc)
    arg_index = argc;
  command_execution_string = shell_script_filename = NULL;
  want_pending_command = locally_skip_execution = read_from_stdin = 0;
  default_input = sh_stdin;
  default_buffered_input = -1;

  /* Fix for the `infinite process creation' bug when running shell scripts
     from startup files on System V. */
  login_shell = make_login_shell = su_shell = 0;

  /* If this shell has already been run, then reinitialize it to a
     vanilla state. */
  if (shell_initialized || shell_name)
    {
      /* Make sure that we do not infinitely recurse as a login shell. */
      if (*shell_name == '-')
	shell_name++;

      shell_reinitialize ();
      if (setjmp_nosigs (top_level))
	sh_exit (2);
    }

  shell_environment = env;
  set_shell_name (argv[0]);

  gettimeofday (&shellstart, 0);
  shell_start_time = shellstart.tv_sec;

  /* Parse argument flags from the input line. */

  /* Find full word arguments first. */
  arg_index = parse_long_options (argv, arg_index, argc);
  
  if (want_initial_help)
    {
      show_shell_usage (sh_stdout, 1);
      sh_exit (EXECUTION_SUCCESS);
    }

  if (do_version)
    {
      show_shell_version (1);
      sh_exit (EXECUTION_SUCCESS);
    }

  echo_input_at_read = verbose_flag;	/* --verbose given */

  /* All done with full word options; do standard shell option parsing.*/
  this_command_name = shell_name;	/* for error reporting */
  arg_index = parse_shell_options (argv, arg_index, argc);

  /* If user supplied the "--login" (or -l) flag, then set and invert
     LOGIN_SHELL. */
  if (make_login_shell)
    {
      login_shell++;
      login_shell = -login_shell;
    }

  set_login_shell ((char *)"login_shell", login_shell != 0);

#if defined (TRANSLATABLE_STRINGS)
  if (dump_po_strings)
    dump_translatable_strings = 1;

  if (dump_translatable_strings)
    read_but_dont_execute = 1;
#endif

  if (running_setuid && privileged_mode == 0)
    disable_priv_mode ();

  /* Need to get the argument to a -c option processed in the
     above loop.  The next arg is a command to execute, and the
     following args are $0...$n respectively. */
  if (want_pending_command)
    {
      command_execution_string = argv[arg_index];
      if (command_execution_string == 0)
	{
	  report_error (_("%s: option requires an argument"), "-c");
	  sh_exit (EX_BADUSAGE);
	}
      arg_index++;
    }
  this_command_name = NULL;

  /* First, let the outside world know about our interactive status.
     A shell is interactive if the `-i' flag was given, or if all of
     the following conditions are met:
	no -c command
	no arguments remaining or the -s flag given
	standard input is a terminal
	standard error is a terminal
     Refer to Posix.2, the description of the `sh' utility. */

  if (forced_interactive ||		/* -i flag */
      (!command_execution_string &&	/* No -c command and ... */
       wordexp_only == 0 &&		/* No --wordexp and ... */
       ((arg_index == argc) ||		/*   no remaining args or... */
	read_from_stdin) &&		/*   -s flag with args, and */
       isatty (fileno (sh_stdin)) &&	/* Input is a terminal and */
       isatty (fileno (sh_stderr))))	/* error output is a terminal. */
    init_interactive ();
  else
    init_noninteractive ();

  /*
   * Some systems have the bad habit of starting login shells with lots of open
   * file descriptors.  For instance, most systems that have picked up the
   * pre-4.0 Sun YP code leave a file descriptor open each time you call one
   * of the getpw* functions, and it's set to be open across execs.  That
   * means one for login, one for xterm, one for shelltool, etc.  There are
   * also systems that open persistent FDs to other agents or files as part
   * of process startup; these need to be set to be close-on-exec.
   */
  if (login_shell && interactive_shell)
    {
      for (i = 3; i < 20; i++)
	SET_CLOSE_ON_EXEC (i);
    }

  /* If we're in a strict Posix.2 mode, turn on interactive comments,
     alias expansion in non-interactive shells, and other Posix.2 things. */
  if (posixly_correct)
    {
      bind_variable ("POSIXLY_CORRECT", "y", 0);
      sv_strict_posix ("POSIXLY_CORRECT");
    }

  /* Now we run the shopt_alist and process the options. */
  if (shopt_alist)
    run_shopt_alist ();

  /* From here on in, the shell must be a normal functioning shell.
     Variables from the environment are expected to be set, etc. */
  shell_initialize ();

  set_default_lang ();
  set_default_locale_vars ();

  top_level_arg_index = arg_index;
  old_errexit_flag = exit_immediately_on_error;

  /* Give this shell a place to longjmp to before executing the
     startup files.  This allows users to press C-c to abort the
     lengthy startup. */
  code = setjmp_sigs (top_level);
  if (code)
    {
      if (code == EXITPROG || code == ERREXIT || code == EXITBLTIN)
	exit_shell (last_command_exit_value);
      else
	{
	  /* Reset value of `set -e', since it's turned off before running
	     the startup files. */
	  exit_immediately_on_error += old_errexit_flag;
	  locally_skip_execution++;
	}
    }

  arg_index = top_level_arg_index;

  /* Execute the start-up scripts. */

  if (interactive_shell == 0)
    {
      unbind_variable ("PS1");
      unbind_variable ("PS2");
      interactive = 0;
#if 0
      /* This has already been done by init_noninteractive */
      expand_aliases = posixly_correct;
#endif
    }
  else
    {
      change_flag ('i', FLAG_ON);
      interactive = 1;
      if (forced_interactive == 0)
	read_but_dont_execute = 0;
    }

#if defined (RESTRICTED_SHELL)
  /* Set restricted_shell based on whether the basename of $0 indicates that
     the shell should be restricted or if the `-r' option was supplied at
     startup. */
  restricted_shell = shell_is_restricted (shell_name);

  /* If the `-r' option is supplied at invocation, make sure that the shell
     is not in restricted mode when running the startup files. */
  saverst = restricted;
  restricted = 0;
#endif

  /* Set positional parameters before running startup files. top_level_arg_index
     holds the index of the current argument before setting the positional
     parameters, so any changes performed in the startup files won't affect
     later option processing. */
  if (wordexp_only)
    ;			/* nothing yet */
  else if (command_execution_string)
    arg_index = bind_args (argv, arg_index, argc, 0);	/* $0 ... $n */
  else if (arg_index != argc && read_from_stdin == 0)
    {
      shell_script_filename = argv[arg_index++];
      arg_index = bind_args (argv, arg_index, argc, 1);	/* $1 ... $n */
    }
  else
    arg_index = bind_args (argv, arg_index, argc, 1);	/* $1 ... $n */

  /* The startup files are run with `set -e' temporarily disabled. */
  ssh_reading_startup_files = 0;		/* paranoia */
  if (locally_skip_execution == 0 && running_setuid == 0)
    {
      char *t;

      old_errexit_flag = exit_immediately_on_error;
      exit_immediately_on_error = 0;

      /* Temporarily set $0 while running startup files, then restore it so
	 we get better error messages when trying to open script files. */
      if (shell_script_filename)
	{
	  t = dollar_vars[0];
	  dollar_vars[0] = exec_argv0 ? savestring (exec_argv0) : savestring (shell_script_filename);
	}
      run_startup_files ();
      if (shell_script_filename)
	{
	  free (dollar_vars[0]);
	  dollar_vars[0] = t;
	}
      exit_immediately_on_error += old_errexit_flag;
    }

  /* If we are invoked as `sh', turn on Posix mode. */
  if (act_like_sh)
    {
      bind_variable ("POSIXLY_CORRECT", "y", 0);
      sv_strict_posix ("POSIXLY_CORRECT");
    }

#if defined (RESTRICTED_SHELL)
  /* Turn on the restrictions after executing the startup files.  This
     means that `bash -r' or `set -r' invoked from a startup file will
     turn on the restrictions after the startup files are executed. */
  restricted = saverst || restricted;
  if (shell_reinitialized == 0)
    maybe_make_restricted (shell_name);
#endif /* RESTRICTED_SHELL */

#if defined (WORDEXP_OPTION)
  if (wordexp_only)
    {
      startup_state = 3;
      last_command_exit_value = run_wordexp (argv[top_level_arg_index]);
      exit_shell (last_command_exit_value);
    }
#endif

  cmd_init ();		/* initialize the command object caches */
  uwp_init ();

  if (command_execution_string)
    {
      startup_state = 2;

      if (debugging_mode)
	start_debugger ();

#if defined (ONESHOT)
      executing = shell_initialized = 1;
      run_one_command (command_execution_string);
      exit_shell (last_command_exit_value);
#else /* ONESHOT */
      with_input_from_string (command_execution_string, "-c");
      goto read_and_execute;
#endif /* !ONESHOT */
    }

  /* Get possible input filename and set up default_buffered_input or
     default_input as appropriate. */
  if (shell_script_filename)
    open_shell_script (shell_script_filename);
  else if (interactive == 0)
    {
      /* In this mode, bash is reading a script from stdin, which is a
	 pipe or redirected file. */
      default_buffered_input = fileno (sh_stdin);	/* == 0 */
      read_from_stdin = 1;
    }
  else if (top_level_arg_index == argc)		/* arg index before startup files */
    /* "If there are no operands and the -c option is not specified, the -s
       option shall be assumed." */
    read_from_stdin = 1;

  set_bash_input ();

  if (debugging_mode && locally_skip_execution == 0 && running_setuid == 0 && (reading_shell_script || interactive_shell == 0))
    start_debugger ();

#if !defined (ONESHOT)
 read_and_execute:
#endif /* !ONESHOT */

  shell_initialized = 1;

  if (pretty_print_mode && interactive_shell)
    {
      internal_warning (_("pretty-printing mode ignored in interactive shells"));
      pretty_print_mode = 0;
    }
  if (pretty_print_mode)
    exit_shell (pretty_print_loop ());

  /* Read commands until exit condition. */
  reader_loop ();
  exit_shell (last_command_exit_value);
}

       int
Bash::parse_long_options (char **argv, int arg_start, int arg_end)
{
  int arg_index, longarg, i;
  char *arg_string;

  arg_index = arg_start;
  while ((arg_index != arg_end) && (arg_string = argv[arg_index]) &&
	 (*arg_string == '-'))
    {
      longarg = 0;

      /* Make --login equivalent to -login. */
      if (arg_string[1] == '-' && arg_string[2])
	{
	  longarg = 1;
	  arg_string++;
	}

      for (i = 0; long_args[i].name; i++)
	{
	  if (STREQ (arg_string + 1, long_args[i].name))
	    {
	      if (long_args[i].type == Int)
		*long_args[i].int_value = 1;
	      else if (argv[++arg_index] == 0)
		{
		  report_error (_("%s: option requires an argument"), long_args[i].name);
		  sh_exit (EX_BADUSAGE);
		}
	      else
		*long_args[i].char_value = argv[arg_index];

	      break;
	    }
	}
      if (long_args[i].name == 0)
	{
	  if (longarg)
	    {
	      report_error (_("%s: invalid option"), argv[arg_index]);
	      show_shell_usage (sh_stderr, 0);
	      sh_exit (EX_BADUSAGE);
	    }
	  break;		/* No such argument.  Maybe flag arg. */
	}

      arg_index++;
    }

  return (arg_index);
}

       int
Bash::parse_shell_options (char **argv, int arg_start, int arg_end)
{
  int arg_index;
  int arg_character, on_or_off, next_arg, i;
  char *o_option, *arg_string;

  arg_index = arg_start;
  while (arg_index != arg_end && (arg_string = argv[arg_index]) &&
	 (*arg_string == '-' || *arg_string == '+'))
    {
      /* There are flag arguments, so parse them. */
      next_arg = arg_index + 1;

      /* A single `-' signals the end of options.  From the 4.3 BSD sh.
	 An option `--' means the same thing; this is the standard
	 getopt(3) meaning. */
      if (arg_string[0] == '-' &&
	   (arg_string[1] == '\0' ||
	     (arg_string[1] == '-' && arg_string[2] == '\0')))
	return (next_arg);

      i = 1;
      on_or_off = arg_string[0];
      while (arg_character = arg_string[i++])
	{
	  switch (arg_character)
	    {
	    case 'c':
	      want_pending_command = 1;
	      break;

	    case 'l':
	      make_login_shell = 1;
	      break;

	    case 's':
	      read_from_stdin = 1;
	      break;

	    case 'o':
	      o_option = argv[next_arg];
	      if (o_option == 0)
		{
		  list_minus_o_opts (-1, (on_or_off == '-') ? 0 : 1);
		  break;
		}
	      if (set_minus_o_option (on_or_off, o_option) != EXECUTION_SUCCESS)
		sh_exit (EX_BADUSAGE);
	      next_arg++;
	      break;

	    case 'O':
	      /* Since some of these can be overridden by the normal
		 interactive/non-interactive shell initialization or
		 initializing posix mode, we save the options and process
		 them after initialization. */
	      o_option = argv[next_arg];
	      if (o_option == 0)
		{
		  shopt_listopt (o_option, (on_or_off == '-') ? 0 : 1);
		  break;
		}
	      add_shopt_to_alist (o_option, on_or_off);
	      next_arg++;
	      break;

	    case 'D':
#if defined (TRANSLATABLE_STRINGS)
	      dump_translatable_strings = 1;
#endif
	      break;

	    default:
	      if (change_flag (arg_character, on_or_off) == FLAG_ERROR)
		{
		  report_error (_("%c%c: invalid option"), on_or_off, arg_character);
		  show_shell_usage (sh_stderr, 0);
		  sh_exit (EX_BADUSAGE);
		}
	    }
	}
      /* Can't do just a simple increment anymore -- what about
	 "bash -abouo emacs ignoreeof -hP"? */
      arg_index = next_arg;
    }

  return (arg_index);
}

/* Exit the shell with status S. */
void
Bash::exit_shell (int s)
{
  fflush (sh_stdout);		/* XXX */
  fflush (sh_stderr);

  /* Clean up the terminal if we are in a state where it's been modified. */
  if (read_tty_modified ())
    read_tty_cleanup ();

  /* Do trap[0] if defined.  Allow it to override the exit status
     passed to us. */
  if (signal_is_trapped (0))
    s = run_exit_trap ();

#if defined (PROCESS_SUBSTITUTION)
  unlink_all_fifos ();
#endif /* PROCESS_SUBSTITUTION */

#if defined (COPROCESS_SUPPORT)
  coproc_flush ();
#endif

  /* If the user has run `shopt -s huponexit', hangup all jobs when we exit
     an interactive login shell.  ksh does this unconditionally. */
  if (interactive_shell && login_shell && hup_on_exit)
    hangup_all_jobs ();

  /* Always return the exit status of the last command to our parent. */
  sh_exit (s);
}

/* A wrapper for exit that (optionally) can do other things, like malloc
   statistics tracing. */
void
Bash::sh_exit (int s)
{
  /* stage 6: end the instance, not the host process (DESIGN.md 6, exit
     row): jump to the boundary installed in Bash::main, which returns s.
     No exit() is called anywhere in the shell; a forked child inherits the
     armed boundary and returns from its copy of main the same way. */
  sh_exit_status = s;
  sh_longjmp (sh_exit_jmp, 1);
}

/* Exit a subshell, which includes calling the exit trap.  We don't want to
   do any more cleanup, since a subshell is created as an exact copy of its
   parent. */
void
Bash::subshell_exit (int s)
{
  fflush (sh_stdout);
  fflush (sh_stderr);

  /* Do trap[0] if defined.  Allow it to override the exit status
     passed to us. */
  last_command_exit_value = s;
  if (signal_is_trapped (0))
    s = run_exit_trap ();

  sh_exit (s);
}

void
Bash::set_exit_status (int s)
{
  set_pipestatus_from_exit (last_command_exit_value = s);
}

/* Source the bash startup files.  If POSIXLY_CORRECT is non-zero, we obey
   the Posix.2 startup file rules:  $ENV is expanded, and if the file it
   names exists, that file is sourced.  The Posix.2 rules are in effect
   for interactive shells only. (section 4.56.5.3) */

/* Execute ~/.bashrc for most shells.  Never execute it if
   ACT_LIKE_SH is set, or if NO_RC is set.

   If the executable file "/usr/gnu/src/bash/foo" contains:

   #!/usr/gnu/bin/bash
   echo hello

   then:

	 COMMAND	    EXECUTE BASHRC
	 --------------------------------
	 bash -c foo		NO
	 bash foo		NO
	 foo			NO
	 rsh machine ls		YES (for rsh, which calls `bash -c')
	 rsh machine foo	YES (for shell started by rsh) NO (for foo!)
	 echo ls | bash		NO
	 login			NO
	 bash			YES
*/

       void

Bash::execute_env_file (char *env_file)
{
  char *fn;

  if (env_file && *env_file)
    {
      fn = expand_string_unsplit_to_string (env_file, Q_DOUBLE_QUOTES);
      if (fn && *fn)
	maybe_execute_file (fn, 1);
      FREE (fn);
    }
}

/* Execute /etc/profile and one of the personal login shell initialization files. */
       void
Bash::execute_profile_file (void)
{
  maybe_execute_file (SYS_PROFILE, 1);

  if (act_like_sh)	/* sh */
    maybe_execute_file ("~/.profile", 1);
  else if ((maybe_execute_file ("~/.bash_profile", 1) == 0) &&
	   (maybe_execute_file ("~/.bash_login", 1) == 0))	/* bash */
    maybe_execute_file ("~/.profile", 1);
}

       void
Bash::execute_bashrc_file (void)
{
#ifdef SYS_BASHRC
#  if defined (__OPENNT)
  maybe_execute_file (_prefixInstallPath(SYS_BASHRC, NULL, 0), 1);
#  else
  maybe_execute_file (SYS_BASHRC, 1);
#  endif
#endif

  if (bashrc_file)
    maybe_execute_file (bashrc_file, 1);
  else
    maybe_execute_file (DEFAULT_BASHRC, 1);
}

       void
Bash::run_startup_files (void)
{
  int sourced_login, run_by_ssh;

  /* TAG:bash-5.3 andrew.gregory.8@gmail.com 2/21/2022 */
  /* get the rshd/sshd case out of the way first. */
  if (interactive_shell == 0 && no_rc == 0 && login_shell == 0 &&
      act_like_sh == 0 && command_execution_string && shell_level < 2)
    {
#ifdef SSH_SOURCE_BASHRC
      run_by_ssh = (find_variable ("SSH_CLIENT") != (SHELL_VAR *)0) ||
		   (find_variable ("SSH2_CLIENT") != (SHELL_VAR *)0);
#else
      run_by_ssh = 0;
#endif

      ssh_reading_startup_files = 0;
      /* If we were run by sshd or we think we were run by rshd, execute
	 ~/.bashrc if we are a top-level shell. */
#if 1	/* TAG:bash-5.3 */
      if ((run_by_ssh || isnetconn (fileno (sh_stdin))) && shell_level < 2)
#else
      if (isnetconn (fileno (sh_stdin) && shell_level < 2)
#endif
	{
	  ssh_reading_startup_files = 1;
	  execute_bashrc_file ();
	  ssh_reading_startup_files = 0;
	  return;
	}
    }

  sourced_login = 0;

  /* A shell begun with the --login (or -l) flag that is not in posix mode
     runs the login shell startup files, no matter whether or not it is
     interactive.  If NON_INTERACTIVE_LOGIN_SHELLS is defined, run the
     startup files if argv[0][0] == '-' as well. */
#if defined (NON_INTERACTIVE_LOGIN_SHELLS)
  if (login_shell && posixly_correct == 0)
#else
  if (login_shell < 0 && posixly_correct == 0)
#endif
    {
      /* We don't execute .bashrc for login shells. */
      no_rc++;

      /* Execute /etc/profile and one of the personal login shell
	 initialization files. */
      if (no_profile == 0)
	execute_profile_file ();

      sourced_login = 1;
    }

  /* A non-interactive shell not named `sh' and not in posix mode reads and
     executes commands from $BASH_ENV.  If `su' starts a shell with `-c cmd'
     and `-su' as the name of the shell, we want to read the startup files.
     No other non-interactive shells read any startup files. */
  if (interactive_shell == 0 && !(su_shell && login_shell))
    {
      if (posixly_correct == 0 && act_like_sh == 0 && privileged_mode == 0 &&
	    sourced_env++ == 0)
	execute_env_file (get_string_value ("BASH_ENV"));
      return;
    }

  /* Interactive shell or `-su' shell. */
  if (posixly_correct == 0)		  /* bash, sh */
    {
      if (login_shell && sourced_login++ == 0)
	{
	  /* We don't execute .bashrc for login shells. */
	  no_rc++;

	  if (no_profile == 0)
	    execute_profile_file ();
	}

      /* bash */
      if (act_like_sh == 0 && no_rc == 0)
	execute_bashrc_file ();
      /* sh */
      else if (act_like_sh && privileged_mode == 0 && sourced_env++ == 0)
	execute_env_file (get_string_value ("ENV"));
    }
  else		/* bash --posix, sh --posix */
    {
      /* bash and sh */
      if (interactive_shell && privileged_mode == 0 && sourced_env++ == 0)
	execute_env_file (get_string_value ("ENV"));
    }
}

#if defined (RESTRICTED_SHELL)
/* Return 1 if the shell should be a restricted one based on NAME or the
   value of `restricted'.  Don't actually do anything, just return a
   boolean value. */
int
Bash::shell_is_restricted (char *name)
{
  char *temp;

  if (restricted)
    return 1;
  temp = base_pathname (name);
  if (*temp == '-')
    temp++;
  return (STREQ (temp, RESTRICTED_SHELL_NAME));
}

/* Perhaps make this shell a `restricted' one, based on NAME.  If the
   basename of NAME is "rbash", then this shell is restricted.  The
   name of the restricted shell is a configurable option, see config.h.
   In a restricted shell, PATH, SHELL, ENV, and BASH_ENV are read-only
   and non-unsettable.
   Do this also if `restricted' is already set to 1; maybe the shell was
   started with -r. */
int
Bash::maybe_make_restricted (char *name)
{
  char *temp;

  temp = base_pathname (name);
  if (*temp == '-')
    temp++;
  if (restricted || (STREQ (temp, RESTRICTED_SHELL_NAME)))
    {
#if defined (RBASH_STATIC_PATH_VALUE)
      bind_variable ("PATH", RBASH_STATIC_PATH_VALUE, 0);
      stupidly_hack_special_variables ("PATH");		/* clear hash table */
#endif
      set_var_read_only ((char *)"PATH");
      set_var_read_only ((char *)"SHELL");
      set_var_read_only ((char *)"ENV");
      set_var_read_only ((char *)"BASH_ENV");
      restricted = 1;
    }
  return (restricted);
}
#endif /* RESTRICTED_SHELL */

/* Fetch the current set of uids and gids and return 1 if we're running
   setuid or setgid. */
       int
Bash::uidget (void)
{
  uid_t u;

  u = current_user.uid;

#if HAVE_SETRESUID
  (void) getresuid (&current_user.uid, &current_user.euid, &current_user.saveuid);
#else
  current_user.uid = getuid ();
  current_user.euid = current_user.saveuid = geteuid ();
#endif

#if HAVE_SETRESGID
  (void) getresgid (&current_user.gid, &current_user.egid, &current_user.savegid);
#else
  current_user.gid = getgid ();
  current_user.egid = current_user.savegid = getegid ();
#endif

  if (current_user.uid != u)
    {
      FREE (current_user.user_name);
      FREE (current_user.shell);
      FREE (current_user.home_dir);
      current_user.user_name = current_user.shell = current_user.home_dir = NULL;
    }

  /* See whether or not we are running setuid or setgid. */
  return (current_user.uid != current_user.euid) ||
	   (current_user.gid != current_user.egid);
}

void
Bash::disable_priv_mode (void)
{
  int e, r;

  r = 0;
#if HAVE_SETRESUID
  if (current_user.euid != current_user.uid || current_user.saveuid != current_user.uid)
    r = setresuid (current_user.uid, current_user.uid, current_user.uid) ;
#else
  if (current_user.euid != current_user.uid)
    r = setuid (current_user.uid);
#endif
  if (r < 0)
    {
      e = errno;
      sys_error (_("cannot set uid to %d: effective uid %d"), current_user.uid, current_user.euid);
#if defined (EXIT_ON_SETUID_FAILURE)
      if (e == EAGAIN)
	sh_exit (e);
#endif
    }

  r = 0;
#if HAVE_SETRESGID
  if (current_user.egid != current_user.gid || current_user.savegid != current_user.gid)
    r = setresgid (current_user.gid, current_user.gid, current_user.gid);
#else
  if (current_user.egid != current_user.gid)
    r = setgid (current_user.gid);
#endif
  if (r < 0)
    sys_error (_("cannot set gid to %d: effective gid %d"), current_user.gid, current_user.egid);

  current_user.euid = current_user.uid;
  current_user.egid = current_user.gid;

  current_user.saveuid = current_user.uid;
  current_user.savegid = current_user.gid;
}

#if defined (WORDEXP_OPTION)
static int
run_wordexp (char *words)
{
  int code, nw, nb;
  WORD_LIST *wl, *tl, *result;

  code = setjmp_nosigs (top_level);

  if (code != NOT_JUMPED)
    {
      switch (code)
	{
	  /* Some kind of throw to top_level has occurred. */
	case FORCE_EOF:
	  return last_command_exit_value = 127;
	case ERREXIT:
	case EXITPROG:
	case EXITBLTIN:
	  return last_command_exit_value;
	case DISCARD:
	  return last_command_exit_value = 1;
	default:
	  command_error ("run_wordexp", CMDERR_BADJUMP, code, 0);
	}
    }

  /* Run it through the parser to get a list of words and expand them */
  if (words && *words)
    {
      with_input_from_string (words, "--wordexp");
      if (parse_command () != 0)
	return (126);
      if (global_command == 0)
	{
	  fprintf (sh_stdout, "0\n0\n");
	  return (0);
	}
      if (global_command->type != cm_simple)
	return (126);
      wl = global_command->value.Simple->words;
      if (protected_mode)
	for (tl = wl; tl; tl = tl->next)
	  tl->word->flags |= W_NOCOMSUB|W_NOPROCSUB;
      result = wl ? expand_words_no_vars (wl) : (WORD_LIST *)0;
    }
  else
    result = (WORD_LIST *)0;

  last_command_exit_value = 0;

  if (result == 0)
    {
      fprintf (sh_stdout, "0\n0\n");
      return (0);
    }

  /* Count up the number of words and bytes, and print them.  Don't count
     the trailing NUL byte. */
  for (nw = nb = 0, wl = result; wl; wl = wl->next)
    {
      nw++;
      nb += strlen (wl->word->word);
    }
  fprintf (sh_stdout, "%u\n%u\n", nw, nb);
  /* Print each word on a separate line.  This will have to be changed when
     the interface to glibc is completed. */
  for (wl = result; wl; wl = wl->next)
    fprintf (sh_stdout, "%s\n", wl->word->word);

  return (0);
}
#endif

#if defined (ONESHOT)
/* Run one command, given as the argument to the -c option.  Tell
   parse_and_execute not to fork for a simple command. */
       int
Bash::run_one_command (char *command)
{
  int code;

  code = setjmp_nosigs (top_level);

  if (code != NOT_JUMPED)
    {
#if defined (PROCESS_SUBSTITUTION)
      unlink_fifo_list ();
#endif /* PROCESS_SUBSTITUTION */
      switch (code)
	{
	  /* Some kind of throw to top_level has occurred. */
	case FORCE_EOF:
	  return last_command_exit_value = 127;
	case ERREXIT:
	case EXITPROG:
	case EXITBLTIN:
	  return last_command_exit_value;
	case DISCARD:
	  return last_command_exit_value = 1;
	default:
	  command_error ("run_one_command", CMDERR_BADJUMP, code, 0);
	}
    }
   return (parse_and_execute (savestring (command), "-c", SEVAL_RESETLINE));
}
#endif /* ONESHOT */

       int
Bash::bind_args (char **argv, int arg_start, int arg_end, int start_index)
{
   int i;
  WORD_LIST *args, *tl;

  for (i = arg_start, args = tl = (WORD_LIST *)NULL; i < arg_end; i++)
    {
      if (args == 0)
	args = tl = make_word_list (make_word (argv[i]), args);
      else
	{
	  tl->next = make_word_list (make_word (argv[i]), (WORD_LIST *)NULL);
	  tl = tl->next;
	}
    }

  if (args)
    {
      if (start_index == 0)	/* bind to $0...$n for sh -c command */
	{
	  /* Posix.2 4.56.3 says that the first argument after sh -c command
	     becomes $0, and the rest of the arguments become $1...$n */
	  shell_name = savestring (args->word->word);
	  FREE (dollar_vars[0]);
	  dollar_vars[0] = savestring (args->word->word);
	  remember_args (args->next, 1);
	  if (debugging_mode)
	    {
	      push_args (args->next);	/* BASH_ARGV and BASH_ARGC */
	      bash_argv_initialized = 1;
	    }
	}
      else			/* bind to $1...$n for shell script */
        {
	  remember_args (args, 1);
	  /* We do this unconditionally so something like -O extdebug doesn't
	     do it first.  We're setting the definitive positional params
	     here. */
	  if (debugging_mode)
	    {
	      push_args (args);		/* BASH_ARGV and BASH_ARGC */
	      bash_argv_initialized = 1;
	    }
        }

      dispose_words (args);
    }

  return (i);
}

void
Bash::unbind_args (void)
{
  remember_args ((WORD_LIST *)NULL, 1);
  pop_args ();				/* Reset BASH_ARGV and BASH_ARGC */
}

       void
Bash::start_debugger (void)
{
#if defined (DEBUGGER) && defined (DEBUGGER_START_FILE)
  int old_errexit;
  int r;

  old_errexit = exit_immediately_on_error;
  exit_immediately_on_error = 0;

  r = force_execute_file (DEBUGGER_START_FILE, 1);
  if (r < 0)
    {
      internal_warning (_("cannot start debugger; debugging mode disabled"));
      debugging_mode = 0;
    }
  error_trace_mode = function_trace_mode = debugging_mode;

  set_shellopts ();
  set_bashopts ();

  exit_immediately_on_error += old_errexit;
#endif
}

       int
Bash::open_shell_script (char *script_name)
{
  int fd, e, fd_is_tty;
  char *filename, *path_filename, *t;
  char sample[80];
  int sample_len;
  struct stat sb;
#if defined (ARRAY_VARS)
  SHELL_VAR *funcname_v, *bash_source_v, *bash_lineno_v;
  ARRAY *funcname_a, *bash_source_a, *bash_lineno_a;
#endif

  filename = savestring (script_name);

  fd = sh_openat (sh_cwd_fd, filename, O_RDONLY);
  if ((fd < 0) && (errno == ENOENT) && (absolute_program (filename) == 0))
    {
      e = errno;
      /* If it's not in the current directory, try looking through PATH
	 for it. */
      path_filename = find_path_file (script_name);
      if (path_filename)
	{
	  free (filename);
	  filename = path_filename;
	  fd = sh_openat (sh_cwd_fd, filename, O_RDONLY);
	}
      else
	errno = e;
    }

  if (fd < 0)
    {
      e = errno;
      file_error (filename);
      sh_exit ((e == ENOENT) ? EX_NOTFOUND : EX_NOINPUT);
    }

  free (dollar_vars[0]);
  dollar_vars[0] = exec_argv0 ? savestring (exec_argv0) : savestring (script_name);
  if (exec_argv0)
    {
      free (exec_argv0);
      exec_argv0 = NULL;
    }

  if (file_isdir (filename))
    {
#if defined (EISDIR)
      errno = EISDIR;
#else
      errno = EINVAL;
#endif
      file_error (filename);
      sh_exit (EX_NOINPUT);
    }

#if defined (ARRAY_VARS)
  GET_ARRAY_FROM_VAR ("FUNCNAME", funcname_v, funcname_a);
  GET_ARRAY_FROM_VAR ("BASH_SOURCE", bash_source_v, bash_source_a);
  GET_ARRAY_FROM_VAR ("BASH_LINENO", bash_lineno_v, bash_lineno_a);

  push_source (bash_source_a, filename);
  if (bash_lineno_a)
    {
      t = itos (executing_line_number ());
      array_push (bash_lineno_a, t);
      free (t);
    }
  array_push (funcname_a, (char *)"main");
#endif

#ifdef HAVE_DEV_FD
  fd_is_tty = isatty (fd);
#else
  fd_is_tty = 0;
#endif

  /* Only do this with non-tty file descriptors we can seek on. */
  if (fd_is_tty == 0 && (lseek (fd, 0L, 1) != -1))
    {
      /* Check to see if the `file' in `bash file' is a binary file
	 according to the same tests done by execute_simple_command (),
	 and report an error and exit if it is. */
      sample_len = read (fd, sample, sizeof (sample));
      if (sample_len < 0)
	{
	  e = errno;
	  if ((fstat (fd, &sb) == 0) && S_ISDIR (sb.st_mode))
	    {
#if defined (EISDIR)
	      errno = EISDIR;
	      file_error (filename);
#else	      
	      internal_error (_("%s: Is a directory"), filename);
#endif
	    }
	  else
	    {
	      errno = e;
	      file_error (filename);
	    }
	  sh_exit (EX_NOEXEC);
	}
      else if (sample_len > 0 && (check_binary_file (sample, sample_len)))
	{
	  internal_error ("%s: %s", filename, _("cannot execute binary file"));
	  sh_exit (EX_BINARY_FILE);
	}
      /* Now rewind the file back to the beginning. */
      lseek (fd, 0L, 0);
    }

  /* Open the script.  But try to move the file descriptor to a randomly
     large one, in the hopes that any descriptors used by the script will
     not match with ours. */
  fd = move_to_high_fd (fd, 1, -1);

  default_buffered_input = fd;
  SET_CLOSE_ON_EXEC (default_buffered_input);

  /* Just about the only way for this code to be executed is if something
     like `bash -i /dev/stdin' is executed. */
  if (interactive_shell && fd_is_tty)
    {
      dup2 (fd, stdiofd[0]);
      close (fd);
      fd = stdiofd[0];
      default_buffered_input = stdiofd[0];
    }
  else if (forced_interactive && fd_is_tty == 0)
    /* But if a script is called with something like `bash -i scriptname',
       we need to do a non-interactive setup here, since we didn't do it
       before. */
    init_interactive_script ();

  free (filename);

  reading_shell_script = 1;
  return (fd);
}

/* Initialize the input routines for the parser. */
       void
Bash::set_bash_input (void)
{
  /* Make sure the fd from which we are reading input is not in
     no-delay mode. */
  if (interactive == 0)
    sh_unset_nodelay_mode (default_buffered_input);
  else
    sh_unset_nodelay_mode (fileno (sh_stdin));

  if (interactive == 0)
    {
      errno = 0;
      with_input_from_buffered_stream (default_buffered_input, dollar_vars[0]);
      if (get_buffered_stream (default_buffered_input) == NULL)
	{
	  last_command_exit_value = EX_NOINPUT;
	  if (errno != 0)
	    sys_error ("%s", _("error creating buffered stream"));
	  else
	    report_error ("%s", _("error creating buffered stream"));
	}
    }
  else
    with_input_from_stream (default_input, dollar_vars[0]);
}

/* Close the current shell script input source and forget about it.  This is
   extern so execute_cmd.c:initialize_subshell() can call it.  If CHECK_ZERO
   is non-zero, we close default_buffered_input even if it's the standard
   input (fd 0). */
void
Bash::unset_bash_input (int check_zero)
{
  if ((check_zero && default_buffered_input >= 0) ||
      (check_zero == 0 && default_buffered_input > 0))
    {
      close_buffered_fd (default_buffered_input);
      default_buffered_input = bash_input.location.buffered_fd = -1;
      bash_input.type = st_none;		/* XXX */
    }
}
      

#if !defined (PROGRAM)
#  define PROGRAM "bash"
#endif

       void
Bash::set_shell_name (char *argv0)
{
  /* Here's a hack.  If the name of this shell is "sh", then don't do
     any startup files; just try to be more like /bin/sh. */
  shell_name = (char *)(argv0 ? base_pathname (argv0) : PROGRAM);

  if (argv0 && *argv0 == '-')
    {
      if (*shell_name == '-')
	shell_name++;
      login_shell = 1;
    }

  if (shell_name[0] == 's' && shell_name[1] == 'h' && shell_name[2] == '\0')
    act_like_sh++;
  if (shell_name[0] == 's' && shell_name[1] == 'u' && shell_name[2] == '\0')
    su_shell++;

  shell_name = (char *)(argv0 ? argv0 : PROGRAM);
  FREE (dollar_vars[0]);
  dollar_vars[0] = savestring (shell_name);

  /* A program may start an interactive shell with
	  "execl ("/bin/bash", "-", NULL)".
     If so, default the name of this shell to our name. */
  if (!shell_name || !*shell_name || (shell_name[0] == '-' && !shell_name[1]))
    shell_name = (char *)PROGRAM;
}

       void
Bash::init_interactive (void)
{
  expand_aliases = expaliases_flag = 1;
  interactive_shell = startup_state = interactive = 1;
}

       void
Bash::init_noninteractive (void)
{
  interactive_shell = startup_state = interactive = 0;
  expand_aliases = expaliases_flag = posixly_correct;	/* XXX - was 0 not posixly_correct */
  no_line_editing = 1;
}

       void
Bash::init_interactive_script (void)
{
  init_noninteractive ();
  expand_aliases = expaliases_flag = interactive_shell = startup_state = 1;
}

void
Bash::get_current_user_info (void)
{
  struct passwd *entry, pwbuf, *pwres;
  char pw_string[16384];

  /* Don't fetch this more than once. */
  if (current_user.user_name == 0)
    {
#if defined (__TANDEM)
      entry = (getpwnam_r (getlogin (), &pwbuf, pw_string, sizeof pw_string, &pwres) == 0 && pwres)
		? pwres : (struct passwd *)NULL;
#else
      entry = (getpwuid_r (current_user.uid, &pwbuf, pw_string, sizeof pw_string, &pwres) == 0 && pwres)
		? pwres : (struct passwd *)NULL;
#endif
      if (entry)
	{
	  current_user.user_name = savestring (entry->pw_name);
	  current_user.shell = (entry->pw_shell && entry->pw_shell[0])
				? savestring (entry->pw_shell)
				: savestring ("/bin/sh");
	  current_user.home_dir = savestring (entry->pw_dir);
	}
      else
	{
	  current_user.user_name = _("I have no name!");
	  current_user.user_name = savestring (current_user.user_name);
	  current_user.shell = savestring ("/bin/sh");
	  current_user.home_dir = savestring ("/");
	}
    }
}

/* Do whatever is necessary to initialize the shell.
   Put new initializations in here. */
       void
Bash::shell_initialize (void)
{
  char hostname[256];
  int should_be_restricted;

  /* Line buffer output for stderr and stdout. */
  if (shell_initialized == 0)
    {
      sh_setlinebuf (sh_stderr);
      sh_setlinebuf (sh_stdout);
    }

  /* Sort the array of shell builtins so that the binary search in
     find_shell_builtin () works correctly. */
  initialize_shell_builtins ();

  /* Initialize the trap signal handlers before installing our own
     signal handlers.  traps.c:restore_original_signals () is responsible
     for restoring the original default signal handlers.  That function
     is called when we make a new child. */
  initialize_traps ();
  initialize_signals (0);

  /* It's highly unlikely that this will change. */
  if (current_host_name == 0)
    {
      /* Initialize current_host_name. */
      if (gethostname (hostname, 255) < 0)
	current_host_name = (char *)"??host??";
      else
	current_host_name = savestring (hostname);
    }

  /* Initialize the stuff in current_user that comes from the password
     file.  We don't need to do this right away if the shell is not
     interactive. */
  if (interactive_shell)
    get_current_user_info ();

  /* Initialize our interface to the tilde expander. */
  tilde_initialize ();

#if defined (RESTRICTED_SHELL)
  should_be_restricted = shell_is_restricted (shell_name);
#endif

  /* Initialize internal and environment variables.  Don't import shell
     functions from the environment if we are running in privileged or
     restricted mode or if the shell is running setuid. */
#if defined (RESTRICTED_SHELL)
  initialize_shell_variables (shell_environment, privileged_mode||restricted||should_be_restricted||running_setuid);
#else
  initialize_shell_variables (shell_environment, privileged_mode||running_setuid);
#endif

  /* Initialize the data structures for storing and running jobs. */
  initialize_jobs ();

  /* Initialize input streams to null. */
  initialize_bash_input ();

  initialize_flags ();

  /* Initialize the shell options.  Don't import the shell options
     from the environment variables $SHELLOPTS or $BASHOPTS if we are
     running in privileged or restricted mode or if the shell is running
     setuid. */
#if defined (RESTRICTED_SHELL)
  initialize_shell_options (privileged_mode||restricted||should_be_restricted||running_setuid);
  initialize_bashopts (privileged_mode||restricted||should_be_restricted||running_setuid);
#else
  initialize_shell_options (privileged_mode||running_setuid);
  initialize_bashopts (privileged_mode||running_setuid);
#endif
}

/* Function called by main () when it appears that the shell has already
   had some initialization performed.  This is supposed to reset the world
   back to a pristine state, as if we had been exec'ed. */
       void
Bash::shell_reinitialize (void)
{
  /* The default shell prompts. */
  primary_prompt = PPROMPT;
  secondary_prompt = SPROMPT;

  /* Things that get 1. */
  current_command_number = 1;

  /* We have decided that the ~/.bashrc file should not be executed
     for the invocation of each shell script.  If the variable $ENV
     (or $BASH_ENV) is set, its value is used as the name of a file
     to source. */
  no_rc = no_profile = 1;

  /* Things that get 0. */
  login_shell = make_login_shell = su_shell = executing = 0;
  debugging = debugging_mode = 0;
  do_version = line_number = last_command_exit_value = 0;
  forced_interactive = interactive_shell = interactive = 0;
  subshell_environment = 0;
  expand_aliases = expaliases_flag = 0;
  bash_argv_initialized = 0;

  /* 20240120 */
  startup_state = reading_shell_script = 0;
  /* XXX - inherit posixly_correct? */

  /* The shell has never done this. Should it? */
#if 0
  reset_shell_flags ();
  reset_shell_options ();
  reset_shopt_options ();
#endif

#if defined (RESTRICTED_SHELL)
  restricted = 0;
#endif /* RESTRICTED_SHELL */

  /* Ensure that the default startup file is used.  (Except that we don't
     execute this file for reinitialized shells). */
  bashrc_file = NULL;

  /* Delete all variables and functions.  They will be reinitialized when
     the environment is parsed. */
  delete_all_contexts (shell_variables);
  delete_all_variables (shell_functions);

  reinit_special_variables ();

  shell_reinitialized = 1;
}

       void
Bash::show_shell_usage (FILE *fp, int extra)
{
  int i;
  char *set_opts, *s, *t;

  if (extra)
    fprintf (fp, _("GNU bash, version %s-(%s)\n"), shell_version_string (), MACHTYPE);
  fprintf (fp, _("Usage:\t%s [GNU long option] [option] ...\n\t%s [GNU long option] [option] script-file ...\n"),
	     shell_name, shell_name);
  fputs (_("GNU long options:\n"), fp);
  for (i = 0; long_args[i].name; i++)
    fprintf (fp, "\t--%s\n", long_args[i].name);

  fputs (_("Shell options:\n"), fp);
  fputs (_("\t-ilrsD or -c command or -O shopt_option\t\t(invocation only)\n"), fp);

  for (i = 0, set_opts = 0; shell_builtins[i].name; i++)
    if (STREQ (shell_builtins[i].name, "set"))
      {
	set_opts = savestring (shell_builtins[i].short_doc);
	break;
      }

  if (set_opts)
    {
      s = strchr (set_opts, '[');
      if (s == 0)
	s = set_opts;
      while (*++s == '-')
	;
      t = strchr (s, ']');
      if (t)
	*t = '\0';
      fprintf (fp, _("\t-%s or -o option\n"), s);
      free (set_opts);
    }

  if (extra)
    {
      fprintf (fp, _("Type `%s -c \"help set\"' for more information about shell options.\n"), shell_name);
      fprintf (fp, _("Type `%s -c help' for more information about shell builtin commands.\n"), shell_name);
      fprintf (fp, _("Use the `bashbug' command to report bugs.\n"));
      fprintf (fp, "\n");
      fprintf (fp, _("bash home page: <http://www.gnu.org/software/bash>\n"));
      fprintf (fp, _("General help using GNU software: <http://www.gnu.org/gethelp/>\n"));
    }
}

       void
Bash::add_shopt_to_alist (char *opt, int on_or_off)
{
  if (shopt_ind >= shopt_len)
    {
      shopt_len += 8;
      shopt_alist = (STRING_INT_ALIST *)xrealloc (shopt_alist, shopt_len * sizeof (shopt_alist[0]));
    }
  shopt_alist[shopt_ind].word = opt;
  shopt_alist[shopt_ind].token = on_or_off;
  shopt_ind++;
}

       void
Bash::run_shopt_alist (void)
{
   int i;

  for (i = 0; i < shopt_ind; i++)
    if (shopt_setopt (shopt_alist[i].word, (shopt_alist[i].token == '-')) != EXECUTION_SUCCESS)
      sh_exit (EX_BADUSAGE);
  free (shopt_alist);
  shopt_alist = 0;
  shopt_ind = shopt_len = 0;
}


/* stage 8 (DESIGN.md 8, Q8): the instance's start-up view of the process's
   signal dispositions.  The library installs no handlers; it only reads the
   host's current dispositions so that signals ignored at entry stay ignored
   and cannot be trapped, as in a process that exec'd bash.  The thin CLI
   (cli.c) is the host that installs a dispatcher and forwards to
   bash_session_signal. */
void
Bash::init_signal_dispositions (void)
{
  struct sigaction sa;
  int sig;

  for (sig = 1; sig < NSIG; sig++)
    {
      if (sigaction (sig, (const struct sigaction *)NULL, &sa) < 0)
	continue;
      sh_sig_handlers[sig] = sa.sa_handler;
    }
}

/* stage 8: the syntax class table starts from the const template generated
   by mksyntax (syntax.c); locale_setblanks then adapts it to the instance's
   locale. */
extern const int bash_syntabsiz_init;
extern const int bash_syntaxtab_init[];

void
Bash::init_syntaxtab (void)
{
  sh_syntabsiz = bash_syntabsiz_init;
  memcpy (sh_syntaxtab, bash_syntaxtab_init, sizeof sh_syntaxtab);
}

/* stage 6: the instance's umask (DESIGN.md 6, umask row).  The process umask
   is the only place the kernel exposes the value; read it once here and put
   it back unchanged.  From then on the builtin changes sh_umask alone. */
void
Bash::init_umask (void)
{
  mode_t m;

  if (sh_umask_set)
    return;
  m = umask (0);
  umask (m);
  sh_umask = m;
  sh_umask_set = 1;
}

/* stage 6: the instance's resource limits (DESIGN.md 6, umask/rlimits row).
   The process's limits are the starting values; from then on the ulimit
   builtin reads and writes sh_rlimits alone and the spawn child applies
   them with prlimit64. */
void
Bash::init_rlimits (void)
{
  int r;

  if (sh_rlimits_set)
    return;
  sh_rlimits_set = 1;
  for (r = 0; r < SH_RLIMITS_MAX && r < RLIM_NLIMITS; r++)
    if (getrlimit (r, &sh_rlimits[r]) < 0)
      {
	sh_rlimits[r].rlim_cur = RLIM_INFINITY;
	sh_rlimits[r].rlim_max = RLIM_INFINITY;
      }
}

int
Bash::sh_limit_get (int resource, struct rlimit *out)
{
  if (resource < 0 || resource >= SH_RLIMITS_MAX || resource >= RLIM_NLIMITS)
    {
      errno = EINVAL;
      return (-1);
    }
  *out = sh_rlimits[resource];
  return (0);
}

/* stage 6 (DESIGN.md 6, blocking points row): the instance eventfd and the
   ppoll wrapper every blocking site uses.  The wait set is the site's fd
   and the instance eventfd; a wakeup on the eventfd is drained and the wait
   resumes until the fd is ready or the deadline expires. */
void
Bash::init_events (void)
{
  int i;
  sigset_t ps;

  if (sh_api_wake_fd >= 0)
    sh_event_fd = sh_api_wake_fd;	/* created by the API before the worker thread */
  else
    sh_event_fd = eventfd (0, EFD_CLOEXEC | EFD_NONBLOCK);
  sh_private_event_fd = sh_event_fd;
  /* a high-numbered descriptor for the same eventfd, inherited by every
     clone (whose fd table is a copy) so cross-instance virtual signal
     wakeups survive the script's own low-numbered redirections */
  sh_shared_wake_fd = fcntl (sh_event_fd, F_DUPFD_CLOEXEC, 801);
  if (sh_shared_wake_fd < 0)
    sh_shared_wake_fd = sh_event_fd;
  sh_child_epoll = epoll_create1 (EPOLL_CLOEXEC);
  /* stage 6 (DESIGN.md 6, signals + SIGPIPE row): the instance's own
     logical signal state, and its thread keeps SIGPIPE blocked (a write
     that gets EPIPE raises a virtual SIGPIPE). */
  sigemptyset (&sh_sigmask);
  for (i = 0; i < NSIG; i++)
    {
      sh_sig_blocked[i] = 0;
      sh_sig_pending[i] = 0;
      if (sh_sig_handlers[i] == (SigHandler *)0)
	sh_sig_handlers[i] = SIG_DFL;
    }
  sigemptyset (&ps);
  sigaddset (&ps, SIGPIPE);
  pthread_sigmask (SIG_BLOCK, &ps, (sigset_t *)NULL);
  sh_sig_pending_any = 0;
}

/* stage 6 (DESIGN.md 6, signals + SIGPIPE row): per-instance signal state.
   The library installs no handlers; the CLI host forwards real signals to
   host_signal_deliver (async context), which defers a signal in the
   instance's logical mask and wakes the eventfd, or dispatches the
   instance's handler table. */
void
Bash::sh_sig_update_blocked (void)
{
  int i;

  for (i = 0; i < NSIG; i++)
    sh_sig_blocked[i] = (sigismember (&sh_sigmask, i) == 1);
}

void
Bash::host_signal_deliver (int sig)
{
  uint64_t one = 1;
  ssize_t wr;

  if (sig <= 0 || sig >= NSIG)
    return;
  if (sh_sig_blocked[sig])
    {
      sh_sig_pending[sig] = 1;
      if (sh_event_fd >= 0)
	{
	  wr = write (sh_event_fd, &one, sizeof one);
	  (void) wr;
	}
      return;
    }
  sh_dispatch_signal (sig);
}

void
Bash::sh_dispatch_signal (int sig)
{
  SigHandler *h;

  if (sig <= 0 || sig >= NSIG)
    return;
  h = sh_sig_handlers[sig];
  if (h == SIG_IGN)
    return;
  if (h == SIG_DFL || h == (SigHandler *)0)
    {
      sh_default_signal (sig);
      return;
    }
  /* stage 7: the free trampolines dispatch through the host's owner; a
     clone's virtual signal must run on this instance, so call its own
     methods directly. */
  if (h == bash_tramp_trap)
    trap_handler (sig);
  else if (h == bash_tramp_sigint)
    sigint_sighandler (sig);
  else if (h == bash_tramp_termsig)
    termsig_sighandler (sig);
  else if (h == bash_tramp_sigterm)
    sigterm_sighandler (sig);
  else if (h == bash_tramp_wait_sigint)
    wait_sigint_handler (sig);
  else if (h == bash_tramp_sigalrm)
    sigalrm (sig);
  else if (h == bash_tramp_alrm_catcher)
    alrm_catcher (sig);
  else if (h == bash_tramp_sigchld)
    sigchld_handler (sig);
  else
    h (sig);
}

void
Bash::sh_default_signal (int sig)
{
  switch (sig)
    {
    case SIGCHLD:
    case SIGURG:
    case SIGWINCH:
    case SIGCONT:
      return;
#ifdef SIGTSTP
    case SIGTSTP:
#endif
#ifdef SIGTTIN
    case SIGTTIN:
#endif
#ifdef SIGTTOU
    case SIGTTOU:
#endif
    case SIGSTOP:
      /* a clone thread cannot be stopped by the kernel without stopping
         the host process: stopping is emulated as a no-op on the job
         (the job keeps running; CONTIN is already a no-op) */
      if (sh_is_clone)
	return;
      break;
    }
  kill_shell (sig);
}

void
Bash::sh_raise (int sig)
{
  uint64_t one = 1;
  ssize_t wr;

  if (sig <= 0 || sig >= NSIG)
    return;
  if (sh_sig_blocked[sig])
    {
      sh_sig_pending[sig] = 1;
      if (sh_event_fd >= 0)
	{
	  wr = write (sh_event_fd, &one, sizeof one);
	  (void) wr;
	}
      return;
    }
  sh_dispatch_signal (sig);
}

int
Bash::sh_sigprocmask (int operation, const sigset_t *newset, sigset_t *oldset)
{
  int i;

  if (oldset)
    *oldset = sh_sigmask;
  if (newset)
    {
      switch (operation)
	{
	case SIG_BLOCK:
	  for (i = 1; i < NSIG; i++)
	    if (sigismember (newset, i))
	      sigaddset (&sh_sigmask, i);
	  break;
	case SIG_UNBLOCK:
	  for (i = 1; i < NSIG; i++)
	    if (sigismember (newset, i))
	      sigdelset (&sh_sigmask, i);
	  break;
	case SIG_SETMASK:
	  sh_sigmask = *newset;
	  break;
	default:
	  errno = EINVAL;
	  return (-1);
	}
    }
  sh_sig_update_blocked ();
  if (newset)
    {
      for (i = 1; i < NSIG; i++)
	if (!sh_sig_blocked[i] && sh_sig_pending[i])
	  {
	    sh_sig_pending[i] = 0;
	    sh_dispatch_signal (i);
	  }
    }
  return (0);
}

int
Bash::sh_poll_fd (int fd, const struct timespec *timeout, const sigset_t *sigmask)
{
  struct pollfd pfd[3];
  struct timespec deadline, now, rem;
  int n, r, have_deadline, fd_idx, child_idx;
  uint64_t v;

  have_deadline = 0;
  if (timeout)
    {
      if (clock_gettime (CLOCK_MONOTONIC, &deadline) < 0)
	return (-1);
      deadline.tv_sec += timeout->tv_sec;
      deadline.tv_nsec += timeout->tv_nsec;
      if (deadline.tv_nsec >= 1000000000)
	{
	  deadline.tv_sec++;
	  deadline.tv_nsec -= 1000000000;
	}
      have_deadline = 1;
    }
  for (;;)
    {
      if ((sh_is_clone || sh_thread_fd_private) && sh_sig_pending_any)
	{
	  sh_process_pending_signals ();
	  errno = EINTR;
	  return (-1);
	}
      n = 0;
      fd_idx = -1;
      child_idx = -1;
      if (fd >= 0)
	{
	  fd_idx = n;
	  pfd[n].fd = fd;
	  pfd[n].events = POLLIN | POLLPRI;
	  pfd[n].revents = 0;
	  n++;
	}
      if (sh_event_fd >= 0)
	{
	  pfd[n].fd = sh_event_fd;
	  pfd[n].events = POLLIN;
	  pfd[n].revents = 0;
	  n++;
	}
      /* the instance's children: a readiness wakes the wait unless the
         caller blocks SIGCHLD, as the old pselect/new-blocked waits did */
      if (sh_child_epoll >= 0 && sh_nchildren > 0 &&
	  !(sigmask && sigismember (sigmask, SIGCHLD)))
	{
	  child_idx = n;
	  pfd[n].fd = sh_child_epoll;
	  pfd[n].events = POLLIN;
	  pfd[n].revents = 0;
	  n++;
	}
      if (have_deadline)
	{
	  if (clock_gettime (CLOCK_MONOTONIC, &now) < 0)
	    return (-1);
	  rem.tv_sec = deadline.tv_sec - now.tv_sec;
	  rem.tv_nsec = deadline.tv_nsec - now.tv_nsec;
	  if (rem.tv_nsec < 0)
	    {
	      rem.tv_sec--;
	      rem.tv_nsec += 1000000000;
	    }
	  if (rem.tv_sec < 0)
	    {
	      rem.tv_sec = 0;
	      rem.tv_nsec = 0;
	    }
	}
      {
	/* clone threads have private fd tables, so a virtual signal from
	   another instance cannot wake their ppoll by fd; poll briefly and
	   check the pending set instead */
	struct timespec cts;
	cts.tv_sec = 0;
	cts.tv_nsec = 1000000;
	if (sh_is_clone)
	  {
	    if (have_deadline && (rem.tv_sec > 0 || rem.tv_nsec > cts.tv_nsec))
	      rem = cts;
	    else if (!have_deadline)
	      {
		r = ppoll (pfd, n, &cts, sigmask);
		if (r < 0)
		  return (-1);
		if (r == 0)
		  continue;
		goto polled;
	      }
	  }
	r = ppoll (pfd, n, have_deadline ? &rem : (const struct timespec *)NULL, sigmask);
	if (r < 0)
	  return (-1);
	if (r == 0)
	  return (0);
polled: ;
      }
      if (fd_idx >= 0 && pfd[fd_idx].revents)
	return (1);
      if (child_idx >= 0 && pfd[child_idx].revents)
	{
	  /* a child exited: reap (and queue any CHLD trap), then report the
	     interrupt so the caller checks signals and traps */
	  sh_reap_ready ();
	  errno = EINTR;
	  return (-1);
	}
      /* only the instance eventfd woke the wait: drain it, run any
         pending virtual signal (stage 7) and wait again */
      if (sh_event_fd >= 0)
	while (read (sh_event_fd, &v, sizeof v) > 0)
	  ;
      if (sh_sig_pending_any && sh_process_pending_signals () > 0)
	{
	  errno = EINTR;
	  return (-1);
	}
      if (have_deadline && rem.tv_sec == 0 && rem.tv_nsec == 0)
	return (0);
    }
}

/* stage 6 (DESIGN.md 6, CPU accounting row).  Self CPU: the instance
   thread's own user and system time, read from /proc/thread-self/stat
   (fields 14 and 15, the same kernel task counters getrusage aggregates
   process-wide); without procfs its CLOCK_THREAD_CPUTIME_ID total is
   reported as user time.  Children: the rusage of every child reaped by
   this instance, accumulated by sh_child_rusage_add. */
void
Bash::sh_self_cpu (struct timeval *ut, struct timeval *st)
{
  char buf[1024];
  ssize_t n;
  int fd, k;
  long hz;
  unsigned long ticks[13];
  char *p, *q;

  ut->tv_sec = ut->tv_usec = st->tv_sec = st->tv_usec = 0;
  fd = sh_openat (sh_cwd_fd, "/proc/thread-self/stat", O_RDONLY | O_CLOEXEC);
  if (fd >= 0)
    {
      n = read (fd, buf, sizeof (buf) - 1);
      close (fd);
      if (n > 0)
	{
	  buf[n] = '\0';
	  p = strrchr (buf, ')');
	  if (p != 0)
	    {
	      q = p + 1;
	      for (k = 0; k < 13; k++)
		{
		  while (*q == ' ')
		    q++;
		  if (*q == '\0')
		    break;
		  if (k == 0)
		    {
		      while (*q && *q != ' ')
			q++;
		      ticks[0] = 0;
		    }
		  else
		    {
		      char *e;
		      ticks[k] = strtoul (q, &e, 10);
		      if (e == q)
			break;
		      q = e;
		    }
		}
	      if (k == 13)
		{
		  hz = get_clk_tck ();
		  if (hz <= 0)
		    hz = 100;
		  ut->tv_sec = ticks[11] / hz;
		  ut->tv_usec = (ticks[11] % hz) * 1000000 / hz;
		  st->tv_sec = ticks[12] / hz;
		  st->tv_usec = (ticks[12] % hz) * 1000000 / hz;
		  return;
		}
	    }
	}
    }
  {
    struct timespec ts;
    if (clock_gettime (CLOCK_THREAD_CPUTIME_ID, &ts) == 0)
      {
	ut->tv_sec = ts.tv_sec;
	ut->tv_usec = ts.tv_nsec / 1000;
      }
  }
}

void
Bash::sh_kids_cpu (struct timeval *ut, struct timeval *st)
{
  *ut = sh_child_utime;
  *st = sh_child_stime;
}

/* The reaped child's CPU time from waitid's siginfo_t, in clock ticks
   (DESIGN.md 6, children/pidfd/epoll and CPU accounting rows). */
void
Bash::sh_child_cputime_add (long ut, long st)
{
  long hz;

  if (ut <= 0 && st <= 0)
    return;
  hz = get_clk_tck ();
  if (hz <= 0)
    hz = 100;
  if (ut > 0)
    {
      sh_child_utime.tv_sec += ut / hz;
      sh_child_utime.tv_usec += (ut % hz) * 1000000 / hz;
    }
  if (st > 0)
    {
      sh_child_stime.tv_sec += st / hz;
      sh_child_stime.tv_usec += (st % hz) * 1000000 / hz;
    }
  if (sh_child_utime.tv_usec >= 1000000)
    {
      sh_child_utime.tv_sec++;
      sh_child_utime.tv_usec -= 1000000;
    }
  if (sh_child_stime.tv_usec >= 1000000)
    {
      sh_child_stime.tv_sec++;
      sh_child_stime.tv_usec -= 1000000;
    }
}

/* stage 6: the instance's declared identity (DESIGN.md 6, process ids row;
   Q7).  One instance in the CLI process: its real pid and parent pid.  $$
   and $PPID read sh_pid/sh_ppid; the physical getpid() calls that tell a
   forked child it is a different process stay until stage 7 clones. */
void
Bash::init_ids (void)
{
  /* stage 8 (DESIGN.md 8, Q7): $$ and $PPID are virtual ids above pid_max by
     default (see bash_api.h), or the host's real ids when the config asks
     for them (the thin CLI does). */
  if (sh_root == (Bash *)NULL)
    sh_root = this;
  if (sh_pid_virtual)
    sh_pid = sh_vpid_alloc ();
  else
    sh_pid = getpid ();
  if (sh_ppid_virtual)
    sh_ppid = sh_vpid_alloc ();
  else
    sh_ppid = getppid ();
  sh_self_pid = sh_pid;
  if (sh_pid_virtual)
    sh_vpid_register (sh_pid, this);
}

/* stage 6: an exec that replaces this process — the no-fork last command of
   -c/eval/( ), the exec builtin, a forked child that execs directly —
   takes the instance's umask and rlimits first, the values the spawn child
   gets from its spec.  If execve fails the shell is exiting anyway (no-fork
   path) or keeps using the members, so nothing is restored. */
void
Bash::apply_instance_limits_before_exec (void)
{
  int r, k;

  /* stage 6: an exec'd program starts in the instance's directory and sees
     its stdio on 0/1/2 (the shadow fds are close-on-exec) */
  if (sh_cwd_fd >= 0)
    fchdir (sh_cwd_fd);
  for (k = 0; k < 3; k++)
    if (stdiofd[k] != k)
      dup2 (stdiofd[k], k);
  umask (sh_umask);
  for (r = 0; r < RLIM_NLIMITS && r < SH_RLIMITS_MAX; r++)
    setrlimit (r, &sh_rlimits[r]);
  /* stage 6 (DESIGN.md 6, SIGPIPE row): an exec'd program starts with
     SIGPIPE unblocked and at its default (execve resets caught handlers);
     the instance thread itself keeps SIGPIPE blocked. */
  {
    sigset_t ps;
    sigemptyset (&ps);
    sigaddset (&ps, SIGPIPE);
    pthread_sigmask (SIG_UNBLOCK, &ps, (sigset_t *)NULL);
  }
}

/* stage 6 (DESIGN.md 6, fd table row, shadow stdio, step a).  The instance's
   stdio members begin as the process's own streams and fds 0/1/2; the
   macro rewrite of the shell's sources routes stdout/stdin/stderr and the
   printf/putchar/puts family through them. */
void
Bash::init_stdio (void)
{
  int k, fd;

  /* stage 6 (DESIGN.md 6, fd table row): private close-on-exec shadows in a
     reserved high range, so no user redirection number (exec N>f) can
     collide; the process's 0/1/2 are never changed. */
  for (k = 0; k < 3; k++)
    {
      int src = (sh_stdio_lend[k] >= 0) ? sh_stdio_lend[k] : k;
      fd = fcntl (src, F_DUPFD_CLOEXEC, SH_STDIO_SHADOW_BASE);
      if (fd < 0)
	fd = fcntl (src, F_DUPFD_CLOEXEC, 3);
      stdiofd[k] = (fd >= 0) ? fd : src;
    }
  sh_stdin = fdopen (stdiofd[0], "r");
  sh_stdout = fdopen (stdiofd[1], "w");
  sh_stderr = fdopen (stdiofd[2], "w");
  if (sh_stderr)
    setvbuf (sh_stderr, (char *)NULL, _IONBF, 0);
  if (sh_stdin == NULL)
    sh_stdin = stdin;
  if (sh_stdout == NULL)
    sh_stdout = stdout;
  if (sh_stderr == NULL)
    sh_stderr = stderr;
}

int
Bash::sh_puts (const char *s)
{
  if (fputs (s, sh_stdout) == EOF)
    return (EOF);
  return ((fputc ('\n', sh_stdout) == EOF) ? EOF : 1);
}

int
Bash::sh_putchar (int c)
{
  return (fputc (c, sh_stdout));
}

int
Bash::sh_putchar_unlocked (int c)
{
  return (putc_unlocked (c, sh_stdout));
}

/* stage 6 (DESIGN.md 6, fd table row): virtual fds.  Virtual 0..2 are the
   instance's standard fds, whose real fds live in stdiofd; every other
   number is its own real fd. */
int
Bash::vfd_real (int vfd)
{
  if (vfd >= 0 && vfd < 3)
    return (stdiofd[vfd]);
  return (vfd);
}

int
Bash::vfd_of_real (int real_fd)
{
  int v;

  for (v = 0; v < 3; v++)
    if (stdiofd[v] == real_fd)
      return (v);
  return (real_fd);
}

int
Bash::vfd_of_fileno (FILE *f)
{
  if (f == sh_stdin)
    return 0;
  if (f == sh_stdout)
    return 1;
  if (f == sh_stderr)
    return 2;
  return (vfd_of_real (fileno (f)));
}

/* stage 6 (DESIGN.md 6, cwd row): the instance holds a directory handle of
   its current directory; children fchdir to it before exec
   (spawn_spec.chdir_fd).  Refreshed after every successful cd. */
void
Bash::init_cwd (void)
{
  if (sh_cwd_fd >= 0)
    return;			/* the API already opened the configured cwd */
  sh_cwd_fd = sh_openat (AT_FDCWD, ".", O_PATH | O_DIRECTORY | O_CLOEXEC);
}

void
Bash::refresh_cwd_fd (void)
{
  int fd;

  fd = sh_openat (AT_FDCWD, ".", O_PATH | O_DIRECTORY | O_CLOEXEC);
  if (fd >= 0)
    {
      if (sh_cwd_fd >= 0)
	close (sh_cwd_fd);
      sh_cwd_fd = fd;
    }
}

/* stage 6 (DESIGN.md 6, cwd row): directory listing and getcwd relative to
   the instance's directory handle. */
DIR *
Bash::sh_opendir (const char *name)
{
  DIR *d;
  int fd, e;

  fd = sh_openat (sh_cwd_fd, name, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
  if (fd < 0)
    return ((DIR *)NULL);
  d = fdopendir (fd);
  if (d == NULL)
    {
      e = errno;
      close (fd);
      errno = e;
    }
  return d;
}

char *
Bash::sh_getcwd (char *buf, size_t size)
{
  char link[64], path[PATH_MAX + 1];
  ssize_t n;

  if (sh_cwd_fd < 0)
    {
      errno = EBADF;
      return ((char *)NULL);
    }
  sprintf (link, "/proc/self/fd/%d", sh_cwd_fd);
  n = sh_readlinkat (AT_FDCWD, link, path, PATH_MAX);
  if (n < 0 || n == PATH_MAX)
    return ((char *)NULL);
  path[n] = '\0';
  if (buf == 0)
    return (savestring (path));
  if (size == 0 || (size_t) n + 1 > size)
    {
      errno = ERANGE;
      return ((char *)NULL);
    }
  strcpy (buf, path);
  return (buf);
}

/* stage 6 (DESIGN.md 6, cwd row): change the instance's directory without
   touching the process cwd — open the new directory relative to the held
   handle, swap the handle. */
int
Bash::cd_into (const char *path)
{
  int fd;

  fd = sh_openat (sh_cwd_fd, path, O_PATH | O_DIRECTORY | O_CLOEXEC);
  if (fd < 0)
    return -1;
  if (sh_cwd_fd >= 0)
    close (sh_cwd_fd);
  sh_cwd_fd = fd;
  return 0;
}
