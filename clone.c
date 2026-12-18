/* clone.c - stage 7 (DESIGN.md 6.3): shell code that forked runs as a clone
   of the instance on its own thread.

   A clone is a fresh Bash object built from its parent's state (on the
   parent's thread, before the thread starts) and run on a pthread.  At the
   very start of the thread it calls unshare(CLONE_FILES): the kernel gives
   it a private copy of the calling thread's fd table, exactly the descriptor
   isolation a fork produced, so every close/dup2/open/pipe of the clone is
   its own.  The parent waits for that unshare before returning the clone's
   virtual pid, so the snapshot matches a fork at the same point.

   The clone gets a virtual pid (above the host's pid_max) in a small
   registry owned by the root instance: $$ stays the host shell's pid,
   BASHPID and $! of a shell-code job are virtual, and kill/wait resolve
   them through the job table and the registry.  The clone ends through its
   own exit boundary (sh_exit_jmp); its exit status is stored in the shared
   handle and the parent's epoll is woken with an eventfd, so waitchld reaps
   it like any other child (sh_reap_child joins the thread).

   Semantics (DESIGN.md 6.3, as implemented for the first stage 7 slice):
   - $$ / $PPID are the host instance's (copied from the parent, as in a
     forked subshell); $BASHPID and the pid of a shell-code job are the
     clone's virtual pid.
   - exit (and a fatal signal's default action) ends the clone through its
     own longjmp boundary; a signal death is reported to the parent as a
     signaled child (WIFSIGNALED), an explicit exit as WIFEXITED.
   - real signals belong to the host: a clone thread blocks them, so
     kill(kill $$) reaches the host instance's dispatcher.  kill of a
     virtual pid (a clone's BASHPID/$!) records it in that clone's pending
     set and wakes its eventfd; the clone dispatches it on its own thread at
     the next QUIT/blocking point.  Another process cannot signal a clone
     (it has no real pid).
   - a clone starts with no children and an empty job table; its children
     are waited on only by it.  The parent sees the clone in its job table
     under the virtual pid, so wait, wait -n, $!, jobs and kill work; a
     clone's own wait sees only the children it started.
   - shell_execve in a clone does not execve the host: the command runs in
     a spawn child, the clone waits for it, and the clone ends with its
     status (the `exec` builtin / no-fork last-command semantics).
   - the state copy is deep (variables, arrays, functions' ASTs, aliases,
     hash table, traps, positional parameters, options, umask/rlimits,
     cwd directory fd, environment); parser/input buffers, unwind frames,
     object caches and job/fifo lists are fresh.  It is not copy-on-write
     yet: copying functions copies their trees. */

#include "bash_class.h"
#include <pthread.h>
#include <sys/eventfd.h>
#include <new>
#include <stdarg.h>
#include <dlfcn.h>

#define SH_CLONE_WAKE_FD 801

#ifndef CLONE_FILES
#  define CLONE_FILES 0x00000400
#endif
#ifndef CLONE_VM
#  define CLONE_VM 0x00000100
#endif
#ifndef CLONE_FS
#  define CLONE_FS 0x00000200
#endif
#ifndef CLONE_SIGHAND
#  define CLONE_SIGHAND 0x00000800
#endif
#ifndef CLONE_THREAD
#  define CLONE_THREAD 0x00010000
#endif
#ifndef CLONE_SYSVSEM
#  define CLONE_SYSVSEM 0x00040000
#endif
#ifndef CLONE_SETTLS
#  define CLONE_SETTLS 0x00080000
#endif
#ifndef CLONE_CHILD_CLEARTID
#  define CLONE_CHILD_CLEARTID 0x00200000
#endif
#ifndef CLONE_CHILD_SETTID
#  define CLONE_CHILD_SETTID 0x01000000
#endif
#ifndef SYS_clone
#  define SYS_clone 56
#endif
#ifndef SYS_exit
#  define SYS_exit 60
#endif
#ifndef SYS_mmap
#  define SYS_mmap 9
#endif
#ifndef SYS_munmap
#  define SYS_munmap 11
#endif
#ifndef SYS_mprotect
#  define SYS_mprotect 10
#endif
#ifndef SYS_futex
#  define SYS_futex 202
#endif
#ifndef FUTEX_WAIT
#  define FUTEX_WAIT 0
#endif
#ifndef PROT_NONE
#  define PROT_NONE 0
#endif
#ifndef PROT_READ
#  define PROT_READ 1
#endif
#ifndef PROT_WRITE
#  define PROT_WRITE 2
#endif
#ifndef MAP_PRIVATE
#  define MAP_PRIVATE 0x02
#endif
#ifndef MAP_ANONYMOUS
#  define MAP_ANONYMOUS 0x20
#endif
#ifndef MAP_STACK
#  define MAP_STACK 0x20000
#endif

/* We create the clone thread with the raw clone(2) syscall rather than
   pthread_create: no CLONE_FILES gives the new task its own copy of the
   caller's fd table (the fork snapshot), and unshare(CLONE_FILES) is not
   needed (the Docker builder's seccomp profile denies unshare).  The thread
   gets its own glibc TLS block from _dl_allocate_tls (resolved with
   dlvsym), with the TCB self pointers and multiple_threads set and the
   parent's stack/pointer guards copied. */
extern "C" long
sh_clone_thread_raw (unsigned long flags, void *stack, void *tls,
		     void (*fn) (void *), void *arg, int *ctid);

__asm__ (
".text\n\t"
".globl sh_clone_thread_raw\n\t"
".type sh_clone_thread_raw, @function\n\t"
"sh_clone_thread_raw:\n\t"
"pushq %rbx\n\t"
"pushq %r12\n\t"
"pushq %r13\n\t"
"pushq %r14\n\t"
"pushq %r15\n\t"
"movq %rsi, %r12\n\t"
"movq %rcx, %r13\n\t"
"movq %r8, %r14\n\t"
"movq %rdi, %rbx\n\t"
"movq %rdx, %r8\n\t"
"movq %r9, %r10\n\t"
"movq %r12, %rsi\n\t"
"movq %rbx, %rdi\n\t"
"xorl %edx, %edx\n\t"
"movl $56, %eax\n\t"
"syscall\n\t"
"testq %rax, %rax\n\t"
"jne 1f\n\t"
"movq %r12, %rsp\n\t"
"xorl %ebp, %ebp\n\t"
"movq %r14, %rdi\n\t"
"call *%r13\n\t"
"xorl %edi, %edi\n\t"
"movl $60, %eax\n\t"
"syscall\n\t"
"hlt\n\t"
"1:\n\t"
"popq %r15\n\t"
"popq %r14\n\t"
"popq %r13\n\t"
"popq %r12\n\t"
"popq %rbx\n\t"
"ret\n\t"
".size sh_clone_thread_raw, .-sh_clone_thread_raw\n\t"
);


/* ------------------------------------------------------------------ */
/* virtual pids (clone instances; above the host's pid_max)            */
/* ------------------------------------------------------------------ */

static Bash *
sh_vpid_root (Bash *b)
{
  return (b->sh_root != (Bash *)NULL) ? b->sh_root : b;
}

void
Bash::sh_vpid_lock_acquire (void)
{
  Bash *r = sh_vpid_root (this);
  while (__atomic_exchange_n (&r->sh_vpid_lock, 1, __ATOMIC_ACQUIRE))
    ;
}

void
Bash::sh_vpid_lock_release (void)
{
  Bash *r = sh_vpid_root (this);
  __atomic_store_n (&r->sh_vpid_lock, 0, __ATOMIC_RELEASE);
}

/* stage 8 (DESIGN.md 8, Q7): virtual ids are allocated process-wide, above
   the kernel's pid_max, so that the $$ / $PPID of different instances and
   the clones of all of them never collide (the Q7 rationale: /tmp/x.$$
   names a file per instance).  pid_max is read once; the next id is a
   process-wide atomic counter. */
static volatile long sh_vpid_global_base = 0;
static volatile long sh_vpid_global_next = 0;
static volatile int sh_vpid_global_lock = 0;

static long
sh_vpid_global_pid_max (void)
{
  long pm = 4194304L;
  int fd;

  fd = openat (AT_FDCWD, "/proc/sys/kernel/pid_max", O_RDONLY | O_CLOEXEC);
  if (fd >= 0)
    {
      char buf[32];
      ssize_t n = read (fd, buf, sizeof buf - 1);
      close (fd);
      if (n > 0)
	{
	  buf[n] = '\0';
	  {
	    long v = strtol (buf, (char **)NULL, 10);
	    if (v > pm)
	      pm = v;
	  }
	}
    }
  if (pm > 0x30000000L)
    pm = 0x30000000L;
  return pm;
}

static void
sh_vpid_global_init (void)
{
  if (__atomic_load_n (&sh_vpid_global_base, __ATOMIC_ACQUIRE))
    return;
  while (__atomic_exchange_n (&sh_vpid_global_lock, 1, __ATOMIC_ACQUIRE))
    ;
  if (!__atomic_load_n (&sh_vpid_global_base, __ATOMIC_ACQUIRE))
    {
      long base = sh_vpid_global_pid_max () + 1000;
      __atomic_store_n (&sh_vpid_global_next, base, __ATOMIC_RELEASE);
      __atomic_store_n (&sh_vpid_global_base, base, __ATOMIC_RELEASE);
    }
  __atomic_store_n (&sh_vpid_global_lock, 0, __ATOMIC_RELEASE);
}

