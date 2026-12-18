/* eval.c -- reading and evaluating commands. */

/* Copyright (C) 1996-2025 Free Software Foundation, Inc.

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

#if defined (HAVE_UNISTD_H)
#  ifdef _MINIX
#    include <sys/types.h>
#  endif
#  include <unistd.h>
#endif

#include "bashansi.h"
#include <stdio.h>

#include <signal.h>

#include "bashintl.h"

#include "shell.h"
#include "parser.h"
#include "flags.h"
#include "trap.h"

#include "builtins/common.h"

#include "input.h"
#include "execute_cmd.h"


#  include "jobs.h"

                                     

/* Read and execute commands until EOF is reached.  This assumes that
   the input source has already been initialized. */
int
Bash::reader_loop (void)
{
  int our_indirection_level;
  COMMAND * volatile current_command;

  USE_VAR(current_command);

  current_command = (COMMAND *)NULL;

  our_indirection_level = ++indirection_level;

  if (just_one_command)
    reset_readahead_token ();

  while (EOF_Reached == 0)
    {
      int code;

      code = setjmp_nosigs (top_level);

#if defined (PROCESS_SUBSTITUTION)
      unlink_fifo_list ();
#endif /* PROCESS_SUBSTITUTION */

      /* XXX - why do we set this every time through the loop?  And why do
	 it if SIGINT is trapped in an interactive shell? */
      if (interactive_shell && signal_is_ignored (SIGINT) == 0 && signal_is_trapped (SIGINT) == 0)
	set_signal_handler (SIGINT, bash_tramp_sigint);

      if (code != NOT_JUMPED)
	{
	  indirection_level = our_indirection_level;

	  switch (code)
	    {
	      /* Some kind of throw to top_level has occurred. */
	    case ERREXIT:
	      /* POSIX says to exit on error "as if by executing the
		 exit special built-in utility with no arguments," so we
		 don't reset any local contexts and keep the execution
		 context in a shell function if we were executing one. */
	      if (exit_immediately_on_error && posixly_correct == 0)
		reset_local_contexts ();	/* not in a function */
	    case FORCE_EOF:
	    case EXITPROG:
	    case EXITBLTIN:
	      current_command = (COMMAND *)NULL;
	      EOF_Reached = EOF;
	      goto exec_done;

	    case DISCARD:
	      /* Make sure the exit status is reset to a non-zero value, but
		 leave existing non-zero values (e.g., > 128 on signal)
		 alone. */
	      if (last_command_exit_value == 0)
		set_exit_status (EXECUTION_FAILURE);
	      if (subshell_environment)
		{
		  current_command = (COMMAND *)NULL;
		  EOF_Reached = EOF;
		  goto exec_done;
		}
	      /* Obstack free command elements, etc. */
	      if (current_command)
		{
		  dispose_command (current_command);
		  current_command = (COMMAND *)NULL;
		}

	      restore_sigmask ();
	      break;

	    default:
	      command_error ("reader_loop", CMDERR_BADJUMP, code, 0);
	    }
	}

      executing = 0;
      if (temporary_env)
	dispose_used_env_vars ();

#if defined (ultrix) && defined (mips)
      /* Attempt to reclaim memory allocated with alloca (). */
      (void) alloca (0);
#endif

      if (read_command () == 0)
	{
	  if (interactive_shell == 0 && read_but_dont_execute)
	    {
	      set_exit_status (last_command_exit_value);
	      dispose_command (global_command);
	      global_command = (COMMAND *)NULL;
	    }
	  else if (current_command = global_command)
	    {
	      global_command = (COMMAND *)NULL;

	      current_command_number++;

	      executing = 1;
	      stdin_redir = 0;

	      execute_command (current_command);

	    exec_done:
	      QUIT;

	      if (current_command)
		{
		  dispose_command (current_command);
		  current_command = (COMMAND *)NULL;
		}
	    }
	  if (EOF_Reached && interactive && ignoreeof && parse_and_execute_level == 0 && code != EXITBLTIN)
	    {
	      if (handle_ignoreeof (1))
		EOF_Reached = 0;
	    }
	}
      else
	{
	  /* Parse error, maybe discard rest of stream if not interactive. */
	  if (interactive == 0)
	    EOF_Reached = EOF;
	}
      if (just_one_command)
	EOF_Reached = EOF;
    }
  indirection_level--;
  return (last_command_exit_value);
}