pid_t
Bash::sh_vpid_alloc (void)
{
  sh_vpid_global_init ();
  return (pid_t) __atomic_fetch_add (&sh_vpid_global_next, 1, __ATOMIC_RELAXED);
}

void
Bash::sh_vpid_register (pid_t pid, Bash *inst)
{
  Bash *r = sh_vpid_root (this);

  sh_vpid_lock_acquire ();
  if (r->sh_nvpids >= r->sh_vpids_cap)
    {
      int ncap = r->sh_vpids_cap ? r->sh_vpids_cap * 2 : 16;
      r->sh_vpids = (struct sh_vpid_slot *)realloc ((void *)r->sh_vpids,
		      ncap * sizeof (struct sh_vpid_slot));
      r->sh_vpids_cap = ncap;
    }
  if (r->sh_vpids)
    {
      r->sh_vpids[r->sh_nvpids].pid = pid;
      r->sh_vpids[r->sh_nvpids].inst = inst;
      r->sh_nvpids++;
    }
  sh_vpid_lock_release ();
}

void
Bash::sh_vpid_unregister (pid_t pid)
{
  Bash *r = sh_vpid_root (this);
  int i;

  sh_vpid_lock_acquire ();
  for (i = 0; i < r->sh_nvpids; i++)
    if (r->sh_vpids[i].pid == pid)
      {
	r->sh_vpids[i] = r->sh_vpids[r->sh_nvpids - 1];
	r->sh_nvpids--;
	break;
      }
  sh_vpid_lock_release ();
}

Bash *
Bash::sh_vpid_lookup (pid_t pid)
{
  Bash *r = sh_vpid_root (this);
  int i;
  Bash *b = (Bash *)NULL;

  sh_vpid_lock_acquire ();
  for (i = 0; i < r->sh_nvpids; i++)
    if (r->sh_vpids[i].pid == pid)
      {
	b = r->sh_vpids[i].inst;
	break;
      }
  sh_vpid_lock_release ();
  return b;
}

static int
sh_vpid_is_virtual (Bash *r, pid_t pid)
{
  (void)r;
  sh_vpid_global_init ();
  if (pid <= 0)
    return 0;
  return ((long) pid >= __atomic_load_n (&sh_vpid_global_base, __ATOMIC_ACQUIRE));
}

/* ------------------------------------------------------------------ */
/* clone object state                                                  */
/* ------------------------------------------------------------------ */

/* Copy a char** vector (NULL-terminated). */
static char **
sh_clone_strvec (Bash *b, char **v)
{
  char **n;
  size_t len;
  size_t i;

  if (v == (char **)NULL)
    return (char **)NULL;
  len = b->strvec_len (v);
  n = b->strvec_create (len + 1);
  for (i = 0; i < len; i++)
    n[i] = v[i] ? (char *)b->xmalloc (strlen (v[i]) + 1) : (char *)NULL;
  for (i = 0; i < len; i++)
    if (n[i])
      strcpy (n[i], v[i]);
  n[len] = (char *)NULL;
  return n;
}

/* Copy a string allocated with xmalloc. */
static char *
sh_clone_str (Bash *b, const char *s)
{
  char *r;

  if (s == (const char *)NULL)
    return (char *)NULL;
  r = (char *)b->xmalloc (strlen (s) + 1);
  strcpy (r, s);
  return r;
}

void
Bash::clone_free_funcdef_data (PTR_T f)
{
  if (f)
    dispose_function_def ((FUNCTION_DEF *)f);
}

void
Bash::clone_dispose (void)
{
  /* stage 7, first increment: the clone's copied state is released when the
     parent joins it; the deep copy is limited to what clone_state_from
     allocates. */
  int i;

  if (sh_clone_owned_command)
    {
      dispose_command (sh_clone_owned_command);
      sh_clone_owned_command = (COMMAND *)NULL;
    }
  if (sh_clone_owned_fds)
    {
      dispose_fd_bitmap (sh_clone_owned_fds);
      sh_clone_owned_fds = (struct fd_bitmap *)NULL;
    }
  if (sh_clone_owned_arg)
    {
      if (sh_clone_owned_arg_dispose)
	(this->*sh_clone_owned_arg_dispose) (sh_clone_owned_arg);
      else
	free (sh_clone_owned_arg);
      sh_clone_owned_arg = (void *)NULL;
      sh_clone_owned_arg_dispose = (void (Bash::*)(void *))NULL;
    }

  if (shell_variables)
    {
      VAR_CONTEXT *vc = shell_variables, *nx;
      while (vc)
	{
	  nx = vc->down;
	  if (vc->table)
	    {
	      hash_flush (vc->table, &Bash::free_variable_hash_data);
	      hash_dispose (vc->table);
	    }
	  if (vc->name && vc->name != (char *)NULL)
	    {
	      /* context names are savestring'ed */
	      free (vc->name);
	    }
	  free (vc);
	  vc = nx;
	}
      shell_variables = global_variables = NULL;
    }
  if (shell_functions)
    {
      hash_flush (shell_functions, &Bash::free_variable_hash_data);
      hash_dispose (shell_functions);
      shell_functions = NULL;
    }
  if (shell_function_defs)
    {
      hash_flush (shell_function_defs, &Bash::clone_free_funcdef_data);
      hash_dispose (shell_function_defs);
      shell_function_defs = NULL;
    }
  if (aliases)
    {
      hash_flush (aliases, &Bash::free_alias_data);
      hash_dispose (aliases);
      aliases = NULL;
    }
  if (hashed_filenames)
    {
      hash_flush (hashed_filenames, &Bash::phash_freedata);
      hash_dispose (hashed_filenames);
      hashed_filenames = NULL;
    }
  if (invalid_env)
    {
      hash_flush (invalid_env, &Bash::free_variable_hash_data);
      hash_dispose (invalid_env);
      invalid_env = NULL;
    }
  if (temporary_env)
    {
      hash_flush (temporary_env, &Bash::free_variable_hash_data);
      hash_dispose (temporary_env);
      temporary_env = NULL;
    }
  for (i = 0; i < BASH_NSIG; i++)
    if (trap_list[i] && trap_list[i] != (char *)DEFAULT_SIG &&
	trap_list[i] != (char *)IGNORE_SIG &&
	trap_list[i] != (char *)IMPOSSIBLE_TRAP_HANDLER)
      free (trap_list[i]);
  /* Simplicity over leak-freedom for the copied scalar strings: the child
     may free or replace any of them while it runs (cd's current directory,
     BASH_COMMAND, xtrace buffers, positional parameters), so they are left
     to the process lifetime instead of freed here. */
  /* exported / launch env vectors: export_env's elements may have been
     replaced by the child with non-owned pointers (put_command_name_into_env
     etc), so only the vector itself is ours */
  if (export_env)
    free (export_env);
  if (sh_launch_env && sh_launch_env != shell_environment)
    {
      char **vp;
      for (vp = sh_launch_env; *vp; vp++)
	free (*vp);
      free (sh_launch_env);
    }
  if (shell_environment)
    {
      char **vp;
      for (vp = shell_environment; *vp; vp++)
	free (*vp);
      free (shell_environment);
    }
  if (subshell_argv)
    {
      char **vp;
      for (vp = subshell_argv; vp < subshell_argv + subshell_argc; vp++)
	if (vp != subshell_argv || subshell_argv[0] != shell_name)
	  free (*vp);
      free (subshell_argv);
    }
  if (subshell_envp)
    {
      char **vp;
      for (vp = subshell_envp; *vp; vp++)
	free (*vp);
      free (subshell_envp);
    }
  if (bash_tilde_prefixes)
    {
      /* only the array itself was allocated; the entries are literals */
      free (bash_tilde_prefixes);
    }
  if (bash_tilde_prefixes2)
    free (bash_tilde_prefixes2);
  if (bash_tilde_suffixes)
    free (bash_tilde_suffixes);
  if (bash_tilde_suffixes2)
    free (bash_tilde_suffixes2);
  if (rest_of_args)
    dispose_words (rest_of_args);
  if (dollar_arg_stack)
    free (dollar_arg_stack);
  if (group_array)
    free (group_array);
  if (static_shell_builtins)
    free (static_shell_builtins);
  if (sh_children)
    free (sh_children);
  if (dev_fd_list)
    {
      free (dev_fd_list);
      dev_fd_list = (pid_t *)NULL;
    }
}

void *
Bash::clone_var_copy (void *v)
{
  return (void *)clone_shell_var ((SHELL_VAR *)v);
}

void *
Bash::clone_alias_copy (void *a)
{
  alias_t *old = (alias_t *)a;
  alias_t *n;

  if (old == (alias_t *)NULL)
    return (void *)NULL;
  n = (alias_t *)xmalloc (sizeof (alias_t));
  n->name = savestring (old->name);
  n->value = old->value ? savestring (old->value) : (char *)NULL;
  n->flags = old->flags;
  return (void *)n;
}

void *
Bash::clone_pathdata_copy (void *d)
{
  PATH_DATA *old = (PATH_DATA *)d;
  PATH_DATA *n;

  if (old == (PATH_DATA *)NULL)
    return (void *)NULL;
  n = (PATH_DATA *)xmalloc (sizeof (PATH_DATA));
  n->path = old->path ? savestring (old->path) : (char *)NULL;
  n->flags = old->flags;
  return (void *)n;
}

void *
Bash::clone_funcdef_copy (void *f)
{
  if (f == (void *)NULL)
    return (void *)NULL;
  return (void *)copy_function_def ((FUNCTION_DEF *)f);
}

SHELL_VAR *
Bash::clone_shell_var (SHELL_VAR *var)
{
  SHELL_VAR *nv;

  if (var == (SHELL_VAR *)NULL)
    return (SHELL_VAR *)NULL;
  nv = (SHELL_VAR *)xmalloc (sizeof (SHELL_VAR));
  nv->name = savestring (var->name);
  nv->value = (char *)NULL;
  nv->exportstr = COPY_EXPORTSTR (var);
  nv->dynamic_value = var->dynamic_value;
  nv->assign_func = var->assign_func;
  nv->attributes = var->attributes;
  nv->context = var->context;
  if (function_p (var))
    var_setfunc (nv, copy_command (function_cell (var)));
#if defined (ARRAY_VARS)
  else if (array_p (var))
    var_setarray (nv, array_copy (array_cell (var)));
  else if (assoc_p (var))
    var_setassoc (nv, hash_copy (assoc_cell (var), (sh_copy_func_t )NULL));
#endif
  else if (value_cell (var))
    var_setvalue (nv, savestring (value_cell (var)));
  else
    var_setvalue (nv, (char *)NULL);
  return nv;
}

void
Bash::clone_copy_variables (Bash &p)
{
  VAR_CONTEXT *src, *prev, *newtop, *nc;
  int seen_global = 0;

  prev = (VAR_CONTEXT *)NULL;
  newtop = (VAR_CONTEXT *)NULL;
  for (src = p.shell_variables; src; src = src->down)
    {
      nc = (VAR_CONTEXT *)xmalloc (sizeof (VAR_CONTEXT));
      nc->name = src->name ? savestring (src->name) : (char *)NULL;
      nc->scope = src->scope;
      nc->flags = src->flags;
      nc->up = prev;
      nc->down = (VAR_CONTEXT *)NULL;
      nc->table = src->table ? hash_copy (src->table, &Bash::clone_var_copy) : (HASH_TABLE *)NULL;
      if (prev)
	prev->down = nc;
      else
	newtop = nc;
      if (src == p.global_variables)
	{
	  global_variables = nc;
	  seen_global = 1;
	}
      prev = nc;
    }
  shell_variables = newtop;
  if (!seen_global)
    global_variables = newtop;

  shell_functions = p.shell_functions ? hash_copy (p.shell_functions, &Bash::clone_var_copy) : (HASH_TABLE *)NULL;
  shell_function_defs = p.shell_function_defs ? hash_copy (p.shell_function_defs, &Bash::clone_funcdef_copy) : (HASH_TABLE *)NULL;
  temporary_env = p.temporary_env ? hash_copy (p.temporary_env, &Bash::clone_var_copy) : (HASH_TABLE *)NULL;
  invalid_env = p.invalid_env ? hash_copy (p.invalid_env, &Bash::clone_var_copy) : (HASH_TABLE *)NULL;

  last_table_searched = (HASH_TABLE *)NULL;
  last_context_searched = (VAR_CONTEXT *)NULL;
  this_shell_function = (p.this_shell_function && p.this_shell_function->name)
			  ? find_function (p.this_shell_function->name)
			  : (SHELL_VAR *)NULL;
  ifs_var = (SHELL_VAR *)NULL;
  ifs_value = (char *)NULL;
  sv_ifs ("IFS");
}

void
Bash::clone_copy_traps (Bash &p)
{
  int i;

  for (i = 0; i < BASH_NSIG; i++)
    {
      sigmodes[i] = p.sigmodes[i];
      if (p.trap_list[i] && p.trap_list[i] != (char *)DEFAULT_SIG &&
	  p.trap_list[i] != (char *)IGNORE_SIG &&
	  p.trap_list[i] != (char *)IMPOSSIBLE_TRAP_HANDLER)
	trap_list[i] = savestring (p.trap_list[i]);
      else
	trap_list[i] = p.trap_list[i];
    }
  for (i = 0; i < NSIG; i++)
    {
      original_signals[i] = p.original_signals[i];
      sh_sig_handlers[i] = p.sh_sig_handlers[i];
      sh_sig_pending[i] = 0;
      pending_traps[i] = 0;
    }
  sh_sig_pending_any = 0;
  catch_flag = 0;
  trapped_signal_received = 0;
}