/* Pretty print shell scripts */
int
Bash::pretty_print_loop (void)
{
  COMMAND *current_command;
  char *command_to_print;
  int code;
  int global_posix_mode, last_was_newline;

  global_posix_mode = posixly_correct;
  last_was_newline = 0;
  unset_readahead_token ();
  while (EOF_Reached == 0)
    {
      code = setjmp_nosigs (top_level);
      if (code)
        return (EXECUTION_FAILURE);
      if (read_command() == 0)
	{
	  current_command = global_command;
	  global_command = 0;
	  posixly_correct = 1;			/* print posix-conformant */
	  if (current_command && (command_to_print = make_command_string (current_command)))
	    {
	      fprintf (sh_stdout, "%s\n", command_to_print);	/* for now */
	      last_was_newline = 0;
	    }
	  else if (last_was_newline == 0)
	    {
	       fprintf (sh_stdout, "\n");
	       last_was_newline = 1;
	    }
	  posixly_correct = global_posix_mode;
	  dispose_command (current_command);
	}
      else
	return (EXECUTION_FAILURE);
    }
    
  return (EXECUTION_SUCCESS);
}

/* stage 6 (DESIGN.md 6, blocking points row): TMOUT is an instance
   deadline checked by the input wait (Bash::check_input_deadline), not a
   process SIGALRM. */
void
Bash::input_tmout_expired (void)
{
  char *msg;

  msg = _("\007timed out waiting for input: auto-logout\n");
  write (stdiofd[1], msg, strlen (msg));

  bash_logout ();	/* run ~/.bash_logout if this is a login shell */
  jump_to_top_level (EXITPROG);
}

       sighandler
Bash::alrm_catcher(int i)
{
  input_tmout_expired ();
  SIGRETURN (0);
}

void
Bash::check_input_deadline (int fd)
{
  if (sh_input_tmout == 0)
    return;

  for (;;)
    {
      struct timespec now, rem;
      int r;

      if (clock_gettime (CLOCK_MONOTONIC, &now) < 0)
	return;
      rem.tv_sec = sh_input_deadline.tv_sec - now.tv_sec;
      rem.tv_nsec = sh_input_deadline.tv_nsec - now.tv_nsec;
      if (rem.tv_nsec < 0)
	{
	  rem.tv_sec--;
	  rem.tv_nsec += 1000000000;
	}
      if (rem.tv_sec < 0)
	input_tmout_expired ();
      r = sh_poll_fd (fd, &rem, NULL);
      if (r > 0)
	return;
      if (r < 0 && errno == EINTR)
	{
	  QUIT;
	  run_pending_traps ();
	  continue;
	}
      if (r < 0)
	return;
    }
}

/* Call the YACC-generated parser and return the status of the parse.
   Input is read from the current input stream (bash_input).  yyparse
   leaves the parsed command in the global variable GLOBAL_COMMAND. */
int
Bash::parse_command (void)
{
  int r, old_parsing;

  need_here_doc = 0;
  if ((parser_state & (PST_CMDSUBST|PST_FUNSUBST)) == 0)
    run_pending_traps ();

  /* Report finished jobs before the primary prompt.  The tests are a
     combination of SHOULD_PROMPT() and prompt_again() from parse.y, which
     are the conditions under which the prompt is actually printed. */
  if (interactive && bash_input.type != st_string && parser_expanding_alias() == 0)
    {
      notify_and_cleanup (-1);
    }

  old_parsing = parsing_command;
  parsing_command = 1;
  current_command_line_count = 0;
  r = yyparse ();

  if (need_here_doc)
    gather_here_documents ();
  parsing_command = old_parsing;

  return (r);
}

/* Read and parse a command, returning the status of the parse.  The command
   is left in the globval variable GLOBAL_COMMAND for use by reader_loop.
   This is where the shell timeout code is executed. */
int
Bash::read_command (void)
{
  SHELL_VAR *tmout_var;
  int tmout_len, result;

  set_current_prompt_level (1);
  global_command = (COMMAND *)NULL;

  /* Only do timeouts if interactive. */
  tmout_var = (SHELL_VAR *)NULL;
  tmout_len = 0;

  if (interactive)
    {
      tmout_var = find_variable ("TMOUT");

      if (tmout_var && var_isset (tmout_var))
	{
	  tmout_len = atoi (value_cell (tmout_var));
	  if (tmout_len > 0)
	    {
	      if (clock_gettime (CLOCK_MONOTONIC, &sh_input_deadline) == 0)
		{
		  sh_input_deadline.tv_sec += tmout_len;
		  sh_input_tmout = 1;
		}
	    }
	}
    }

  QUIT;

  current_command_line_count = 0;
  result = parse_command ();

  if (interactive && tmout_var && (tmout_len > 0))
    sh_input_tmout = 0;

  return (result);
}