void
Bash::clone_copy_strings (Bash &p)
{
  int i;

  the_current_working_directory = sh_clone_str (this, p.the_current_working_directory);
  saved_posix_vars = sh_clone_str (this, p.saved_posix_vars);
  default_locale = sh_clone_str (this, p.default_locale);
  lc_all = sh_clone_str (this, p.lc_all);
  lang = sh_clone_str (this, p.lang);
  if (p.the_printed_command)
    {
      size_t need = strlen (p.the_printed_command) + 1;
      the_printed_command_size = need > p.the_printed_command_size ? need : p.the_printed_command_size;
      the_printed_command = (char *)xmalloc (the_printed_command_size);
      strcpy (the_printed_command, p.the_printed_command);
    }
  else
    {
      the_printed_command = (char *)NULL;
      the_printed_command_size = 0;
    }
  the_printed_command_except_trap = sh_clone_str (this, p.the_printed_command_except_trap);
  this_command_name = sh_clone_str (this, p.this_command_name);
  indirection_string = sh_clone_str (this, p.indirection_string);
  indirection_stringsiz = indirection_string ? strlen (indirection_string) + 1 : 0;
  indentation_string = sh_clone_str (this, p.indentation_string);
  indentation_size = indentation_string ? strlen (indentation_string) + 1 : 0;
  current_host_name = sh_clone_str (this, p.current_host_name);
  bashrc_file = sh_clone_str (this, p.bashrc_file);
  exec_argv0 = sh_clone_str (this, p.exec_argv0);
  command_execution_string = sh_clone_str (this, p.command_execution_string);
  shell_script_filename = sh_clone_str (this, p.shell_script_filename);
  sys_tmpdir = sh_clone_str (this, p.sys_tmpdir);
  line_read_buffer = (char *)NULL;
  line_read_buffer_size = 0;
  job_status_temp = sh_clone_str (this, p.job_status_temp);
  sh_stat_pbuf = sh_clone_str (this, p.sh_stat_pbuf);
  group_list_vector = sh_clone_strvec (this, p.group_list_vector);
  groupset_vector = sh_clone_strvec (this, p.groupset_vector);
  ucm_match_list = sh_clone_strvec (this, p.ucm_match_list);
  group_array_iarray = (int *)NULL;
  if (p.group_array_iarray && p.maxgroups > 0)
    {
      group_array_iarray = (int *)xmalloc (p.maxgroups * sizeof (int));
      memcpy (group_array_iarray, p.group_array_iarray, p.maxgroups * sizeof (int));
    }
  if (p.group_array && p.ngroups > 0)
    {
      group_array = (GETGROUPS_T *)xmalloc (p.ngroups * sizeof (GETGROUPS_T));
      memcpy (group_array, p.group_array, p.ngroups * sizeof (GETGROUPS_T));
    }
  else
    group_array = (GETGROUPS_T *)NULL;

  static_shell_name = sh_clone_str (this, p.static_shell_name);
  shell_name = (p.shell_name == p.static_shell_name && static_shell_name)
		? static_shell_name
		: sh_clone_str (this, p.shell_name);

  shell_environment = sh_clone_strvec (this, p.shell_environment);
  export_env = sh_clone_strvec (this, p.export_env);
  if (export_env)
    {
      size_t elen = strvec_len (export_env);
      export_env_size = elen + 1;
      export_env_index = (p.export_env_index <= elen) ? p.export_env_index : (int)elen;
    }
  else
    {
      export_env_size = 0;
      export_env_index = 0;
    }
  sh_launch_env = (p.sh_launch_env == p.shell_environment) ? shell_environment
							  : sh_clone_strvec (this, p.sh_launch_env);
  subshell_envp = sh_clone_strvec (this, p.subshell_envp);
  subshell_argv = (char **)NULL;
  if (p.subshell_argv)
    {
      subshell_argv = (char **)xmalloc ((p.subshell_argc + 1) * sizeof (char *));
      for (i = 0; i <= p.subshell_argc; i++)
	subshell_argv[i] = (i < p.subshell_argc && p.subshell_argv[i])
			    ? savestring (p.subshell_argv[i]) : (char *)NULL;
    }

  if (p.pushd_directory_list)
    {
      pushd_directory_list = (char **)xmalloc (p.directory_list_size * sizeof (char *));
      for (i = 0; i < (int)p.directory_list_size; i++)
	pushd_directory_list[i] = sh_clone_str (this, p.pushd_directory_list[i]);
    }
  else
    pushd_directory_list = (char **)NULL;

  if (p.tempvar_list)
    {
      size_t n = p.tvlist_ind + 1;
      tempvar_list = (char **)xmalloc (n * sizeof (char *));
      for (i = 0; i < (int)n; i++)
	tempvar_list[i] = sh_clone_str (this, p.tempvar_list[i]);
    }
  else
    tempvar_list = (char **)NULL;

  if (p.dev_fd_list)
    {
      /* the child's own copy of the procsub bookkeeping; the inherited fds
	 themselves live in the private fd table */
      dev_fd_list = (pid_t *)xmalloc ((p.totfds ? p.totfds : 1) * sizeof (pid_t));
      memcpy (dev_fd_list, p.dev_fd_list, (p.totfds ? p.totfds : 1) * sizeof (pid_t));
    }
  else
    dev_fd_list = (pid_t *)NULL;

  for (i = 0; i < 10; i++)
    dollar_vars[i] = sh_clone_str (this, p.dollar_vars[i]);
  rest_of_args = p.rest_of_args ? copy_word_list (p.rest_of_args) : (WORD_LIST *)NULL;

  if (p.dollar_arg_stack && p.dollar_arg_stack_index > 0)
    {
      int k;
      dollar_arg_stack = (struct saved_dollar_vars *)
	xmalloc ((p.dollar_arg_stack_index + 1) * sizeof (struct saved_dollar_vars));
      dollar_arg_stack_slots = p.dollar_arg_stack_index + 1;
      dollar_arg_stack_index = p.dollar_arg_stack_index;
      for (k = 0; k < dollar_arg_stack_index; k++)
	{
	  dollar_arg_stack[k].count = p.dollar_arg_stack[k].count;
	  dollar_arg_stack[k].rest = p.dollar_arg_stack[k].rest
				      ? copy_word_list (p.dollar_arg_stack[k].rest)
				      : (WORD_LIST *)NULL;
	  if (p.dollar_arg_stack[k].first_ten)
	    {
	      int j;
	      dollar_arg_stack[k].first_ten = (char **)xmalloc (10 * sizeof (char *));
	      dollar_arg_stack[k].first_ten[0] = (char *)NULL;
	      for (j = 1; j < 10; j++)
		dollar_arg_stack[k].first_ten[j] = p.dollar_arg_stack[k].first_ten[j]
						    ? savestring (p.dollar_arg_stack[k].first_ten[j])
						    : (char *)NULL;
	    }
	  else
	    dollar_arg_stack[k].first_ten = (char **)NULL;
	}
      dollar_arg_stack[dollar_arg_stack_index].first_ten = (char **)NULL;
      dollar_arg_stack[dollar_arg_stack_index].rest = (WORD_LIST *)NULL;
      dollar_arg_stack[dollar_arg_stack_index].count = 0;
    }
  else
    {
      dollar_arg_stack = (struct saved_dollar_vars *)NULL;
      dollar_arg_stack_slots = 0;
      dollar_arg_stack_index = 0;
    }

  hashed_filenames = p.hashed_filenames ? hash_copy (p.hashed_filenames, &Bash::clone_pathdata_copy) : (HASH_TABLE *)NULL;
  aliases = p.aliases ? hash_copy (p.aliases, &Bash::clone_alias_copy) : (HASH_TABLE *)NULL;

  /* tilde prefix/suffix tables: each instance owns its arrays */
  bash_tilde_prefixes = sh_clone_strvec (this, p.bash_tilde_prefixes);
  bash_tilde_prefixes2 = sh_clone_strvec (this, p.bash_tilde_prefixes2);
  bash_tilde_suffixes = sh_clone_strvec (this, p.bash_tilde_suffixes);
  bash_tilde_suffixes2 = sh_clone_strvec (this, p.bash_tilde_suffixes2);
  for (i = 0; i < 4; i++)
    {
      char ***pp = (i == 0) ? &tilde_additional_prefixes : (i == 1) ? &tilde_additional_suffixes : (char ***)NULL;
      char **sp;
      char **np;
      if (i == 0) { sp = p.tilde_additional_prefixes; }
      else if (i == 1) { sp = p.tilde_additional_suffixes; }
      else break;
      if (sp == p.bash_tilde_prefixes) np = bash_tilde_prefixes;
      else if (sp == p.bash_tilde_prefixes2) np = bash_tilde_prefixes2;
      else if (sp == p.bash_tilde_suffixes) np = bash_tilde_suffixes;
      else if (sp == p.bash_tilde_suffixes2) np = bash_tilde_suffixes2;
      else if (sp == p.default_prefixes) np = (char **)default_prefixes;
      else if (sp == p.default_suffixes) np = (char **)default_suffixes;
      else np = (char **)NULL;
      *pp = np;
    }

  ps1_prompt = sh_clone_str (this, p.ps1_prompt);
  ps2_prompt = sh_clone_str (this, p.ps2_prompt);
  current_prompt_string = sh_clone_str (this, p.current_prompt_string);
  primary_prompt = sh_clone_str (this, p.primary_prompt);
  secondary_prompt = sh_clone_str (this, p.secondary_prompt);
  shell_input_line_property = (char *)NULL;
  shell_input_line_propsize = 0;
  current_decoded_prompt = sh_clone_str (this, p.current_decoded_prompt);
  word_desc_to_read = (WORD_DESC *)NULL;
  token = (char *)NULL;
  prompt_string_pointer = (char **)NULL;

  if (p.saved_posix_vars)
    saved_posix_vars = sh_clone_str (this, p.saved_posix_vars);
}

struct fd_bitmap *
Bash::clone_fd_bitmap_copy (struct fd_bitmap *f)
{
  struct fd_bitmap *n;

  if (f == (struct fd_bitmap *)NULL)
    return (struct fd_bitmap *)NULL;
  n = new_fd_bitmap (f->size);
  if (f->size && f->bitmap && n->bitmap)
    memcpy (n->bitmap, f->bitmap, f->size);
  return n;
}

void
Bash::clone_relink (void)
{
  int i;

  /* arrays of pointers into this object (initializers used &member): give
     every entry the clone's own member address. */
#define SH_REBASE(p) ((void *)((char *)(p)))
  /* shell_flags */
  for (i = 0; i < 20 && shell_flags[i].value != (int *)NULL; i++)
    {
      long off = (char *)shell_flags[i].value - (char *)sh_clone_parent;
      const_cast < struct flags_alist * > (&shell_flags[i])->value = (int *)((char *)this + off);
    }
  for (i = 0; i < 44; i++)
    if (shopt_vars[i].value != (int *)NULL)
      shopt_vars[i].value = (int *)((char *)this + ((char *)shopt_vars[i].value - (char *)sh_clone_parent));
  for (i = 0; i < 22; i++)
    if (o_options[i].variable != (int *)NULL)
      *const_cast < int ** > (&o_options[i].variable) =
	(int *)((char *)this + ((char *)o_options[i].variable - (char *)sh_clone_parent));
  for (i = 0; i < 6; i++)
    if (posix_vars[i].posix_mode_var != (int *)NULL)
      posix_vars[i].posix_mode_var = (int *)((char *)this + ((char *)posix_vars[i].posix_mode_var - (char *)sh_clone_parent));
  for (i = 0; i < 17; i++)
    {
      if (long_args[i].int_value != (int *)NULL)
	*const_cast < int ** > (&long_args[i].int_value) =
	  (int *)((char *)this + ((char *)long_args[i].int_value - (char *)sh_clone_parent));
      if (long_args[i].char_value != (char **)NULL)
	*const_cast < char *** > (&long_args[i].char_value) =
	  (char **)((char *)this + ((char *)long_args[i].char_value - (char *)sh_clone_parent));
    }
  /* tilde defaults are inline arrays of this object */
  if (tilde_additional_prefixes == sh_clone_parent->default_prefixes)
    tilde_additional_prefixes = (char **)default_prefixes;
  if (tilde_additional_suffixes == sh_clone_parent->default_suffixes)
    tilde_additional_suffixes = (char **)default_suffixes;
#undef SH_REBASE
}

void
Bash::clone_reset_transient (void)
{
  int i;

  list_optarg = (char *)NULL;
  lhead = lcurrent = loptend = (WORD_LIST *)NULL;
  sh_optarg = (char *)NULL;
  nextchar = (char *)NULL;
  pf_garglist = orig_arglist = (WORD_LIST *)NULL;
  vbuf = vname = (char *)NULL;
  vbsize = vblen = 0;
  narg_argv = (char **)NULL;
  conv_buf = (char *)NULL;
  conv_bufsize = 0;
  read_timeout = (sh_timer *)NULL;
  cmdlist = (ULCMD *)NULL;
  ncmd = 0;
  cmdlistsz = 0;
  currently_executing_command = (COMMAND *)NULL;
  redirection_undo_list = (REDIRECT *)NULL;
  exec_redirection_undo_list = (REDIRECT *)NULL;
  current_fds_to_close = (struct fd_bitmap *)NULL;
  expression = tp = lasttp = tokstr = (char *)NULL;
  expr_stack = (EXPR_CONTEXT **)NULL;
  expr_depth = 0;
  expr_stack_size = 0;
  file_to_lose_on = (char *)NULL;
  glob_error_return = (char *)NULL;
  outbuf = (char *)NULL;
  outlen = 0;
  last_tempenv_value = (char *)NULL;
  deferred_heredocs = (REDIRECT *)NULL;
  global_command = (COMMAND *)NULL;
  default_input = (FILE *)NULL;
  argv = (char **)NULL;
  argc = 0;
  subst_assign_varlist = (WORD_LIST *)NULL;
  cached_quoted_dollar_at = (WORD_LIST *)NULL;
  garglist = (WORD_LIST *)NULL;
  unwind_protect_list = (UNWIND_ELT *)NULL;
  memset (&uwcache, 0, sizeof uwcache);
  memset (&wdcache, 0, sizeof wdcache);
  memset (&wlcache, 0, sizeof wlcache);
  shopt_alist = (STRING_INT_ALIST *)NULL;
  shopt_ind = shopt_len = 0;

  /* parser/input state: fresh, nothing shared with the parent */
  /* a valid empty string input: bash's fork optimizations read
     *bash_input.location.string without checking the type */
  bash_input.type = st_string;
  bash_input.name = (char *)NULL;
  bash_input.location.string = (char *)"";
  bash_input.getter = NULL;
  bash_input.ungetter = NULL;
  default_buffered_input = -1;
  buffers = (BUFFERED_STREAM **)NULL;
  nbuffers = 0;
  bash_input_fd_changed = 0;
  stream_list = (STREAM_SAVER *)NULL;
  pushed_string_list = (STRING_SAVER *)NULL;
  shell_input_line = (char *)NULL;
  token = (char *)NULL;
  token_buffer_size = 0;
  shell_input_line_index = 0;
  shell_input_line_size = 0;
  shell_input_line_len = 0;
  shell_input_line_terminator = 0;
  eol_ungetc_lookahead = 0;
  for (i = 0; i < HEREDOC_MAX; i++)
    redir_stack[i] = (REDIRECT *)NULL;
  need_here_doc = 0;
  heredoc_string = 0;
  for (i = 0; i <= MAX_COMPOUND_NEST; i++)
    compoundcmd_lineno[i].token = 0;
  yyoutstream = (FILE *)NULL;
  yyerrstream = (FILE *)NULL;
  dstack.delimiters = (char *)NULL;
  dstack.delimiter_depth = 0;
  dstack.delimiter_space = 0;
  temp_dstack.delimiters = (char *)NULL;
  temp_dstack.delimiter_depth = 0;
  temp_dstack.delimiter_space = 0;
  compoundcmd_top = -1;
  parse_string_error.word = (WORD_DESC *)NULL;
  expand_word_error.word = (WORD_DESC *)NULL;
  expand_word_fatal.word = (WORD_DESC *)NULL;

  /* job state: a clone starts with no children and no jobs (DESIGN.md 6.3) */
  jobs = (JOB **)NULL;
  js = zerojs;
  memset (&bgpids, 0, sizeof bgpids);
  procsubs.head = procsubs.end = (PROCESS *)NULL;
  procsubs.nproc = 0;
  the_pipeline = (PROCESS *)NULL;
  comsub_pipeline = (PROCESS *)NULL;
  last_procsub_child = (PROCESS *)NULL;
  last_procsub_pid = NO_PID;
  last_made_pid = NO_PID;
  last_asynchronous_pid = NO_PID;
  saved_pipeline = (struct pipeline_saver *)NULL;
  pstatuses = (int *)NULL;
  statsize = 0;
  pipeline_pgrp = (pid_t)0;
  for (i = 0; i < PIDSTAT_TABLE_SZ; i++)
    pidstat_table[i] = 0;
  jobs_list_frozen = 0;
  already_making_children = 0;
  wait_sigint_received = 0;
  child_caught_sigint = 0;
  waiting_for_child = 0;
  memset (&sh_coproc, 0, sizeof sh_coproc);
  sh_coproc.c_pid = NO_PID;
  sh_coproc.c_rfd = sh_coproc.c_wfd = -1;
  memset (&coproc_list, 0, sizeof coproc_list);
  sh_coproc.c_rfd = sh_coproc.c_wfd = -1;

  /* spawn spec scratch belongs to the parent's stack */
  memset (&spawn_spec, 0, sizeof spawn_spec);
  memset (&spawn_result, 0, sizeof spawn_result);

  /* shell input line bytes, token state, parser */
  parse_and_execute_level = 0;
  parsing_command = 0;
}


/* ------------------------------------------------------------------ */
/* clone lifecycle                                                     */
/* ------------------------------------------------------------------ */

static int
sh_ptr_in_object (void *q, Bash *o)
{
  return q != (void *)NULL &&
	 (char *)q >= (char *)o &&
	 (char *)q < (char *)o + sizeof (Bash);
}

void
Bash::clone_state_from (Bash &p)
{
  /* The state is all trivially copyable members (C-style C++, no
     constructors or vtables); copy the object image, then re-link the
     self-referential pointer tables and deep-copy every heap container. */
  memcpy ((void *)this, (const void *)&p, sizeof (Bash));
  sh_clone_parent = &p;

  sh_is_clone = 1;
  sh_clone_parent = &p;
  sh_root = p.sh_root ? p.sh_root : &p;
  sh_clone_owned_command = (COMMAND *)NULL;
  sh_clone_owned_fds = (struct fd_bitmap *)NULL;
  sh_clone_owned_arg = (void *)NULL;
  sh_clone_pending_command = (COMMAND *)NULL;
  sh_clone_pending_fds = (struct fd_bitmap *)NULL;
  sh_clone_pending_arg = (void *)NULL;
  sh_clone_pending_arg_dispose = (void (Bash::*)(void *))NULL;
  sh_clone_owned_arg_dispose = (void (Bash::*)(void *))NULL;
  sh_clone_simple_reenter = 0;
  sh_vpids = (struct sh_vpid_slot *)NULL;
  sh_nvpids = 0;
  sh_vpids_cap = 0;
  sh_vpid_lock = 0;
  sh_vpid_base = 1;
  sh_vpid_next = 0;
  sh_vpid_init_done = 0;
  sh_threads_ready = 1;
  sh_cl = (struct sh_clone *)NULL;
  sh_vpid = 0;
  sh_done_fd = -1;
  sh_ready_fd = -1;
  sh_new_clone = (struct sh_clone *)NULL;
  sh_clone_exit_signal = 0;
  sh_sig_pending_any = 0;
  sh_clone_inherited_event_fd = p.sh_event_fd;
  sh_clone_inherited_private_event = p.sh_private_event_fd;
  sh_clone_inherited_epoll = p.sh_child_epoll;
  sh_event_fd = -1;
  sh_private_event_fd = -1;
  sh_child_epoll = -1;
  /* remember the parent's tracked children so the clone can close its
     inherited copies of their pidfds/done_fds in clone_init_runtime
     (clone_state_from is still on the parent's thread) */
  if (p.sh_nchildren > 0 && p.sh_children)
    {
      sh_clone_inherited_nchildren = p.sh_nchildren;
      sh_clone_inherited_children = (struct sh_child_entry *)xmalloc (p.sh_nchildren * sizeof (struct sh_child_entry));
      memcpy (sh_clone_inherited_children, p.sh_children, p.sh_nchildren * sizeof (struct sh_child_entry));
    }
  else
    {
      sh_clone_inherited_nchildren = 0;
      sh_clone_inherited_children = (struct sh_child_entry *)NULL;
    }
  sh_children = (struct sh_child_entry *)NULL;
  sh_nchildren = sh_children_cap = 0;
  sh_reaping = 0;
  sh_stdin = sh_stdout = sh_stderr = (FILE *)NULL;
  xtrace_fp = (FILE *)NULL;
  default_input = (FILE *)NULL;

  /* copy the parent's builtin table as it stands (its flags change with
     `enable -n'/`enable N`, which a rebuilt template would lose) */
  num_shell_builtins = p.num_shell_builtins;
  if (p.static_shell_builtins)
    {
      static_shell_builtins = (struct builtin *)xmalloc ((size_t)(num_shell_builtins + 1) * sizeof (struct builtin));
      memcpy (static_shell_builtins, p.static_shell_builtins, (size_t)(num_shell_builtins + 1) * sizeof (struct builtin));
    }
  else
    static_shell_builtins = (struct builtin *)NULL;
  shell_builtins = static_shell_builtins;
  current_builtin = (struct builtin *)NULL;

  /* object caches and parser buffers belong to the parent; clear them
     before any copy helper allocates (a copied cache would hand the
     clone the parent's cached objects) */
  memset (&uwcache, 0, sizeof uwcache);
  memset (&wdcache, 0, sizeof wdcache);
  memset (&wlcache, 0, sizeof wlcache);
  token = (char *)NULL;
  token_buffer_size = 0;
  shell_input_line = (char *)NULL;
  redir_stack[0] = (REDIRECT *)NULL;

  clone_relink ();
  clone_copy_variables (p);
  clone_copy_strings (p);
  clone_copy_traps (p);
  clone_reset_transient ();

  /* the parent's identity stays ($$, $PPID); BASHPID is set by the caller */
  dollar_dollar_pid = p.dollar_dollar_pid;
  sh_self_pid = p.sh_self_pid;
}

static int sh_clone_done_fd (int fd);

static FILE *
cb_dead_stream (const char *mode)
{
  int fd;
  FILE *f;

#ifdef O_PATH
  fd = openat (AT_FDCWD, "/dev/null", O_PATH | O_CLOEXEC);
#else
  fd = openat (AT_FDCWD, "/dev/null", O_RDONLY | O_CLOEXEC);
#endif
  if (fd < 0)
    return (FILE *)NULL;
  f = fdopen (fd, mode);
  if (f == (FILE *)NULL)
    close (fd);
  return f;
}

void
Bash::clone_init_runtime (void)
{
  int k;
  int shared_event = -1;
  int shared_event_inited = 0;

  {
    int i;
    /* the completion eventfd is the parent's handle: keep it in the
       parent's low fd slot (like the pidfd of a forked child) but move
       the clone's own copy high so the clone's low fd numbering matches
       the forked child's */
    sh_done_fd = sh_clone_done_fd (sh_done_fd);
    /* Every clone shares the host instance's high wake fd (inherited in
       its copy of the fd table); it is the same eventfd object as the
       root's sh_event_fd but no user script redirects it. */
    shared_event = sh_shared_wake_fd;
    if (sh_clone_inherited_event_fd >= 0 && sh_clone_inherited_event_fd != shared_event)
      close (sh_clone_inherited_event_fd);
    if (sh_clone_inherited_private_event >= 0 &&
	sh_clone_inherited_private_event != shared_event &&
	sh_clone_inherited_private_event != sh_clone_inherited_event_fd)
      close (sh_clone_inherited_private_event);
    if (sh_clone_inherited_epoll >= 0)
      close (sh_clone_inherited_epoll);
    sh_clone_inherited_event_fd = -1;
    sh_clone_inherited_private_event = -1;
    sh_clone_inherited_epoll = -1;
    shared_event_inited = 1;
    for (i = 0; i < sh_clone_inherited_nchildren; i++)
      {
	if (sh_clone_inherited_children[i].pidfd >= 0)
	  close (sh_clone_inherited_children[i].pidfd);
	if (sh_clone_inherited_children[i].done_fd >= 0)
	  close (sh_clone_inherited_children[i].done_fd);
      }
    if (sh_clone_inherited_children)
      free (sh_clone_inherited_children);
    sh_clone_inherited_children = (struct sh_child_entry *)NULL;
    sh_clone_inherited_nchildren = 0;
  }
  sh_child_epoll = epoll_create1 (EPOLL_CLOEXEC);
  /* occupy the low fd slot a forked child's reset would use for its own
     eventfd, while waiting/waking on the shared eventfd */
  sh_private_event_fd = eventfd (0, EFD_CLOEXEC | EFD_NONBLOCK);
  sh_event_fd = shared_event_inited ? shared_event : -1;
  sh_children = (struct sh_child_entry *)NULL;
  sh_nchildren = sh_children_cap = 0;
  sh_reaping = 0;
  {
    /* the clone's OS thread takes no real signals: process-directed
       signals belong to the host instance on the main thread, and a
       clone's signals are virtual (sh_kill -> sh_sig_pending + eventfd) */
    sigset_t ps;
    sigfillset (&ps);
    pthread_sigmask (SIG_SETMASK, &ps, (sigset_t *)NULL);
  }
  sh_sigmask = top_level_mask;
  for (k = 0; k < NSIG; k++)
    {
      sh_sig_blocked[k] = (sigismember (&sh_sigmask, k) == 1);
      sh_sig_pending[k] = 0;
    }
  sh_sig_pending_any = 0;
  interrupt_state = 0;
  sigterm_received = 0;
  terminating_signal = 0;
  handling_termsig = 0;

  sh_stdin = fdopen (stdiofd[0], "r");
  sh_stdout = fdopen (stdiofd[1], "w");
  sh_stderr = fdopen (stdiofd[2], "w");
  /* a redirect may have closed the instance's shadow fd (2>&- etc): the
     clone still needs FILE* objects for the closed streams whose writes
     fail with EBADF, as a forked child's inherited FILE* on the closed fd
     does.  An O_PATH /dev/null fd accepts fdopen and fails every read or
     write with EBADF. */
  if (sh_stdin == NULL)
    sh_stdin = cb_dead_stream ("r");
  if (sh_stdout == NULL)
    sh_stdout = cb_dead_stream ("w");
  if (sh_stderr == NULL)
    sh_stderr = cb_dead_stream ("w");
  if (sh_stderr)
    setvbuf (sh_stderr, (char *)NULL, _IONBF, 0);

  if (sh_stdout)
    sh_setlinebuf (sh_stdout);
  if (sh_stderr)
    sh_setlinebuf (sh_stderr);
  default_input = sh_stdin;
  if (xtrace_fd >= 0 && xtrace_fp == NULL)
    xtrace_fp = fdopen (xtrace_fd, "w");

  if (pipeline_pgrp == 0)
    pipeline_pgrp = shell_pgrp;
  subshell_environment |= SUBSHELL_IGNTRAP;	/* make_child's child branch */
  if (sh_locale)
    uselocale (sh_locale);
}

void
Bash::clone_thread_main (void)
{
  int status = 0;

  sh_clone_thread_active = 1;
  if (setjmp_nosigs (sh_exit_jmp) == 0)
    {
      int tc = setjmp_nosigs (top_level);
      if (tc == 0)
	{
	  if (sh_clone_body)
	    (this->*sh_clone_body) (sh_clone_body_arg);
	  status = last_command_exit_value;
	}
      else
	{
	  if (tc == DISCARD && last_command_exit_value == 0)
	    set_exit_status (EXECUTION_FAILURE);
	  status = last_command_exit_value;
	}
    }
  else
    status = sh_exit_status;
  clone_finish (status);
}

void
Bash::clone_finish (int status)
{
  struct sh_clone *h = sh_cl;
  int st;

  fflush (sh_stdout);
  fflush (sh_stderr);
  if (!sh_isolate_fds)
    {
      /* the CLI's fd layout (stage 7): libc streams the shell still writes
	 through printf (version.c, help) flush here, as they did when
	 fflush(NULL) ran; an isolated API instance does not touch the
	 process-wide libc streams from a clone */
      fflush (stdout);
      fflush (stderr);
    }
  if (sh_clone_exit_signal != 0)
    st = sh_clone_exit_signal & 0x7f;
  else
    st = (status & 0xff) << 8;
  if (sh_vpid)
    sh_vpid_unregister (sh_vpid);
  if (h)
    {
      __atomic_store_n (&h->status, st, __ATOMIC_RELEASE);
      __atomic_store_n (&h->done, 1, __ATOMIC_RELEASE);
    }
  if (sh_done_fd >= 0)
    {
      uint64_t one = 1;
      ssize_t wr = write (sh_done_fd, &one, sizeof one);
      (void)wr;
    }
}

static void
sh_clone_thread_body (void *arg)
{
  Bash *c = (Bash *)arg;
  struct sh_clone *h = c->sh_cl;
  uintptr_t fsb;
  long tid;

  (void)fsb; (void)tid;
  c->sh_thread_glibc_tid_set ();
  c->clone_init_runtime ();
  c->clone_thread_main ();
}

static void
sh_clone_resolve_tls (Bash *r)
{
  if (r->sh_dl_alloc_tls == (void *(*)(void *))NULL)
    {
      r->sh_dl_alloc_tls = (void *(*)(void *))dlvsym (RTLD_DEFAULT, "_dl_allocate_tls", "GLIBC_PRIVATE");
      r->sh_dl_free_tls = (void (*)(void *, int))dlvsym (RTLD_DEFAULT, "_dl_deallocate_tls", "GLIBC_PRIVATE");
    }
}

static void *
sh_clone_alloc_tls (Bash *root)
{
  void *tls;
  uintptr_t fsb;
  uintptr_t *p, *pp;
  int i;

  sh_clone_resolve_tls (root);
  if (root->sh_dl_alloc_tls == (void *(*)(void *))NULL)
    return (void *)NULL;
  tls = root->sh_dl_alloc_tls ((void *)NULL);
  if (tls == (void *)NULL)
    return (void *)NULL;
  __asm__ __volatile__ ("movq %%fs:0, %0" : "=r" (fsb));
  p = (uintptr_t *)tls;
  pp = (uintptr_t *)fsb;
  p[0] = (uintptr_t)tls;	/* tcb */
  p[2] = (uintptr_t)tls;	/* self */
  for (i = 4; i < 12; i++)
    p[i] = pp[i];		/* gscope/flags, guards, sysinfo */
  ((int *)tls)[6] = 1;		/* multiple_threads */
  return tls;
}

static void *
sh_clone_noop_thread (void *arg)
{
  (void)arg;
  return (void *)NULL;
}

/* The raw clone thread bypasses pthread_create, so glibc's internal
   single-threaded flag would stay set and its allocator would take the
   single-thread fast paths (sharing tcache state and corrupting the heap).
   Create and join one ordinary pthread the first time a clone is made:
   that clears the libc flag and initialises the pthread/libc thread state
   for the process. */
static void
sh_clone_init_threads (Bash *r)
{
  if (r->sh_threads_ready)
    return;
  {
    pthread_t t;
    if (pthread_create (&t, (const pthread_attr_t *)NULL, sh_clone_noop_thread, (void *)NULL) == 0)
      pthread_join (t, (void **)NULL);
  }
  r->sh_threads_ready = 1;
}

/* Move the per-clone completion eventfd out of the range the shell's own
   fd allocations and move_to_high_fd use (below 64), so the clone's fd
   numbering matches the forked child it replaces. */
static int
sh_clone_done_fd (int fd)
{
  int nfd;

  if (fd < 0)
    return fd;
  nfd = fcntl (fd, F_DUPFD_CLOEXEC, 800);
  if (nfd >= 0)
    {
      close (fd);
      return nfd;
    }
  return fd;
}

struct sh_clone *
Bash::sh_clone_make (void)
{
  Bash *c;
  struct sh_clone *h;
  pid_t pid;
  long raw;
  int rc;
  size_t sz, total;
  void *stack;
  void *tls;
  unsigned long flags;

  c = (Bash *)calloc (1, sizeof (Bash));
  if (c == (Bash *)NULL)
    {
      errno = ENOMEM;
      return (struct sh_clone *)NULL;
    }
  ::new ((void *)c) Bash;
  c->clone_state_from (*this);
  c->sh_clone_body = this->sh_clone_body;
  c->sh_clone_body_arg = this->sh_clone_body_arg;
  c->sh_clone_owned_command = this->sh_clone_pending_command;
  c->sh_clone_owned_fds = this->sh_clone_pending_fds;
  c->sh_clone_owned_arg = this->sh_clone_pending_arg;
  c->sh_clone_owned_arg_dispose = this->sh_clone_pending_arg_dispose;
  this->sh_clone_body = (void (Bash::*)(void *))NULL;
  this->sh_clone_body_arg = (void *)NULL;
  this->sh_clone_pending_command = (COMMAND *)NULL;
  this->sh_clone_pending_fds = (struct fd_bitmap *)NULL;
  this->sh_clone_pending_arg = (void *)NULL;
  this->sh_clone_pending_arg_dispose = (void (Bash::*)(void *))NULL;

  pid = sh_vpid_alloc ();
  h = (struct sh_clone *)xmalloc (sizeof (struct sh_clone));
  memset (h, 0, sizeof *h);
  h->done_fd = -1;
  h->ctid = 0;
  h->vpid = pid;
  h->child = c;
  h->done_fd = eventfd (0, EFD_CLOEXEC);
  if (h->done_fd < 0)
    {
      int e = errno;
      free (h);
      c->clone_dispose ();
      c->~Bash ();
      free (c);
      errno = e;
      return (struct sh_clone *)NULL;
    }

  sh_vpid_lock_acquire ();
  sh_clone_init_threads (sh_vpid_root (this));
  sh_vpid_lock_release ();

  sz = 8 * 1024 * 1024;
  if (sh_rlimits[RLIMIT_STACK].rlim_cur != RLIM_INFINITY &&
      sh_rlimits[RLIMIT_STACK].rlim_cur >= (rlim_t)(256 * 1024) &&
      sh_rlimits[RLIMIT_STACK].rlim_cur <= (rlim_t)(64 * 1024 * 1024))
    sz = (size_t)sh_rlimits[RLIMIT_STACK].rlim_cur;
  total = sz + 4096;
  raw = syscall (SYS_mmap, (void *)NULL, total, PROT_READ | PROT_WRITE,
		 MAP_PRIVATE | MAP_ANONYMOUS | MAP_STACK, -1, 0);
  if (raw < 0 && raw >= -4095)
    {
      int e = (int)(-raw);
      close (h->done_fd);
      free (h);
      c->clone_dispose ();
      c->~Bash ();
      free (c);
      errno = e;
      return (struct sh_clone *)NULL;
    }
  stack = (void *)raw;
  syscall (SYS_mprotect, stack, 4096, PROT_NONE);

  tls = sh_clone_alloc_tls (sh_vpid_root (this));
  if (tls == (void *)NULL)
    {
      int e = ENOMEM;
      syscall (SYS_munmap, stack, total);
      close (h->done_fd);
      free (h);
      c->clone_dispose ();
      c->~Bash ();
      free (c);
      errno = e;
      return (struct sh_clone *)NULL;
    }

  h->stack = stack;
  h->stack_size = total;
  h->tls = tls;
  c->sh_cl = h;
  c->sh_vpid = pid;
  c->sh_self_pid = pid;
  c->sh_done_fd = h->done_fd;
  c->sh_ready_fd = -1;

  flags = CLONE_VM | CLONE_FS | CLONE_SIGHAND | CLONE_THREAD | CLONE_SYSVSEM |
	  CLONE_SETTLS | CLONE_CHILD_SETTID | CLONE_CHILD_CLEARTID;
  {
    uintptr_t top = (uintptr_t)stack + total;
    top &= ~(uintptr_t)15;
    raw = sh_clone_thread_raw (flags, (void *)top, tls, sh_clone_thread_body,
			       (void *)c, &h->ctid);
  }
  if (raw < 0 && raw >= -4095)
    {
      int e = (int)(-raw);
      syscall (SYS_munmap, stack, total);
      if (sh_dl_free_tls)
	sh_dl_free_tls (tls, 1);
      close (h->done_fd);
      free (h);
      c->sh_cl = (struct sh_clone *)NULL;
      c->clone_dispose ();
      c->~Bash ();
      free (c);
      errno = e;
      return (struct sh_clone *)NULL;
    }
  sh_vpid_register (pid, c);
  return h;
}

/* stage 8 (DESIGN.md 8): a raw clone thread with its own fd table (no
   CLONE_FILES), used to run an API session's invocation.  Same thread
   mechanics as a stage 7 clone: glibc TLS from _dl_allocate_tls, TCB self
   pointers, guard page, futex join on CLONE_CHILD_CLEARTID. */
void
Bash::sh_thread_glibc_tid_set (void)
{
  uintptr_t fsb;
  long tid;

  /* glibc's struct pthread starts at the thread pointer; its tid field is
     at offset 0x2d0 on x86-64 (glibc 2.35 and 2.41).  _dl_allocate_tls left
     it 0; locks that record the owner by tid would think the lock is
     recursively held by this thread and never release it. */
  __asm__ __volatile__ ("movq %%fs:0, %0" : "=r" (fsb));
  tid = syscall (SYS_gettid);
  *(int *) ((char *)fsb + 0x2d0) = (int)tid;
}

int
Bash::sh_thread_spawn (struct sh_api_thread *t, void (*fn) (void *), void *arg)
{
  long raw;
  size_t sz, total;
  void *stack, *tls;
  unsigned long flags;

  memset (t, 0, sizeof *t);
  sh_clone_init_threads (this);
  sz = 8 * 1024 * 1024;
  total = sz + 4096;
  raw = syscall (SYS_mmap, (void *)NULL, total, PROT_READ | PROT_WRITE,
		 MAP_PRIVATE | MAP_ANONYMOUS | MAP_STACK, -1, 0);
  if (raw < 0 && raw >= -4095)
    {
      errno = (int)(-raw);
      return -1;
    }
  stack = (void *)raw;
  syscall (SYS_mprotect, stack, 4096, PROT_NONE);
  tls = sh_clone_alloc_tls (this);
  if (tls == (void *)NULL)
    {
      syscall (SYS_munmap, stack, total);
      errno = ENOMEM;
      return -1;
    }
  t->stack = stack;
  t->stack_size = total;
  t->tls = tls;
  t->done_fd = -1;
  t->ctid = 0;
  flags = CLONE_VM | CLONE_FS | CLONE_SIGHAND | CLONE_THREAD | CLONE_SYSVSEM |
	  CLONE_SETTLS | CLONE_CHILD_SETTID | CLONE_CHILD_CLEARTID;
  {
    uintptr_t top = (uintptr_t)stack + total;
    top &= ~(uintptr_t)15;
    raw = sh_clone_thread_raw (flags, (void *)top, tls, fn, arg, &t->ctid);
  }
  if (raw < 0 && raw >= -4095)
    {
      int e = (int)(-raw);
      syscall (SYS_munmap, stack, total);
      if (sh_dl_free_tls)
	sh_dl_free_tls (tls, 1);
      memset (t, 0, sizeof *t);
      errno = e;
      return -1;
    }
  return 0;
}

void
Bash::sh_thread_join (struct sh_api_thread *t)
{
  int tid;

  /* wait for the worker's completion flag (it sets it just before returning;
     the raw thread clears ctid on exit, which may be later) */
  for (;;)
    {
      if (__atomic_load_n (&t->finished, __ATOMIC_ACQUIRE))
	break;
      syscall (SYS_futex, &t->finished, 0 /* FUTEX_WAIT */, 0,
	       (const struct timespec *)NULL, (int *)NULL, 0);
    }
  for (;;)
    {
      tid = __atomic_load_n (&t->ctid, __ATOMIC_ACQUIRE);
      if (tid == 0)
	break;
      syscall (SYS_futex, &t->ctid, FUTEX_WAIT, tid,
	       (const struct timespec *)NULL, (int *)NULL, 0);
    }
  if (t->stack)
    {
      syscall (SYS_munmap, t->stack, t->stack_size);
      t->stack = (void *)NULL;
      t->stack_size = 0;
    }
  if (t->tls)
    t->tls = (void *)NULL;
}

/* stage 8: close of a session signals its live clone jobs (a virtual SIGKILL
   into each clone's pending set; the eventfd wakes a clone blocked in a
   poll) and joins their threads.  WAKE_FD is an fd of the shared eventfd in
   the caller's fd table (the worker's table is gone by now). */
void
Bash::sh_session_shutdown (int wake_fd)
{
  int i;
  uint64_t one = 1;
  ssize_t wr;

  if (sh_children == (struct sh_child_entry *)NULL)
    return;
  for (i = 0; i < sh_nchildren; i++)
    {
      struct sh_clone *cl = sh_children[i].cl;
      Bash *ch;

      if (cl == (struct sh_clone *)NULL)
	continue;
      ch = cl->child;
      if (ch)
	{
	  __atomic_store_n ((int *)&ch->sh_sig_pending[SIGKILL], 1, __ATOMIC_RELEASE);
	  __atomic_store_n ((int *)&ch->sh_sig_pending_any, 1, __ATOMIC_RELEASE);
	}
      if (wake_fd >= 0)
	{
	  wr = write (wake_fd, &one, sizeof one);
	  (void)wr;
	}
    }
  for (i = 0; i < sh_nchildren; i++)
    {
      struct sh_clone *cl = sh_children[i].cl;
      Bash *ch;

      if (cl == (struct sh_clone *)NULL)
	continue;
      ch = cl->child;
      sh_clone_reap_thread (cl);
      if (ch)
	{
	  ch->clone_dispose ();
	  ch->~Bash ();
	  free (ch);
	}
      free (cl);
      sh_children[i].cl = (struct sh_clone *)NULL;
    }
  sh_nchildren = 0;
}

void
Bash::sh_clone_reap_thread (struct sh_clone *h)
{
  Bash *r;
  int tid;

  if (h == (struct sh_clone *)NULL)
    return;
  for (;;)
    {
      tid = __atomic_load_n (&h->ctid, __ATOMIC_ACQUIRE);
      if (tid == 0)
	break;
      syscall (SYS_futex, &h->ctid, FUTEX_WAIT, tid,
	       (const struct timespec *)NULL, (int *)NULL, 0);
    }
  if (h->stack)
    {
      syscall (SYS_munmap, h->stack, h->stack_size);
      h->stack = (void *)NULL;
      h->stack_size = 0;
    }
  r = sh_vpid_root (this);
  if (h->tls)
    h->tls = (void *)NULL;
}

const char *
Bash::sh_magic_path (const char *path, char *buf, size_t bufsz)
{
  const char *rest;

  if (!((sh_is_clone && sh_clone_thread_active) || sh_thread_fd_private) ||
      path == (const char *)NULL)
    return path;
  if (strncmp (path, "/dev/fd/", 8) == 0)
    rest = path + 8;
  else if (strncmp (path, "/proc/self/fd/", 14) == 0)
    rest = path + 14;
  else if (strcmp (path, "/dev/fd") == 0)
    return "/proc/thread-self/fd";
  else if (strcmp (path, "/proc/self/fd") == 0)
    return "/proc/thread-self/fd";
  else if (strcmp (path, "/dev/stdin") == 0)
    rest = "0";
  else if (strcmp (path, "/dev/stdout") == 0)
    rest = "1";
  else if (strcmp (path, "/dev/stderr") == 0)
    rest = "2";
  else
    return path;
  if (snprintf (buf, bufsz, "/proc/thread-self/fd/%s", rest) >= (int)bufsz)
    return path;
  return buf;
}

int
Bash::sh_openat (int dirfd, const char *path, int flags, ...)
{
  char buf[PATH_MAX + 32];
  mode_t mode = 0;
  const char *p;

  if (flags & (O_CREAT
#ifdef O_TMPFILE
	       | O_TMPFILE
#endif
	       ))
    {
      va_list ap;
      va_start (ap, flags);
      mode = (mode_t)va_arg (ap, int);
      va_end (ap);
    }
  p = sh_magic_path (path, buf, sizeof buf);
  return (openat (dirfd, p, flags, mode));
}

int
Bash::sh_fstatat (int dirfd, const char *path, struct stat *st, int flags)
{
  char buf[PATH_MAX + 32];
  return (fstatat (dirfd, sh_magic_path (path, buf, sizeof buf), st, flags));
}

int
Bash::sh_faccessat (int dirfd, const char *path, int mode, int flags)
{
  char buf[PATH_MAX + 32];
  return (faccessat (dirfd, sh_magic_path (path, buf, sizeof buf), mode, flags));
}

ssize_t
Bash::sh_readlinkat (int dirfd, const char *path, char *buf, size_t bufsiz)
{
  char mbuf[PATH_MAX + 32];
  return (readlinkat (dirfd, sh_magic_path (path, mbuf, sizeof mbuf), buf, bufsiz));
}

int
Bash::sh_dup2 (int src, int dst)
{
  struct rlimit rl;

  /* A clone thread shares the host's process RLIMIT_NOFILE, while a forked
     child got the instance's limits (apply_instance_limits_in_child).  The
     kernel's dup2 check (newfd >= RLIMIT_NOFILE -> EBADF) is reproduced here
     for the clone so behaviour matches the forked child it replaces, e.g.
     with the private stdio shadow fds and a lowered ulimit -n. */
  if (sh_is_clone && sh_limit_get (RLIMIT_NOFILE, &rl) == 0 &&
      rl.rlim_cur != RLIM_INFINITY &&
      (unsigned long)dst >= (unsigned long)rl.rlim_cur)
    {
      errno = EBADF;
      return -1;
    }
  return (dup2 (src, dst));
}

void
Bash::dispose_simple_arg (void *p)
{
  free (p);
}

void
Bash::dispose_disk_arg (void *p)
{
  struct sh_disk_arg *a = (struct sh_disk_arg *)p;
  if (a->words)
    dispose_words (a->words);
  if (a->redirects)
    dispose_redirects (a->redirects);
  free (a->command);
  free (a->pathname);
  free (a);
}

void
Bash::dispose_procsub_arg (void *p)
{
  struct sh_procsub_arg *a = (struct sh_procsub_arg *)p;
  free (a->pathname);
  free (a);
}

void
Bash::dispose_null_arg (void *p)
{
  struct sh_null_arg *a = (struct sh_null_arg *)p;
  if (a->redirects)
    dispose_redirects (a->redirects);
  free (a);
}

void
Bash::dispose_coproc_arg (void *p)
{
  free (p);
}

int
Bash::sh_process_pending_signals (void)
{
  int i, n = 0;

  if (!__atomic_load_n (&sh_sig_pending_any, __ATOMIC_ACQUIRE))
    return 0;
  __atomic_store_n (&sh_sig_pending_any, 0, __ATOMIC_RELAXED);
  for (i = 1; i < NSIG; i++)
    {
      if (__atomic_load_n ((int *)&sh_sig_pending[i], __ATOMIC_ACQUIRE) &&
	  !sh_sig_blocked[i])
	{
	  __atomic_store_n ((int *)&sh_sig_pending[i], 0, __ATOMIC_RELAXED);
	  n++;
	  sh_dispatch_signal (i);
	}
    }
  return n;
}

int
Bash::sh_kill (pid_t pid, int sig)
{
  Bash *r = sh_vpid_root (this);
  Bash *t;
  int i;

  if (pid > 0 && sh_vpid_is_virtual (this, pid))
    {
      sh_vpid_lock_acquire ();
      t = (Bash *)NULL;
      for (i = 0; i < r->sh_nvpids; i++)
	if (r->sh_vpids[i].pid == pid)
	  {
	    t = r->sh_vpids[i].inst;
	    break;
	  }
      if (t == (Bash *)NULL)
	{
	  sh_vpid_lock_release ();
	  errno = ESRCH;
	  return -1;
	}
      if (sig != 0 && sig > 0 && sig < NSIG)
	{
	  __atomic_store_n ((int *)&t->sh_sig_pending[sig], 1, __ATOMIC_RELEASE);
	  __atomic_store_n ((int *)&t->sh_sig_pending_any, 1, __ATOMIC_RELEASE);
	  {
	    int wfd = sh_shared_wake_fd >= 0 ? sh_shared_wake_fd : sh_event_fd;
	    if (wfd >= 0)
	      {
		uint64_t one = 1;
		ssize_t wr = write (wfd, &one, sizeof one);
		(void)wr;
	      }
	  }
	}
      sh_vpid_lock_release ();
      return 0;
    }
  return (kill (pid, sig));
}

int
Bash::sh_killpg (pid_t pgid, int sig)
{
  pid_t p = pgid < 0 ? -pgid : pgid;

  if (p > 0 && sh_vpid_is_virtual (this, p))
    return sh_kill (p, sig);
  return (killpg (pgid, sig));
}
