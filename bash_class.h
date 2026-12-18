/* bash_class.h - the shell's state and functions as one class (stage 2). */
#ifndef BASH_CLASS_H
#define BASH_CLASS_H
#include "config.h"
#include "bashtypes.h"
#include "bashansi.h"
#include "bashintl.h"
#include "shell.h"
#include "parser.h"
#include "flags.h"
#include "trap.h"
#include "builtins.h"
#include "builtins/common.h"
#include "jobs.h"
#include "input.h"
#include "spawn.h"
#include "execute_cmd.h"
#include "findcmd.h"
#include "alias.h"
#include "array.h"
#include "arrayfunc.h"
#include "assoc.h"
#include "bashjmp.h"
#include "command.h"
#include "config-bot.h"
#include "config-top.h"
#include "conftypes.h"
#include "dispose_cmd.h"
#include "error.h"
#include "externs.h"
#include "general.h"
#include "hashcmd.h"
#include "hashlib.h"
#include "make_cmd.h"
#include "patchlevel.h"
#include "pathexp.h"
#include "quit.h"
#include "redir.h"
#include "sig.h"
#include "siglist.h"
#include "subst.h"
#include "syntax.h"
#include "test.h"
#include "unwind_prot.h"
#include "variables.h"
#include "xmalloc.h"
#include "y.tab.h"
#include "builtins/bashgetopt.h"
#include "builtins/getopt.h"
#include "builtins/builtext.h"
#include "lib/glob/glob.h"
#include "lib/glob/strmatch.h"
#include "lib/tilde/tilde.h"
#include "lib/tz/tz.h"
#include "pathnames.h"
#include "version.h"
#include "include/shtty.h"
#include "include/timer.h"
#include "include/posixstat.h"
#include "include/posixdir.h"
#include "include/posixjmp.h"
#include "include/posixselect.h"
#include "include/posixtime.h"
#include "include/posixwait.h"
#include "include/ansi_stdlib.h"
#include "include/filecntl.h"
#include "include/shmbutil.h"
#include "include/shmbchar.h"
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <sys/epoll.h>
#include <sys/syscall.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <locale.h>
#if defined (HAVE_NL_LANGINFO)
#include <langinfo.h>
#endif
#include <wchar.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <sys/time.h>
#include <sys/resource.h>
#include <termios.h>
#include <dirent.h>
#include <pthread.h>
#include <pwd.h>
#include <regex.h>
#if defined (HAVE_ICONV)
#include <iconv.h>
#endif

/* type definitions the class and its members use (moved out of the .c files) */
#include <sys/resource.h>

/* stage 6: the number of resource slots an instance keeps (DESIGN.md 6,
   umask/rlimits row); RLIM_NLIMITS is 16 on Linux. */
#define SH_RLIMITS_MAX 32

/* stage 6: the reserved high range for the instance's stdio shadow fds */
#define SH_STDIO_SHADOW_BASE 900

class Bash;

typedef struct {
  char *variable;
  int size;
  char desired_setting[1]; /* actual size is `size' */
} SAVED_VAR;
struct globstat {
  off_t size;
  struct timespec mtime;
  struct timespec atime;
  struct timespec ctime;
  int blocks;
};

struct globsort_t {
  char *name;
  struct globstat st;
};

/* stage 6 (DESIGN.md 6, children/pidfd/epoll row): one child of the
   instance, tracked by pid and pidfd (pidfd < 0 when unavailable). */
struct sh_child_entry {
  pid_t pid;
  int pidfd;
  /* stage 7 (DESIGN.md 6.3): a clone child (shell code on a clone thread)
     is tracked by a completion eventfd (epoll-registered) and its handle. */
  int done_fd;
  struct sh_clone *cl;
};

/* stage 7 (DESIGN.md 6.3): a clone is a copy of the instance run on its own
   thread (pthread, its own fd table via unshare(CLONE_FILES)).  The handle
   is shared between the parent (which reaps and joins) and the clone (which
   writes its status and wakes the parent's epoll). */
struct sh_clone {
  int ctid;			/* child tid (CLONE_CHILD_SETTID/CLEARTID) */
  void *tls;			/* glibc TLS block (_dl_allocate_tls) */
  void *stack;			/* mmap'd stack (+ guard page) */
  size_t stack_size;
  int done_fd;			/* eventfd: written when the clone finished */
  volatile int done;
  int status;			/* wait-status encoding */
  pid_t vpid;			/* virtual pid the parent tracks */
  Bash *child;			/* the clone's Bash object */
};

/* stage 8 (DESIGN.md 7, stage 8): a raw clone thread for an API session.
   It carries its own fd table (no CLONE_FILES), like a stage 7 clone. */
struct sh_api_thread {
  int ctid;			/* child tid (CLONE_CHILD_SETTID/CLEARTID) */
  void *tls;			/* glibc TLS block (_dl_allocate_tls) */
  void *stack;			/* mmap'd stack (+ guard page) */
  size_t stack_size;
  int done_fd;			/* eventfd written by the thread when done */
  volatile int finished;	/* set by the worker before it returns */
};

struct sh_vpid_slot {
  pid_t pid;
  Bash *inst;
};

/* Positional parameter save stack entry (variables.c push_dollar_vars). */
struct saved_dollar_vars {
  char **first_ten;
  WORD_LIST *rest;
  int count;
};

/* Arguments of the subshell child body (stage 7). */
struct sh_subshell_arg {
  COMMAND *command;
  struct fd_bitmap *fds;
  int asynchronous;
  int pipe_in;
  int pipe_out;
  int s;
};

/* Arguments of the simple-command pipeline/async child body (stage 7). */
struct sh_simple_arg {
  SIMPLE_COM *simple;
  struct fd_bitmap *fds;
  int pipe_in;
  int pipe_out;
  int async;
};

/* Arguments of the execute_disk_command child body (stage 7): the
   #!-less script fallback, variable-assignment redirections and the
   command-not-found hook. */
struct sh_disk_arg {
  WORD_LIST *words;
  REDIRECT *redirects;
  char *command;
  char *pathname;
  struct fd_bitmap *fds;
  int pipe_in;
  int pipe_out;
  int async;
  int cmdflags;
};

/* Arguments of the process substitution child body (stage 7). */
struct sh_procsub_arg {
  char *string;
  char *pathname;
  struct fd_bitmap *fds;
  int open_for_read_in_child;
  int parent_pipe_fd;
  int child_pipe_fd;
};

/* Arguments of the null-command child body (stage 7). */
struct sh_null_arg {
  REDIRECT *redirects;
  int pipe_in;
  int pipe_out;
  int async;
};

/* Arguments of the coproc child body (stage 7). */
struct sh_coproc_arg {
  COMMAND *command;
  struct fd_bitmap *fds;
  int rpipe0, rpipe1;
  int wpipe0, wpipe1;
  int oldrfd, oldwfd;
  sigset_t oset;
};

/* Arguments of the command substitution child body (stage 7). */
struct sh_comsub_arg {
  char *string;
  int flags;
  int pflags;
  int quoted;
  int fildes0;
  int fildes1;
};


#define GENCMP(a,b) (((a) > (b)) - ((a) < (b)))

typedef struct cpelement
  {
    struct cpelement *next;
    struct coproc *coproc;
  }
cpelement_t;

typedef struct cplist
  {
    struct cpelement *head;
    struct cpelement *tail;
    int ncoproc;
    int lock;
  }
cplist_t;

struct lvalue
{
  char *tokstr;		/* possibly-rewritten lvalue if not NULL */
  intmax_t tokval;	/* expression evaluated value */
  SHELL_VAR *tokvar;	/* variable described by array or var reference */
  intmax_t ind;		/* array index if not -1 */
};

typedef int (Bash::*shopt_set_func_t)(char *, int);

struct name_and_function {
  char *name;
  sh_sv_func_t function;
};

enum char_class
  {
    CC_NO_CLASS = 0,
    CC_ASCII, CC_ALNUM, CC_ALPHA, CC_BLANK, CC_CNTRL, CC_DIGIT, CC_GRAPH,
    CC_LOWER, CC_PRINT, CC_PUNCT, CC_SPACE, CC_UPPER, CC_WORD, CC_XDIGIT
  };

struct globval
  {
    struct globval *next;
    char *name;
  };

struct ttsave
{
  int fd;
  TTYSTRUCT attrs;
};

struct termsig {
     int signum;
     SigHandler *orig_handler;
     int orig_flags;
     int core_dump;
};



#define SHELL_FD_BASE	10
#define NULL_HANDLER (SigHandler *)SIG_DFL

extern void bash_invalid_signal_handler_sentinel (void);
#define INVALID_SIGNAL_HANDLER (SigHandler *)bash_invalid_signal_handler_sentinel

typedef int (Bash::*sh_job_map_func_t)(JOB *, int, int, int);

typedef WORD_LIST * (Bash::*EXPFUNC)(const char *, int);
typedef struct
{
  int curtok, lasttok;
  char *expression, *tp, *lasttp;
  intmax_t tokval;
  char *tokstr;
  int noeval;
  struct lvalue lval;
} EXPR_CONTEXT;

typedef union uwp {
  struct uwp_head {
    union uwp *next;
    sh_uwfunc_t cleanup;
  } head;
  struct {
    struct uwp_head uwp_head;
    void *v;
  } arg;
  struct {
    struct uwp_head uwp_head;
    SAVED_VAR v;
  } sv;
} UNWIND_ELT;

typedef struct {
  int  option;			/* The ulimit option for this limit. */
  int  parameter;		/* Parameter to pass to get_limit (). */
  int  block_factor;		/* Blocking factor for specific limit. */
  const char * const description;	/* Descriptive string to output. */
  const char * const units;	/* scale */
} RESOURCE_LIMITS;

typedef struct _cmd {
  int cmd;
  char *arg;
} ULCMD;

typedef void (Bash::*PFUNC)(const char *, ...);

typedef int (Bash::*sh_alias_map_func_t)(alias_t *);

#define ZPUSHSIZE 16

#define RF_DEVTCP	5

#define RF_DEVUDP	6

#define PIDSTAT_TABLE_SZ 4096

#define NUM_SHELL_FLAGS 20

#define PARAMEXPNEST_MAX	32	// for now


#if defined (HAVE_LONG_DOUBLE) && HAVE_DECL_STRTOLD && !defined(STRTOLD_BROKEN)
typedef long double floatmax_t;
#  define USE_LONG_DOUBLE 1
#  define FLOATMAX_CONV	(char *)"L"
#  define FLOATMAX_CONVLEN 1
#  define strtofltmax	strtold
#else
typedef double floatmax_t;
#  define USE_LONG_DOUBLE 0
#  define FLOATMAX_CONV	""
#  define FLOATMAX_CONVLEN 0
#  define strtofltmax	strtod
#endif


#define POSIXBLK	-2

#define BLOCKSIZE(x)	(((x) == POSIXBLK) ? (posixly_correct ? 512 : 1024) : (x))


typedef struct stream_saver {
  struct stream_saver *next;
  BASH_INPUT bash_input;
  int line;
  BUFFERED_STREAM *bstream;
} STREAM_SAVER;

typedef struct string_saver {
  struct string_saver *next;
  int expand_alias;  /* Value to set expand_alias to when string is popped. */
  char *saved_line;
#if defined (ALIAS)
  alias_t *expander;   /* alias that caused this line to be pushed. */
#endif
  size_t saved_line_size, saved_line_index, saved_line_len;
  int saved_line_terminator;
  int flags;
} STRING_SAVER;

#define MAX_COMPOUND_NEST	256

#define NCMDS	(sizeof(limits) / sizeof(limits[0]))

#  define ZBUFSIZ 4096

#if defined (HAVE_RESOURCE) && defined (RLIMIT_OFILE) && !defined (RLIMIT_NOFILE)
#  define RLIMIT_NOFILE RLIMIT_OFILE
#endif /* HAVE_RESOURCE && RLIMIT_OFILE && !RLIMIT_NOFILE */

#if defined (HAVE_RESOURCE) && defined (RLIMIT_POSIXLOCKS) && !defined (RLIMIT_LOCKS)
#  define RLIMIT_LOCKS RLIMIT_POSIXLOCKS
#endif /* HAVE_RESOURCE && RLIMIT_POSIXLOCKS && !RLIMIT_LOCKS */

/* Some systems have these, some do not. */
#ifdef RLIMIT_FSIZE
#  define RLIMIT_FILESIZE	RLIMIT_FSIZE
#else
#  define RLIMIT_FILESIZE	256
#endif

#ifndef RLIMIT_PIPESIZE
#  define RLIMIT_PIPESIZE	257
#endif

#ifdef RLIMIT_NOFILE
#  define RLIMIT_OPENFILES	RLIMIT_NOFILE
#else
#  define RLIMIT_OPENFILES	258
#endif

#ifdef RLIMIT_VMEM
#  define RLIMIT_VIRTMEM	RLIMIT_VMEM
#  define RLIMIT_VMBLKSZ	1024
#else
#  ifdef RLIMIT_AS
#    define RLIMIT_VIRTMEM	RLIMIT_AS
#    define RLIMIT_VMBLKSZ	1024
#  else
#    define RLIMIT_VIRTMEM	259
#    define RLIMIT_VMBLKSZ	1
#  endif
#endif

#ifdef RLIMIT_NPROC
#  define RLIMIT_MAXUPROC	RLIMIT_NPROC
#else
#  define RLIMIT_MAXUPROC	260
#endif

#if !defined (RLIMIT_PTHREAD) && defined (RLIMIT_NTHR)
#  define RLIMIT_PTHREAD RLIMIT_NTHR
#endif

#if !defined (RLIM_INFINITY)
#  define RLIM_INFINITY 0x7fffffff
#endif

typedef unsigned long UNSIGNED_LONG;


enum yysymbol_kind_t
{
  YYSYMBOL_YYEMPTY = -2,
  YYSYMBOL_YYEOF = 0,                      /* "end of file"  */
  YYSYMBOL_YYerror = 1,                    /* error  */
  YYSYMBOL_YYUNDEF = 2,                    /* "invalid token"  */
  YYSYMBOL_IF = 3,                         /* IF  */
  YYSYMBOL_THEN = 4,                       /* THEN  */
  YYSYMBOL_ELSE = 5,                       /* ELSE  */
  YYSYMBOL_ELIF = 6,                       /* ELIF  */
  YYSYMBOL_FI = 7,                         /* FI  */
  YYSYMBOL_CASE = 8,                       /* CASE  */
  YYSYMBOL_ESAC = 9,                       /* ESAC  */
  YYSYMBOL_FOR = 10,                       /* FOR  */
  YYSYMBOL_SELECT = 11,                    /* SELECT  */
  YYSYMBOL_WHILE = 12,                     /* WHILE  */
  YYSYMBOL_UNTIL = 13,                     /* UNTIL  */
  YYSYMBOL_DO = 14,                        /* DO  */
  YYSYMBOL_DONE = 15,                      /* DONE  */
  YYSYMBOL_FUNCTION = 16,                  /* FUNCTION  */
  YYSYMBOL_COPROC = 17,                    /* COPROC  */
  YYSYMBOL_COND_START = 18,                /* COND_START  */
  YYSYMBOL_COND_END = 19,                  /* COND_END  */
  YYSYMBOL_COND_ERROR = 20,                /* COND_ERROR  */
  YYSYMBOL_IN = 21,                        /* IN  */
  YYSYMBOL_BANG = 22,                      /* BANG  */
  YYSYMBOL_TIME = 23,                      /* TIME  */
  YYSYMBOL_TIMEOPT = 24,                   /* TIMEOPT  */
  YYSYMBOL_TIMEIGN = 25,                   /* TIMEIGN  */
  YYSYMBOL_WORD = 26,                      /* WORD  */
  YYSYMBOL_ASSIGNMENT_WORD = 27,           /* ASSIGNMENT_WORD  */
  YYSYMBOL_REDIR_WORD = 28,                /* REDIR_WORD  */
  YYSYMBOL_NUMBER = 29,                    /* NUMBER  */
  YYSYMBOL_ARITH_CMD = 30,                 /* ARITH_CMD  */
  YYSYMBOL_ARITH_FOR_EXPRS = 31,           /* ARITH_FOR_EXPRS  */
  YYSYMBOL_COND_CMD = 32,                  /* COND_CMD  */
  YYSYMBOL_AND_AND = 33,                   /* AND_AND  */
  YYSYMBOL_OR_OR = 34,                     /* OR_OR  */
  YYSYMBOL_GREATER_GREATER = 35,           /* GREATER_GREATER  */
  YYSYMBOL_LESS_LESS = 36,                 /* LESS_LESS  */
  YYSYMBOL_LESS_AND = 37,                  /* LESS_AND  */
  YYSYMBOL_LESS_LESS_LESS = 38,            /* LESS_LESS_LESS  */
  YYSYMBOL_GREATER_AND = 39,               /* GREATER_AND  */
  YYSYMBOL_SEMI_SEMI = 40,                 /* SEMI_SEMI  */
  YYSYMBOL_SEMI_AND = 41,                  /* SEMI_AND  */
  YYSYMBOL_SEMI_SEMI_AND = 42,             /* SEMI_SEMI_AND  */
  YYSYMBOL_LESS_LESS_MINUS = 43,           /* LESS_LESS_MINUS  */
  YYSYMBOL_AND_GREATER = 44,               /* AND_GREATER  */
  YYSYMBOL_AND_GREATER_GREATER = 45,       /* AND_GREATER_GREATER  */
  YYSYMBOL_LESS_GREATER = 46,              /* LESS_GREATER  */
  YYSYMBOL_GREATER_BAR = 47,               /* GREATER_BAR  */
  YYSYMBOL_BAR_AND = 48,                   /* BAR_AND  */
  YYSYMBOL_DOLPAREN = 49,                  /* DOLPAREN  */
  YYSYMBOL_DOLBRACE = 50,                  /* DOLBRACE  */
  YYSYMBOL_51_ = 51,                       /* '&'  */
  YYSYMBOL_52_ = 52,                       /* ';'  */
  YYSYMBOL_53_n_ = 53,                     /* '\n'  */
  YYSYMBOL_yacc_EOF = 54,                  /* yacc_EOF  */
  YYSYMBOL_55_ = 55,                       /* '|'  */
  YYSYMBOL_56_ = 56,                       /* '>'  */
  YYSYMBOL_57_ = 57,                       /* '<'  */
  YYSYMBOL_58_ = 58,                       /* '-'  */
  YYSYMBOL_59_ = 59,                       /* '{'  */
  YYSYMBOL_60_ = 60,                       /* '}'  */
  YYSYMBOL_61_ = 61,                       /* '('  */
  YYSYMBOL_62_ = 62,                       /* ')'  */
  YYSYMBOL_YYACCEPT = 63,                  /* $accept  */
  YYSYMBOL_inputunit = 64,                 /* inputunit  */
  YYSYMBOL_word_list = 65,                 /* word_list  */
  YYSYMBOL_redirection = 66,               /* redirection  */
  YYSYMBOL_simple_command_element = 67,    /* simple_command_element  */
  YYSYMBOL_redirection_list = 68,          /* redirection_list  */
  YYSYMBOL_simple_command = 69,            /* simple_command  */
  YYSYMBOL_command = 70,                   /* command  */
  YYSYMBOL_shell_command = 71,             /* shell_command  */
  YYSYMBOL_for_command = 72,               /* for_command  */
  YYSYMBOL_arith_for_command = 73,         /* arith_for_command  */
  YYSYMBOL_select_command = 74,            /* select_command  */
  YYSYMBOL_case_command = 75,              /* case_command  */
  YYSYMBOL_function_def = 76,              /* function_def  */
  YYSYMBOL_function_body = 77,             /* function_body  */
  YYSYMBOL_subshell = 78,                  /* subshell  */
  YYSYMBOL_comsub = 79,                    /* comsub  */
  YYSYMBOL_funsub = 80,                    /* funsub  */
  YYSYMBOL_coproc = 81,                    /* coproc  */
  YYSYMBOL_if_command = 82,                /* if_command  */
  YYSYMBOL_group_command = 83,             /* group_command  */
  YYSYMBOL_arith_command = 84,             /* arith_command  */
  YYSYMBOL_cond_command = 85,              /* cond_command  */
  YYSYMBOL_elif_clause = 86,               /* elif_clause  */
  YYSYMBOL_case_clause = 87,               /* case_clause  */
  YYSYMBOL_pattern_list = 88,              /* pattern_list  */
  YYSYMBOL_case_clause_sequence = 89,      /* case_clause_sequence  */
  YYSYMBOL_pattern = 90,                   /* pattern  */
  YYSYMBOL_compound_list = 91,             /* compound_list  */
  YYSYMBOL_list0 = 92,                     /* list0  */
  YYSYMBOL_list1 = 93,                     /* list1  */
  YYSYMBOL_simple_list_terminator = 94,    /* simple_list_terminator  */
  YYSYMBOL_list_terminator = 95,           /* list_terminator  */
  YYSYMBOL_nullcmd_terminator = 96,        /* nullcmd_terminator  */
  YYSYMBOL_newline_list = 97,              /* newline_list  */
  YYSYMBOL_simple_list = 98,               /* simple_list  */
  YYSYMBOL_simple_list1 = 99,              /* simple_list1  */
  YYSYMBOL_pipeline_command = 100,         /* pipeline_command  */
  YYSYMBOL_pipeline = 101,                 /* pipeline  */
  YYSYMBOL_timespec = 102                  /* timespec  */
};
typedef enum yysymbol_kind_t yysymbol_kind_t;


struct tokeninfo {
  int lineno;
  int token;
};

#ifndef Int
#define Int 1
#endif
#ifndef Charp
#define Charp 2
#endif

typedef int (Bash::*setopt_set_func_t)(int, char *);

typedef int (Bash::*setopt_get_func_t)(char *);

class Bash {
public:
  /* data members: the shell's writable global state */
  int alias_expand_all = 0;
  HASH_TABLE *aliases = (HASH_TABLE *)NULL;
  char *spacesep = (char *)" ";
  int array_expand_once = 0;
  int split_kvpair_assignments = 0;
  int	sp;
  char    *list_optarg;
  int	list_optflags;
  int	list_optopt;
  int	list_opttype;
  WORD_LIST *lhead = (WORD_LIST *)NULL;
  WORD_LIST	*lcurrent = (WORD_LIST *)NULL;
  WORD_LIST	*loptend;
  int loop_level = 0;
  int breaking = 0;
  int continuing = 0;
  int cdspelling = 0;
  int cdable_vars;
  int eflag;
  int xattrflag;
  int xattrfd = -1;
  int verbatim_pwd;
  sh_builtin_func_t last_shell_builtin = (sh_builtin_func_t )NULL;
  sh_builtin_func_t this_shell_builtin = (sh_builtin_func_t )NULL;
  int changed_dollar_vars;
  char *the_current_working_directory = (char *)NULL;
#if defined (DEFAULT_ECHO_TO_XPG) || defined (STRICT_POSIX)
  int xpg_echo = 1;
#else
  int xpg_echo = 0;
#endif
  int sourcelevel = 0;
  int parse_and_execute_level = 0;
  int no_exit_on_failed_exec;
  int sourced_logout;
  char *sh_optarg = 0;
  int sh_optind = 0;
  int sh_curopt;
  char *nextchar;
  int sh_charindex;
  int sh_opterr = 1;
  int sh_optopt = '?';
  int sh_badopt = 0;
  WORD_LIST *pf_garglist, *orig_arglist;
  int retval;
  int conversion_error;
  int vflag = 0;
  int bindflags = 0;
  char *vbuf, *vname;
  size_t vbsize;
  size_t vblen;
  char **narg_argv;
  int narg_argc;
  int narg_maxind;
  int narg_curind;
  intmax_t tw;
  char *conv_buf;
  size_t conv_bufsize;
  char **pushd_directory_list = (char **)NULL;
  size_t directory_list_size;
  int directory_list_offset;
  sh_timer *read_timeout;
  int reading, tty_modified;
  struct ttsave termsave;
  int previous_option_value;
  int print_shift_error;
  int expand_once_flag;
  int extglob_flag = EXTGLOB_DEFAULT;
  int expaliases_flag = 0;
  int shopt_login_shell;
  int shopt_compat31;
  int shopt_compat32;
  int shopt_compat40;
  int shopt_compat41;
  int shopt_compat42;
  int shopt_compat43;
  int shopt_compat44;
  struct {
    char *name;
    int  *value;
    shopt_set_func_t set_func;
  } shopt_vars[44] = {
  #if defined (ARRAY_VARS)
    { (char *)"array_expand_once", &expand_once_flag, &Bash::set_array_expand },
    { (char *)"assoc_expand_once", &expand_once_flag, &Bash::set_array_expand },
  #endif
    { (char *)"autocd", &autocd, (shopt_set_func_t )NULL },
  #if defined (ARRAY_VARS)
    { (char *)"bash_source_fullpath", &bash_source_fullpath, (shopt_set_func_t )NULL },
  #endif
    { (char *)"cdable_vars", &cdable_vars, (shopt_set_func_t )NULL },
    { (char *)"cdspell", &cdspelling, (shopt_set_func_t )NULL },
    { (char *)"checkhash", &check_hashed_filenames, (shopt_set_func_t )NULL },
    { (char *)"checkjobs", &check_jobs_at_exit, (shopt_set_func_t )NULL },
    { (char *)"compat31", &shopt_compat31, &Bash::set_compatibility_level },
    { (char *)"compat32", &shopt_compat32, &Bash::set_compatibility_level },
    { (char *)"compat40", &shopt_compat40, &Bash::set_compatibility_level },
    { (char *)"compat41", &shopt_compat41, &Bash::set_compatibility_level },
    { (char *)"compat42", &shopt_compat42, &Bash::set_compatibility_level },
    { (char *)"compat43", &shopt_compat43, &Bash::set_compatibility_level },
    { (char *)"compat44", &shopt_compat44, &Bash::set_compatibility_level },
    { (char *)"dotglob", &glob_dot_filenames, (shopt_set_func_t )NULL },
    { (char *)"execfail", &no_exit_on_failed_exec, (shopt_set_func_t )NULL },
    { (char *)"expand_aliases", &expaliases_flag, &Bash::shopt_set_expaliases },
  #if defined (DEBUGGER)
    { (char *)"extdebug", &debugging_mode, &Bash::shopt_set_debug_mode },
  #endif
  #if defined (EXTENDED_GLOB)
    { (char *)"extglob", &extglob_flag, &Bash::shopt_set_extglob },
  #endif
    { (char *)"extquote", &extended_quote, (shopt_set_func_t )NULL },
    { (char *)"failglob", &fail_glob_expansion, (shopt_set_func_t )NULL },
    { (char *)"globasciiranges", &glob_asciirange, (shopt_set_func_t )NULL },
    { (char *)"globskipdots", &glob_always_skip_dot_and_dotdot, (shopt_set_func_t )NULL },
    { (char *)"globstar", &glob_star, (shopt_set_func_t )NULL },
    { (char *)"gnu_errfmt", &gnu_error_format, (shopt_set_func_t )NULL },
    { (char *)"huponexit", &hup_on_exit, (shopt_set_func_t )NULL },
    { (char *)"inherit_errexit", &inherit_errexit, (shopt_set_func_t )NULL },
    { (char *)"interactive_comments", &interactive_comments, &Bash::set_shellopts_after_change },
    { (char *)"lastpipe", &lastpipe_opt, (shopt_set_func_t )NULL },
    { (char *)"localvar_inherit", &localvar_inherit, (shopt_set_func_t )NULL },
    { (char *)"localvar_unset", &localvar_unset, (shopt_set_func_t )NULL },
    { (char *)"login_shell", &shopt_login_shell, &Bash::set_login_shell },
    { (char *)"nocaseglob", &glob_ignore_case, (shopt_set_func_t )NULL },
    { (char *)"nocasematch", &match_ignore_case, (shopt_set_func_t )NULL },
    { (char *)"noexpand_translation", &singlequote_translations, (shopt_set_func_t )NULL },
    { (char *)"nullglob",	&allow_null_glob_expansion, (shopt_set_func_t )NULL },
    { (char *)"patsub_replacement", &patsub_replacement, (shopt_set_func_t )NULL },
  #if defined (RESTRICTED_SHELL)
    { (char *)"restricted_shell", &restricted_shell, &Bash::set_restricted_shell },
  #endif
    { (char *)"shift_verbose", &print_shift_error, (shopt_set_func_t )NULL },
    { (char *)"sourcepath", &source_uses_path, (shopt_set_func_t )NULL },
    { (char *)"varredir_close", &varassign_redir_autoclose, (shopt_set_func_t )NULL },
    { (char *)"xpg_echo", &xpg_echo, (shopt_set_func_t )NULL },
    { (char *)0, (int *)0, (shopt_set_func_t )NULL }
  };
  int source_uses_path = 1;
  int source_searches_cwd = 1;
  RESOURCE_LIMITS limits[18] = {
  #ifdef RLIMIT_NPTS
    { 'P',	RLIMIT_NPTS,  1,	"number of pseudoterminals",	(char *)NULL },
  #endif
  #ifdef RLIMIT_RTTIME
    { 'R',	RLIMIT_RTTIME,  1,	"real-time non-blocking time",	"microseconds" },
  #endif
  #ifdef RLIMIT_PTHREAD
    { 'T',	RLIMIT_PTHREAD, 1,	"number of threads",	(char *)NULL },
  #endif
  #ifdef RLIMIT_SBSIZE
    { 'b',	RLIMIT_SBSIZE,  1,	"socket buffer size",	"bytes" },
  #endif
  #ifdef RLIMIT_CORE
    { 'c',	RLIMIT_CORE,  POSIXBLK,	"core file size",	"blocks" },
  #endif
  #ifdef RLIMIT_DATA
    { 'd',	RLIMIT_DATA,  1024,	"data seg size",	"kbytes" },
  #endif
  #ifdef RLIMIT_NICE
    { 'e',	RLIMIT_NICE,  1,	"scheduling priority",	(char *)NULL },
  #endif
    { 'f',	RLIMIT_FILESIZE, POSIXBLK,	"file size",		"blocks" },
  #ifdef RLIMIT_SIGPENDING
    { 'i',	RLIMIT_SIGPENDING, 1,	"pending signals",	(char *)NULL },
  #endif
  #ifdef RLIMIT_KQUEUES
    { 'k',	RLIMIT_KQUEUES, 1,	"max kqueues",		(char *)NULL },
  #endif
  #ifdef RLIMIT_MEMLOCK
    { 'l',	RLIMIT_MEMLOCK, 1024,	"max locked memory",	"kbytes" },
  #endif
  #ifdef RLIMIT_RSS
    { 'm',	RLIMIT_RSS,   1024,	"max memory size",	"kbytes" },
  #endif /* RLIMIT_RSS */
    { 'n',	RLIMIT_OPENFILES, 1,	"open files",		(char *)NULL},
    { 'p',	RLIMIT_PIPESIZE, 512,	"pipe size", 		"512 bytes" },
  #ifdef RLIMIT_MSGQUEUE
    { 'q',	RLIMIT_MSGQUEUE, 1,	"POSIX message queues",	"bytes" },
  #endif
  #ifdef RLIMIT_RTPRIO
    { 'r',	RLIMIT_RTPRIO,  1,	"real-time priority",	(char *)NULL },
  #endif
  #ifdef RLIMIT_STACK
    { 's',	RLIMIT_STACK, 1024,	"stack size",		"kbytes" },
  #endif
  #ifdef RLIMIT_CPU
    { 't',	RLIMIT_CPU,      1,	"cpu time",		"seconds" },
  #endif /* RLIMIT_CPU */
    { 'u',	RLIMIT_MAXUPROC, 1,	"max user processes",	(char *)NULL },
  #if defined (HAVE_RESOURCE)
    { 'v',	RLIMIT_VIRTMEM, RLIMIT_VMBLKSZ, "virtual memory", "kbytes" },
  #endif
  #ifdef RLIMIT_SWAP
    { 'w',	RLIMIT_SWAP,	1024,	"swap size",		"kbytes" },
  #endif
  #ifdef RLIMIT_LOCKS
    { 'x',	RLIMIT_LOCKS,	1,	"file locks",		(char *)NULL },
  #endif
    { -1, -1, -1, (char *)NULL, (char *)NULL }
  };
  ULCMD *cmdlist;
  int ncmd;
  size_t cmdlistsz;
  char optstring[4 + 2 * NCMDS];
  procenv_t wait_intr_buf;
  int wait_intr_flag;
  int gnu_error_format = 0;
  int stdin_redir;
  char *this_command_name;
  char *the_printed_command_except_trap;
  COMMAND *currently_executing_command;
  int return_catch_flag;
  int return_catch_value;
  procenv_t return_catch;
  volatile int last_command_exit_value;
  int last_command_exit_signal;
  int builtin_ignoring_errexit = 0;
  REDIRECT *redirection_undo_list = (REDIRECT *)NULL;
  REDIRECT *exec_redirection_undo_list = (REDIRECT *)NULL;
  int executing_builtin = 0;
  int interrupt_execution = 0;
  int retain_fifos = 0;
  int comsub_ignore_return = 0;
  int subshell_environment;
  int subshell_level = 0;
  SHELL_VAR *this_shell_function;
  int match_ignore_case = 0;
  int executing_command_builtin = 0;
  struct stat SB;
  int special_builtin_failed;
  int function_line_number;
  int showing_function_line;
  int connection_count;
  int line_number_for_err_trap;
  int funcnest = 0;
  int funcnest_max = 0;
  int evalnest = 0;
  int evalnest_max = EVALNEST_MAX;
  int sourcenest = 0;
  int sourcenest_max = SOURCENEST_MAX;
  volatile int from_return_trap = 0;
  int lastpipe_opt = 0;
  struct fd_bitmap *current_fds_to_close = (struct fd_bitmap *)NULL;
  struct sh_spawn_spec spawn_spec = {};
  struct sh_spawn_result spawn_result = {};
  Coproc sh_coproc = { 0, NO_PID, -1, -1, 0, 0, 0, 0, 0 };
  cplist_t coproc_list = {0, 0, 0};
  int LINES, COLS, tabsize;
  char	*expression;
  char	*tp;
  char	*lasttp;
  int	curtok;
  int	lasttok;
  int	assigntok;
  char	*tokstr;
  intmax_t	tokval;
  int	noeval;
  procenv_t evalbuf;
  int	already_expanded;
  struct lvalue curlval = {0, 0, 0, -1};
  struct lvalue lastlval = {0, 0, 0, -1};
  EXPR_CONTEXT **expr_stack;
  int expr_depth;
  size_t expr_stack_size;
  char *file_to_lose_on;
  int check_hashed_filenames = CHECKHASH_DEFAULT;
  int dot_found_in_search = 0;
  struct ignorevar execignore =
  {
    (char *)"EXECIGNORE",
    NULL,
    0,
    NULL,
    NULL
  };
  int mark_modified_vars = 0;
  int asynchronous_notification = 0;
  int errexit_flag = 0;
  int exit_immediately_on_error = 0;
  int disallow_filename_globbing = 0;
  int place_keywords_in_env = 0;
  int read_but_dont_execute = 0;
  int just_one_command = 0;
  int noclobber = 0;
  int unbound_vars_is_error = 0;
  int echo_input_at_read = 0;
  int verbose_flag = 0;
  int echo_command_at_execute = 0;
  int forced_interactive = 0;
  int no_symbolic_links = 0;
  int hashing_enabled = 1;
  int interactive_comments = 1;
  int restricted = 0;
  int restricted_shell = 0;
  int privileged_mode = 0;
  int brace_expansion = 1;
  int function_trace_mode = 0;
  int error_trace_mode = 0;
  int pipefail_opt = 0;
  char optflags[NUM_SHELL_FLAGS+4] = { '+' };
  struct {
    int *posix_mode_var;
  } posix_vars[6] = 
  {
    &interactive_comments,
    &source_uses_path,
    &expaliases_flag,
    &inherit_errexit,
    &print_shift_error,
    0
  };
  char *saved_posix_vars = 0;
  char tdir[PATH_MAX];
  char **bash_tilde_prefixes;
  char **bash_tilde_prefixes2;
  char **bash_tilde_suffixes;
  char **bash_tilde_suffixes2;
  int ngroups, maxgroups;
  GETGROUPS_T *group_array = (GETGROUPS_T *)NULL;
  HASH_TABLE *hashed_filenames = (HASH_TABLE *)NULL;
  char localbuf[1024];
  int local_index = 0, local_bufused = 0;
  int bash_input_fd_changed;
  BUFFERED_STREAM **buffers = (BUFFERED_STREAM **)NULL;
  int nbuffers;
  struct jobstats zerojs = { -1L, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NO_JOB, NO_JOB, 0, 0 };
  struct jobstats js = { -1L, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NO_JOB, NO_JOB, 0, 0 };
  ps_index_t pidstat_table[PIDSTAT_TABLE_SZ];
  struct bgpids bgpids = { 0, 0, 0, 0 };
  struct procchain procsubs = { 0, 0, 0 };
  JOB **jobs = (JOB **)NULL;
  pid_t shell_pgrp = NO_PID;
  pid_t pipeline_pgrp = (pid_t)0;
  volatile pid_t last_made_pid = NO_PID;
  volatile pid_t last_asynchronous_pid = NO_PID;
  PROCESS *the_pipeline = (PROCESS *)NULL;
  PROCESS *comsub_pipeline = (PROCESS *)NULL;
  int already_making_children = 0;
  PROCESS *last_procsub_child = (PROCESS *)NULL;
  pid_t last_procsub_pid = NO_PID;
  int want_job_notifications = 0;
  int *pstatuses;
  int statsize;
  int sigchld;
  int queue_sigchld;
  struct pipeline_saver *saved_pipeline;
  int jobs_list_frozen;
  char retcode_name_buffer[64];
  SigHandler *old_sigint_handler = INVALID_SIGNAL_HANDLER;
  SigHandler *cur_sigint_handler = INVALID_SIGNAL_HANDLER;
  int wait_sigint_received;
  int child_caught_sigint;
  int waiting_for_child;
  int noglob_dot_filenames = 1;
  int glob_ignore_case = 0;
  int glob_always_skip_dot_and_dotdot = 1;
  char *glob_error_return;
  struct globval finddirs_error_return;
  int glob_asciirange = GLOBASCII_DEFAULT;
  int glob_recursion_depth;
  mbstate_t local_state;
  int local_state_use = 0;
  iconv_t conv_fromfs = (iconv_t)-1;
  iconv_t conv_tofs = (iconv_t)-1;
  char *outbuf = 0;
  size_t outlen = 0;
  char *last_tempenv_value = (char *)NULL;
  char *nullpath = (char *)"";
  u_bits32_t rseed = 1;
  u_bits32_t rseed32 = 1073741823;
  int last_rand32;
  int urandfd = -1;
  TTYSTRUCT ttin, ttout;
  int ttsaved = 0;
  char *sys_tmpdir = (char *)NULL;
  int ntmpfiles;
  int tmpnamelen = -1;
  unsigned long filenum = 1L;
  int multiplier[7] = { 1, 100000, 10000, 1000, 100, 10, 1 };
  int u32init = 0;
  int utf8locale = 0;
  iconv_t localconv;
  char charsetbuf[40];
  size_t zpushind, zpopind;
  unsigned char zpushbuf[ZPUSHSIZE];
  unsigned char zbufchar;
  char lbuf[ZBUFSIZ];
  size_t lind, lused;
  const char *default_prefixes[3] =
    { " ~", "\t~", (const char *)NULL };
  const char *default_suffixes[3] =
    { " ", "\n", (const char *)NULL };
  tilde_hook_func_t tilde_expansion_preexpansion_hook = (tilde_hook_func_t )NULL;
  tilde_hook_func_t tilde_expansion_failure_hook = (tilde_hook_func_t )NULL;
  char **tilde_additional_prefixes = (char **)default_prefixes;
  char **tilde_additional_suffixes = (char **)default_suffixes;
  GENERIC_LIST global_error_list;
  int locale_mb_cur_max;
  int locale_shiftstates = 0;
  int singlequote_translations = 0;
  char *default_locale;
  char *lc_all;
  char *lang;
  int here_doc_first_line = 0;
  sh_obj_cache_t wdcache = {0, 0, 0};
  sh_obj_cache_t wlcache = {0, 0, 0};
  int glob_dot_filenames;
  int extended_glob = EXTGLOB_DEFAULT;
  int glob_star = 0;
  struct ignorevar globignore =
  {
    (char *)"GLOBIGNORE",
    (struct ign *)0,
    0,
    (char *)0,
    (sh_iv_item_func_t )0,
  };
  int glob_sorttype = SORT_NONE;
  STRING_INT_ALIST sorttypes[9] = {
    { (char *)"name",	SORT_NAME },
    { (char *)"size",	SORT_SIZE },
    { (char *)"mtime",	SORT_MTIME },
    { (char *)"atime",	SORT_ATIME },
    { (char *)"ctime",	SORT_CTIME },
    { (char *)"blocks",	SORT_BLOCKS },
    { (char *)"numeric",	SORT_NUMERIC },
    { (char *)"nosort",	SORT_NOSORT },
    { (char *)NULL,	-1 }
  };
  struct globstat glob_nullstat = { -1, { -1, -1 }, { -1, -1 }, { -1, -1 }, -1 };
  int indentation;
  int indentation_amount = 4;
  char *the_printed_command = (char *)NULL;
  size_t the_printed_command_size = 0;
  int command_string_index = 0;
  int xtrace_fd = -1;
  FILE *xtrace_fp = 0;
  int inside_function_def;
  int skip_this_indent;
  int was_heredoc;
  int printing_connection;
  int printing_comsub;
  REDIRECT *deferred_heredocs;
  int group_command_nesting;
  char *indirection_string = 0;
  size_t indirection_stringsiz = 0;
  char *indentation_string;
  size_t indentation_size;
  int expanding_redir;
  int varassign_redir_autoclose = 0;
  REDIRECTEE rd;
  int heredoc_errno;
  STRING_INT_ALIST _redir_special_filenames[3] = {
  #if !defined (HAVE_DEV_FD)
    { "/dev/fd/[0-9]*", RF_DEVFD },
  #endif
  #if !defined (HAVE_DEV_STDIN)
    { "/dev/stderr", RF_DEVSTDERR },
    { "/dev/stdin", RF_DEVSTDIN },
    { "/dev/stdout", RF_DEVSTDOUT },
  #endif
  #if defined (NETWORK_REDIRECTIONS)
    { (char *)"/dev/tcp/*/*", RF_DEVTCP },
    { (char *)"/dev/udp/*/*", RF_DEVUDP },
  #endif
    { (char *)NULL, -1 }
  };
  int shell_initialized = 0;
  int bash_argv_initialized = 0;
  COMMAND *global_command = (COMMAND *)NULL;
  struct user_info current_user =
  {
    (uid_t)-1, (uid_t)-1, (uid_t)-1,
    (gid_t)-1, (gid_t)-1, (gid_t)-1,
    (char *)NULL, (char *)NULL, (char *)NULL
  };
  char *current_host_name = (char *)NULL;
  int login_shell = 0;
  int su_shell = 0;
  int interactive = 0;
  int interactive_shell = 0;
  int hup_on_exit = 0;
  int check_jobs_at_exit = 0;
  int autocd = 0;
  int startup_state = 0;
  int reading_shell_script = 0;
  int ssh_reading_startup_files = 0;
  int debugging_login_shell = 0;
  char **shell_environment;
  int parsing_command = 0;
  int executing = 0;
  int current_command_number = 1;
  int indirection_level = 0;
  char *shell_name = (char *)NULL;
  time_t shell_start_time;
  struct timeval shellstart;
  int have_devfd = HAVE_DEV_FD;
  char *bashrc_file;
  int act_like_sh;
  int sourced_env;
  int running_setuid;
  int debugging;
  int no_rc;
  int no_profile;
  int do_version;
  int make_login_shell;
  int want_initial_help;
  int debugging_mode = 0;
  int no_line_editing;
  int dump_translatable_strings;
  int dump_po_strings;
  int wordexp_only = 0;
  int protected_mode = 0;
  int pretty_print_mode = 0;
  int posixly_correct = 0;
  procenv_t subshell_top_level;
  int subshell_argc;
  char **subshell_argv;
  char **subshell_envp;
  char *exec_argv0;
  int default_buffered_input = -1;
  int read_from_stdin;
  int want_pending_command;
  char *command_execution_string;
  char *shell_script_filename;
  int shell_reinitialized = 0;
  FILE *default_input;
  STRING_INT_ALIST *shopt_alist;
  int shopt_ind = 0, shopt_len = 0;
  volatile sig_atomic_t interrupt_state = 0;
  volatile sig_atomic_t sigterm_received = 0;
  volatile sig_atomic_t terminating_signal = 0;
  volatile int builtin_catch_sigpipe = 0;
  procenv_t top_level;
  sigset_t top_level_mask;
  int interrupt_immediately = 0;
  int terminate_immediately = 0;
  struct termsig terminating_signals[17] = {
  #ifdef SIGHUP
  {  SIGHUP, NULL_HANDLER, 0 },
  #endif
  
  #ifdef SIGINT
  {  SIGINT, NULL_HANDLER, 0 },
  #endif
  
  #ifdef SIGILL
  {  SIGILL, NULL_HANDLER, 0, 1},
  #endif
  
  #ifdef SIGTRAP
  {  SIGTRAP, NULL_HANDLER, 0, 1 },
  #endif
  
  #ifdef SIGIOT
  {  SIGIOT, NULL_HANDLER, 0, 1 },
  #endif
  
  #ifdef SIGDANGER
  {  SIGDANGER, NULL_HANDLER, 0 },
  #endif
  
  #ifdef SIGEMT
  {  SIGEMT, NULL_HANDLER, 0 },
  #endif
  
  #ifdef SIGFPE
  {  SIGFPE, NULL_HANDLER, 0, 1 },
  #endif
  
  #ifdef SIGBUS
  {  SIGBUS, NULL_HANDLER, 0, 1 },
  #endif
  
  #ifdef SIGSEGV
  {  SIGSEGV, NULL_HANDLER, 0, 1 },
  #endif
  
  #ifdef SIGSYS
  {  SIGSYS, NULL_HANDLER, 0, 1 },
  #endif
  
  #ifdef SIGPIPE
  {  SIGPIPE, NULL_HANDLER, 0 },
  #endif
  
  #ifdef SIGALRM
  {  SIGALRM, NULL_HANDLER, 0 },
  #endif
  
  #ifdef SIGTERM
  {  SIGTERM, NULL_HANDLER, 0 },
  #endif
  
  /* These don't generate core dumps on anything but Linux, but we're doing
     this just for Linux anyway. */
  #ifdef SIGXCPU
  {  SIGXCPU, NULL_HANDLER, 0, 1 },
  #endif
  
  #ifdef SIGXFSZ
  {  SIGXFSZ, NULL_HANDLER, 0, 1 },
  #endif
  
  #ifdef SIGVTALRM
  {  SIGVTALRM, NULL_HANDLER, 0 },
  #endif
  
  #if 0
  #ifdef SIGPROF
  {  SIGPROF, NULL_HANDLER, 0 },
  #endif
  #endif
  
  #ifdef SIGLOST
  {  SIGLOST, NULL_HANDLER, 0 },
  #endif
  
  #ifdef SIGUSR1
  {  SIGUSR1, NULL_HANDLER, 0 },
  #endif
  
  #ifdef SIGUSR2
  {  SIGUSR2, NULL_HANDLER, 0 },
  #endif
  };
  int termsigs_initialized = 0;
  int handling_termsig = 0;
  pid_t last_command_subst_pid = NO_PID;
  pid_t current_command_subst_pid = NO_PID;
  int last_command_subst_status = 0;
  SHELL_VAR *ifs_var;
  char *ifs_value;
  unsigned char ifs_cmap[UCHAR_MAX + 1];
  int ifs_is_set, ifs_is_null;
  unsigned char ifs_firstc[MB_LEN_MAX];
  size_t ifs_firstc_len;
  int inherit_errexit = 0;
  int assigning_in_environment;
  WORD_LIST *subst_assign_varlist = (WORD_LIST *)NULL;
  int no_longjmp_on_fatal_error = 0;
  int allow_null_glob_expansion;
  int fail_glob_expansion;
  int patsub_replacement = PATSUB_REPLACE_DEFAULT;
  int executing_funsub = 0;
  WORD_LIST *cached_quoted_dollar_at = 0;
  WORD_LIST expand_word_error, expand_word_fatal;
  WORD_DESC expand_wdesc_error, expand_wdesc_fatal;
  char expand_param_error, expand_param_fatal, expand_param_unset;
  char extract_string_error, extract_string_fatal;
  int expand_no_split_dollar_star = 0;
  WORD_LIST *garglist = (WORD_LIST *)NULL;
  int dbstate[PARAMEXPNEST_MAX];
  pid_t *dev_fd_list = (pid_t *)NULL;
  int nfds;
  int totfds;
  SHELL_VAR lambdafunc = { (char *)".bash.lambda", 0, 0, 0, 0, 0, 0 };
  char abstab[256] = { '\1' };
  procenv_t test_exit_buf;
  int test_error_return;
  int pos;
  int argc;
  char **argv;
  int test_noeval;
  int sigmodes[BASH_NSIG];
  SigHandler *original_signals[NSIG];
  char *trap_list[BASH_NSIG];
  int pending_traps[NSIG];
  int running_trap;
  int trap_return_context;
  int trap_saved_exit_value;
  int wait_signal_received;
  int trapped_signal_received;
  int suppress_debug_trap_verbose = 0;
  int catch_flag;
  UNWIND_ELT *unwind_protect_list = (UNWIND_ELT *)NULL;
  sh_obj_cache_t uwcache = {0, 0, 0};
  VAR_CONTEXT *global_variables = (VAR_CONTEXT *)NULL;
  VAR_CONTEXT *shell_variables = (VAR_CONTEXT *)NULL;
  HASH_TABLE *shell_functions = (HASH_TABLE *)NULL;
  HASH_TABLE *invalid_env = (HASH_TABLE *)NULL;
  HASH_TABLE *shell_function_defs = (HASH_TABLE *)NULL;
  int variable_context = 0;
  int localvar_inherit = 0;
  int localvar_unset = 0;
  HASH_TABLE *temporary_env = (HASH_TABLE *)NULL;
  int tempenv_assign_error;
  char *dollar_vars[10];
  WORD_LIST *rest_of_args = (WORD_LIST *)NULL;
  int posparam_count = 0;
  pid_t dollar_dollar_pid;
  /* stage 6: the instance's umask (DESIGN.md 6, umask row; Q6).  Read at
     startup from the process, then only the builtin changes it; the spawn
     child applies it and files created here are fchmod'ed to it. */
  /* stage 6: the environment the instance was created with (argv envp),
     before shell variables exist (getenv at startup, DESIGN.md 6). */
  char **sh_launch_env = (char **)NULL;
  /* stage 6: the instance's declared identity (DESIGN.md 6 process ids row;
     Q7).  The thin CLI is the only instance in its process, so it gets the
     real pid; the multi-instance API of stage 8 selects a virtual id here. */
  pid_t sh_pid = 0;
  pid_t sh_ppid = 0;
  void init_ids (void);
  mode_t sh_umask = 0;
  void init_umask (void);
  /* stage 6: the instance's resource limits (DESIGN.md 6, umask/rlimits
     row).  Read from the process once at startup; only the ulimit builtin
     changes them; the spawn child materialises them. */
  struct rlimit sh_rlimits[SH_RLIMITS_MAX] = {};
  void init_rlimits (void);
  void apply_instance_limits_before_exec (void);
  int sh_limit_get (int resource, struct rlimit *out);
  int array_needs_making = 1;
  int shell_level = 0;
  int bash_source_fullpath = BASH_SOURCE_FULLPATH_DEFAULT;
  char **export_env = (char **)NULL;
  int export_env_index;
  size_t export_env_size;
  SHELL_VAR nameref_invalid_value;
  SHELL_VAR nameref_maxloop_value;
  HASH_TABLE *last_table_searched;
  VAR_CONTEXT *last_context_searched;
  intmax_t seconds_value_assigned;
  int last_random_value;
  int seeded_subshell = 0;
  char *static_shell_name = 0;
  char **tempvar_list;
  int tvlist_ind;
  struct saved_dollar_vars *dollar_arg_stack = (struct saved_dollar_vars *)NULL;
  size_t dollar_arg_stack_slots;
  int dollar_arg_stack_index;
  struct name_and_function special_vars[23] = {
    { (char *)"BASH_COMPAT", &Bash::sv_shcompat },
    { (char *)"BASH_XTRACEFD", &Bash::sv_xtracefd },
  
    { (char *)"CHILD_MAX", &Bash::sv_childmax },
  
  
    { (char *)"EXECIGNORE", &Bash::sv_execignore },
  
    { (char *)"FUNCNEST", &Bash::sv_funcnest },
  
    { (char *)"GLOBIGNORE", &Bash::sv_globignore },
    { (char *)"GLOBSORT", &Bash::sv_globsort },
  
  
  #if defined (__CYGWIN__)
    { "HOME", sv_home },
  #endif
  
  
    { (char *)"IFS", &Bash::sv_ifs },
    { (char *)"IGNOREEOF", &Bash::sv_ignoreeof },
  
    { (char *)"LANG", &Bash::sv_locale },
    { (char *)"LC_ALL", &Bash::sv_locale },
    { (char *)"LC_COLLATE", &Bash::sv_locale },
    { (char *)"LC_CTYPE", &Bash::sv_locale },
    { (char *)"LC_MESSAGES", &Bash::sv_locale },
    { (char *)"LC_NUMERIC", &Bash::sv_locale },
    { (char *)"LC_TIME", &Bash::sv_locale },
  
  
    { (char *)"OPTERR", &Bash::sv_opterr },
    { (char *)"OPTIND", &Bash::sv_optind },
  
    { (char *)"PATH", &Bash::sv_path },
    { (char *)"POSIXLY_CORRECT", &Bash::sv_strict_posix },
  
  
    { (char *)"TZ", &Bash::sv_tz },
  
  
    { (char *)"ignoreeof", &Bash::sv_ignoreeof },
  
    { (char *)0, (sh_sv_func_t )0 }
  };
  int shell_compatibility_level = DEFAULT_COMPAT_LEVEL;
  char *shell_input_line_property = NULL;
  size_t shell_input_line_propsize = 0;
  char *primary_prompt = PPROMPT;
  char *secondary_prompt = SPROMPT;
  char *ps1_prompt, *ps2_prompt;
  char **prompt_string_pointer = (char **)NULL;
  char *current_prompt_string;
  int expand_aliases = 0;
  int extended_quote = 1;
  int current_command_line_count;
  int saved_command_line_count;
  int shell_eof_token;
  int current_token;
  int parser_state;
  REDIRECT *redir_stack[HEREDOC_MAX];
  int need_here_doc;
  int heredoc_string;
  char *shell_input_line = (char *)NULL;
  size_t shell_input_line_index;
  size_t shell_input_line_size;
  size_t shell_input_line_len;
  int shell_input_line_terminator;
  int eol_ungetc_lookahead = 0;
  int simplecmd_lineno = -1;
  int save_simple_lineno = -1;
  int function_dstart;
  int save_dstart = -1;
  int function_bstart;
  int save_bstart = -1;
  int arith_for_lineno;
  char *current_decoded_prompt;
  int last_read_token;
  int token_before_that;
  int two_tokens_ago;
  struct tokeninfo compoundcmd_lineno[MAX_COMPOUND_NEST+1];
  int compoundcmd_top = -1;
  int token_to_read;
  WORD_DESC *word_desc_to_read;
  REDIRECTEE source;
  REDIRECTEE redir;
  FILE *yyoutstream;
  FILE *yyerrstream;
  int yychar;
  YYSTYPE yylval;
  int yynerrs;
  int EOF_Reached = 0;
  BASH_INPUT bash_input;
  int line_number = 0;
  int line_number_base = 0;
  int cond_lineno;
  int cond_token;
  STREAM_SAVER *stream_list = (STREAM_SAVER *)NULL;
  STRING_SAVER *pushed_string_list = (STRING_SAVER *)NULL;
  STRING_INT_ALIST word_token_alist[23] = {
    { (char *)"if", IF },
    { (char *)"then", THEN },
    { (char *)"else", ELSE },
    { (char *)"elif", ELIF },
    { (char *)"fi", FI },
    { (char *)"case", CASE },
    { (char *)"esac", ESAC },
    { (char *)"for", FOR },
  #if defined (SELECT_COMMAND)
    { (char *)"select", SELECT },
  #endif
    { (char *)"while", WHILE },
    { (char *)"until", UNTIL },
    { (char *)"do", DO },
    { (char *)"done", DONE },
    { (char *)"in", IN },
    { (char *)"function", FUNCTION },
  #if defined (COMMAND_TIMING)
    { (char *)"time", TIME },
  #endif
    { (char *)"{", '{' },
    { (char *)"}", '}' },
    { (char *)"!", BANG },
  #if defined (COND_COMMAND)
    { (char *)"[[", COND_START },
    { (char *)"]]", COND_END },
  #endif
  #if defined (COPROCESS_SUPPORT)
    { (char *)"coproc", COPROC },
  #endif
    { (char *)NULL, 0}
  };
  STRING_INT_ALIST other_token_alist[31] = {
    /* Multiple-character tokens with special values */
    { (char *)"--", TIMEIGN },
    { (char *)"-p", TIMEOPT },
    { (char *)"&&", AND_AND },
    { (char *)"||", OR_OR },
    { (char *)">>", GREATER_GREATER },
    { (char *)"<<", LESS_LESS },
    { (char *)"<&", LESS_AND },
    { (char *)">&", GREATER_AND },
    { (char *)";;", SEMI_SEMI },
    { (char *)";&", SEMI_AND },
    { (char *)";;&", SEMI_SEMI_AND },
    { (char *)"<<-", LESS_LESS_MINUS },
    { (char *)"<<<", LESS_LESS_LESS },
    { (char *)"&>", AND_GREATER },
    { (char *)"&>>", AND_GREATER_GREATER },
    { (char *)"<>", LESS_GREATER },
    { (char *)">|", GREATER_BAR },
    { (char *)"|&", BAR_AND },
    { (char *)"EOF", yacc_EOF },
    /* Tokens whose value is the character itself */
    { (char *)">", '>' },
    { (char *)"<", '<' },
    { (char *)"-", '-' },
    { (char *)"{", '{' },
    { (char *)"}", '}' },
    { (char *)";", ';' },
    { (char *)"(", '(' },
    { (char *)")", ')' },
    { (char *)"|", '|' },
    { (char *)"&", '&' },
    { (char *)"newline", '\n' },
    { (char *)NULL, 0}
  };
  struct dstack dstack = {  (char *)NULL, 0, 0 };
  struct dstack temp_dstack = { (char *)NULL, 0, 0 };
  int unquoted_backslash = 0;
  char *token = (char *)NULL;
  size_t token_buffer_size;
  int esacs_needed_count;
  int expecting_in_token;
  int expecting_in_command;
  int open_brace_count;
  char matched_pair_error;
  int ignoreeof = 0;
  int eof_encountered = 0;
  int eof_encountered_limit = 10;
  WORD_LIST parse_string_error;
  const struct {
    const char *name;
    int type;
    int *int_value;
    char **char_value;
  } long_args[17] = {
    { "debug", Int, &debugging, (char **)0x0 },
  #if defined (DEBUGGER)
    { "debugger", Int, &debugging_mode, (char **)0x0 },
  #endif
  #if defined (TRANSLATABLE_STRINGS)
    { "dump-po-strings", Int, &dump_po_strings, (char **)0x0 },
    { "dump-strings", Int, &dump_translatable_strings, (char **)0x0 },
  #endif
    { "help", Int, &want_initial_help, (char **)0x0 },
    { "init-file", Charp, (int *)0x0, &bashrc_file },
    { "login", Int, &make_login_shell, (char **)0x0 },
    { "noediting", Int, &no_line_editing, (char **)0x0 },
    { "noprofile", Int, &no_profile, (char **)0x0 },
    { "norc", Int, &no_rc, (char **)0x0 },
    { "posix", Int, &posixly_correct, (char **)0x0 },
    { "pretty-print", Int, &pretty_print_mode, (char **)0x0 },
  #if defined (WORDEXP_OPTION)
    { "protected", Int, &protected_mode, (char **)0x0 },
  #endif
    { "rcfile", Charp, (int *)0x0, &bashrc_file },
  #if defined (RESTRICTED_SHELL)
    { "restricted", Int, &restricted, (char **)0x0 },
  #endif
    { "verbose", Int, &verbose_flag, (char **)0x0 },
    { "version", Int, &do_version, (char **)0x0 },
  #if defined (WORDEXP_OPTION)
    { "wordexp", Int, &wordexp_only, (char **)0x0 },
  #endif
    { (char *)0x0, Int, (int *)0x0, (char **)0x0 }
  };
  const struct {
    char *name;
    int letter;
    int *variable;
    setopt_set_func_t set_func;
    setopt_get_func_t get_func;
  } o_options[22] = {
    { (char *)"allexport",  'a', (int *)NULL, (setopt_set_func_t)0, (setopt_get_func_t)0 },
  #if defined (BRACE_EXPANSION)
    { (char *)"braceexpand",'B', (int *)NULL, (setopt_set_func_t)0, (setopt_get_func_t)0  },
  #endif
    { (char *)"errexit",	  'e', (int *)NULL, (setopt_set_func_t)0, (setopt_get_func_t)0  },
    { (char *)"errtrace",	  'E', (int *)NULL, (setopt_set_func_t)0, (setopt_get_func_t)0  },
    { (char *)"functrace",  'T', (int *)NULL, (setopt_set_func_t)0, (setopt_get_func_t)0  },
    { (char *)"hashall",    'h', (int *)NULL, (setopt_set_func_t)0, (setopt_get_func_t)0  },
    { (char *)"ignoreeof", '\0', &ignoreeof, &Bash::set_ignoreeof, (setopt_get_func_t)0 },
    { (char *)"interactive-comments", '\0', &interactive_comments, (setopt_set_func_t)0, (setopt_get_func_t)0 },
    { (char *)"keyword",    'k', (int *)NULL, (setopt_set_func_t)0, (setopt_get_func_t)0  },
    { (char *)"noclobber",  'C', (int *)NULL, (setopt_set_func_t)0, (setopt_get_func_t)0  },
    { (char *)"noexec",	  'n', (int *)NULL, (setopt_set_func_t)0, (setopt_get_func_t)0  },
    { (char *)"noglob",	  'f', (int *)NULL, (setopt_set_func_t)0, (setopt_get_func_t)0  },
    { (char *)"notify",	  'b', (int *)NULL, (setopt_set_func_t)0, (setopt_get_func_t)0  },
    { (char *)"nounset",	  'u', (int *)NULL, (setopt_set_func_t)0, (setopt_get_func_t)0  },
    { (char *)"onecmd",	  't', (int *)NULL, (setopt_set_func_t)0, (setopt_get_func_t)0 },
    { (char *)"physical",   'P', (int *)NULL, (setopt_set_func_t)0, (setopt_get_func_t)0  },
    { (char *)"pipefail",  '\0', &pipefail_opt, (setopt_set_func_t)0, (setopt_get_func_t)0  },
    { (char *)"posix",     '\0', &posixly_correct, &Bash::set_posix_mode, (setopt_get_func_t)0 },
    { (char *)"privileged", 'p', (int *)NULL, (setopt_set_func_t)0, (setopt_get_func_t)0  },
    { (char *)"verbose",	  'v', (int *)NULL, (setopt_set_func_t)0, (setopt_get_func_t)0  },
    { (char *)"xtrace",	  'x', (int *)NULL, (setopt_set_func_t)0, (setopt_get_func_t)0  },
    {(char *)NULL, 0 , (int *)NULL, (setopt_set_func_t)0, (setopt_get_func_t)0 },
  };
  const struct flags_alist shell_flags[20] = {
    /* Standard sh flags. */
    { 'a', &mark_modified_vars },
    { 'b', &asynchronous_notification },
    { 'e', &errexit_flag },
    { 'f', &disallow_filename_globbing },
    { 'h', &hashing_enabled },
    { 'i', &forced_interactive },
    { 'k', &place_keywords_in_env },
    { 'n', &read_but_dont_execute },
    { 'p', &privileged_mode },
  #if defined (RESTRICTED_SHELL)
    { 'r', &restricted },
  #endif /* RESTRICTED_SHELL */
    { 't', &just_one_command },
    { 'u', &unbound_vars_is_error },
    { 'v', &verbose_flag },
    { 'x', &echo_command_at_execute },
  
    /* New flags that control non-standard things. */
  #if 0
    { 'l', &lexical_scoping },
  #endif
  #if defined (BRACE_EXPANSION)
    { 'B', &brace_expansion },
  #endif
    { 'C', &noclobber },
    { 'E', &error_trace_mode },
    { 'P', &no_symbolic_links },
    { 'T', &function_trace_mode },
    {0, (int *)NULL}
  };
  /* function-static locals (stage 3): the shell's per-instance scratch state */
  long clktck_retval = 0;
  int tilde_times_called = 0;
  char **group_list_vector = (char **)NULL;
  int *group_array_iarray = (int *)NULL;
  char cwd_buffer[PATH_MAX] = { 0 };
  char *job_status_temp = NULL;
  int lmaxchild_limit = -1;
  char *line_read_buffer = (char *)NULL;
  size_t line_read_buffer_size = 0;
  int seedrand_seeded = 0;
  char *sh_stat_pbuf = 0;
  int special_vars_sorted = 0;
  int pipestatus_one[2] = { 0, -1 };
  char **groupset_vector = (char **)NULL;
  int bashargcv_semaphore = 0;
  char charcmp_s1[2] = { ' ', '\0' };
  char charcmp_s2[2] = { ' ', '\0' };
  wchar_t charcmp_wc_s1[2] = { L' ', L'\0' };
  wchar_t charcmp_wc_s2[2] = { L' ', L'\0' };
  long clock_clk_tck = -1;
  int maxgroups_limit = -1;
  long maxchild_limit = -1L;
  char getopt_errstr[3] = { '-', '\0', '\0' };
  int restricted_shell_saved = -1;
  char **ucm_match_list = NULL;
  size_t ucm_match_list_size = 0;
  size_t ucm_match_index = 0;
  /* member functions */
  void initialize_aliases (void);
  alias_t * find_alias (const char *name);
  char * get_alias_value (const char *name);
  void add_alias (const char *name, const char *value);
  void free_alias_data (PTR_T data);
  int remove_alias (const char *name);
  void delete_all_aliases (void);
  alias_t ** map_over_aliases (sh_alias_map_func_t function);
  void sort_aliases (alias_t **array);
  alias_t ** all_aliases (void);
  char * alias_expand_word (const char *s);
  ARRAY * array_create(void);
  void array_flush (ARRAY *a);
  void array_dispose(ARRAY *a);
  ARRAY * array_copy(ARRAY *a);
  ARRAY * array_slice(ARRAY *array, ARRAY_ELEMENT *s, ARRAY_ELEMENT *e);
  void array_walk(ARRAY *a, sh_ae_map_func_t func, void *udata);
  ARRAY_ELEMENT * array_shift(ARRAY *a, int n, int flags);
  int array_rshift (ARRAY *a, int n, char *s);
  ARRAY_ELEMENT * array_unshift_element(ARRAY *a);
  int array_shift_element(ARRAY *a, char *v);
  ARRAY * array_quote(ARRAY *array);
  ARRAY * array_quote_escapes(ARRAY *array);
  ARRAY * array_dequote(ARRAY *array);
  ARRAY * array_dequote_escapes(ARRAY *array);
  ARRAY * array_remove_quoted_nulls(ARRAY *array);
  char * array_subrange (ARRAY *a, arrayind_t start, arrayind_t nelem, int starsub, int quoted, int pflags);
  char * array_patsub (ARRAY *a, char *pat, char *rep, int mflags);
  char * array_modcase (ARRAY *a, char *pat, int modop, int mflags);
  ARRAY_ELEMENT * array_create_element(arrayind_t indx, char *value);
  void array_dispose_element(ARRAY_ELEMENT *ae);
  int array_insert(ARRAY *a, arrayind_t i, char *v);
  ARRAY_ELEMENT * array_remove(ARRAY *a, arrayind_t i);
  char * array_reference(ARRAY *a, arrayind_t i);
  WORD_LIST * array_to_word_list(ARRAY *a);
  ARRAY * array_from_word_list (WORD_LIST *list);
  WORD_LIST * array_keys_to_word_list(ARRAY *a);
  WORD_LIST * array_to_kvpair_list(ARRAY *a);
  ARRAY * array_assign_list (ARRAY *array, WORD_LIST *list);
  char ** array_to_argv (ARRAY *a, int *countp);
  ARRAY * array_from_argv(ARRAY *a, char **vec, int count);
  char * array_to_string_internal (ARRAY_ELEMENT *start, ARRAY_ELEMENT *end, char *sep, int quoted);
  char * array_to_kvpair (ARRAY *a, int quoted);
  char * array_to_assign (ARRAY *a, int quoted);
  char * array_to_string (ARRAY *a, char *sep, int quoted);
  SHELL_VAR * convert_var_to_array (SHELL_VAR *var);
  SHELL_VAR * convert_var_to_assoc (SHELL_VAR *var);
  SHELL_VAR * arrayvar_copyval (SHELL_VAR *v1, SHELL_VAR *v2);
  char * make_array_variable_value (SHELL_VAR *entry, arrayind_t ind, const char *key, const char *value, int flags);
  SHELL_VAR * bind_assoc_var_internal (SHELL_VAR *entry, HASH_TABLE *hash, char *key, const char *value, int flags);
  SHELL_VAR * bind_array_var_internal (SHELL_VAR *entry, arrayind_t ind, char *key, const char *value, int flags);
  SHELL_VAR * bind_array_variable (const char *name, arrayind_t ind, const char *value, int flags);
  SHELL_VAR * bind_array_element (SHELL_VAR *entry, arrayind_t ind, char *value, int flags);
  SHELL_VAR * bind_assoc_variable (SHELL_VAR *entry, const char *name, char *key, const char *value, int flags);
  void init_eltstate (array_eltstate_t *estatep);
  void flush_eltstate (array_eltstate_t *estatep);
  SHELL_VAR * assign_array_element (const char *name, const char *value, int flags, array_eltstate_t *estatep);
  SHELL_VAR * assign_array_element_internal (SHELL_VAR *entry, const char *name, char *vname, char *sub, int sublen, const char *value, int flags, array_eltstate_t *estatep);
  SHELL_VAR * find_or_make_array_variable (const char *name, int flags);
  SHELL_VAR * assign_array_from_string (const char *name, char *value, int flags);
  SHELL_VAR * assign_array_var_from_word_list (SHELL_VAR *var, WORD_LIST *list, int flags);
  WORD_LIST * expand_compound_array_assignment (SHELL_VAR *var, char *value, int flags);
  void assign_assoc_from_kvlist (SHELL_VAR *var, WORD_LIST *nlist, HASH_TABLE *h, int flags);
  int kvpair_assignment_p (WORD_LIST *l);
  char * expand_and_quote_kvpair_word (const char *w);
  int assign_compound_array_list (SHELL_VAR *var, WORD_LIST *nlist, int flags);
  SHELL_VAR * assign_array_var_from_string (SHELL_VAR *var, char *value, int flags);
  char * quote_assign (const char *string);
  char * quote_compound_array_word (char *w, int type);
  char * expand_and_quote_assoc_word (char *w, int type);
  void quote_compound_array_list (WORD_LIST *list, int type);
  void quote_array_assignment_chars (WORD_LIST *list);
  int unbind_array_element (SHELL_VAR *var, char *sub, int flags);
  void print_array_assignment (SHELL_VAR *var, int quoted);
  void print_assoc_assignment (SHELL_VAR *var, int quoted);
  int tokenize_array_reference (const char *name, int flags, char **subp);
  int valid_array_reference (const char *name, int flags);
  arrayind_t array_expand_index (SHELL_VAR *var, const char *s, int len, int flags);
  char * array_variable_name (const char *s, int flags, char **subp, int *lenp);
  SHELL_VAR * array_variable_part (const char *s, int flags, char **subp, int *lenp);
  char * array_value_internal (const char *s, int quoted, int flags, array_eltstate_t *estatep);
  char * array_value (const char *s, int quoted, int flags, array_eltstate_t *estatep);
  char * get_array_value (const char *s, int flags, array_eltstate_t *estatep);
  char * array_keys (const char *s, int quoted, int pflags);
  void assoc_dispose (HASH_TABLE *hash);
  void assoc_flush (HASH_TABLE *hash);
  int assoc_insert (HASH_TABLE *hash, char *key, char *value);
  PTR_T assoc_replace (HASH_TABLE *hash, char *key, char *value);
  void assoc_remove (HASH_TABLE *hash, const char *string);
  char * assoc_reference (HASH_TABLE *hash, const char *string);
  HASH_TABLE * assoc_quote (HASH_TABLE *h);
  HASH_TABLE * assoc_quote_escapes (HASH_TABLE *h);
  HASH_TABLE * assoc_dequote (HASH_TABLE *h);
  HASH_TABLE * assoc_dequote_escapes (HASH_TABLE *h);
  HASH_TABLE * assoc_remove_quoted_nulls (HASH_TABLE *h);
  char * assoc_subrange (HASH_TABLE *hash, arrayind_t start, arrayind_t nelem, int starsub, int quoted, int pflags);
  char * assoc_patsub (HASH_TABLE *h, char *pat, char *rep, int mflags);
  char * assoc_modcase (HASH_TABLE *h, char *pat, int modop, int mflags);
  char * assoc_to_kvpair (HASH_TABLE *hash, int quoted);
  char * assoc_to_assign (HASH_TABLE *hash, int quoted);
  WORD_LIST * assoc_to_word_list_internal (HASH_TABLE *h, int t);
  WORD_LIST * assoc_to_word_list (HASH_TABLE *h);
  WORD_LIST * assoc_keys_to_word_list (HASH_TABLE *h);
  WORD_LIST * assoc_to_kvpair_list (HASH_TABLE *h);
  char * assoc_to_string (HASH_TABLE *h, char *sep, int quoted);
  char ** brace_expand (char *text);
  char ** expand_amble (char *text, size_t tlen, int flags);
  char ** mkseq (intmax_t start, intmax_t end, intmax_t incr, int type, size_t width);
  int valid_seqterm (char *text, size_t tlen);
  char ** expand_seqterm (char *text, size_t tlen);
  int brace_gobbler (char *text, size_t tlen, int *indx, int *typep, int satisfy);
  char ** array_concat (char **arr1, char **arr2);
  int alias_builtin (WORD_LIST *list);
  int unalias_builtin (WORD_LIST *list);
  int print_alias (alias_t *alias, int flags);
  int internal_getopt(WORD_LIST *list, char *opts);
  void reset_internal_getopt (void);
  int break_builtin (WORD_LIST *list);
  int continue_builtin (WORD_LIST *list);
  int check_loop_level (void);
  int builtin_builtin (WORD_LIST *list);
  int caller_builtin (WORD_LIST *list);
  int setpwd (char *dirname);
  int bindpwd (int no_symlinks);
  char * resetpwd (char *caller);
  int cdxattr (char *dir, char **ndirp);
  void resetxattr (void);
  int cd_builtin (WORD_LIST *list);
  int pwd_builtin (WORD_LIST *list);
  int change_to_directory (char *newdir, int nolinks, int xattr);
  int colon_builtin (WORD_LIST *ignore);
  int false_builtin (WORD_LIST *ignore);
  int command_builtin (WORD_LIST *list);
  void builtin_error_prolog (void);
  void builtin_error (const char *format, ...);
  void builtin_warning (const char *format, ...);
  void builtin_usage (void);
  void no_args (WORD_LIST *list, int fatal);
  int no_options (WORD_LIST *list);
  void sh_needarg (const char *s);
  void sh_neednumarg (const char *s);
  void sh_notfound (const char *s);
  void sh_invalidopt (const char *s);
  void sh_invalidoptname (const char *s);
  void sh_invalidid (const char *s);
  void sh_invalidnum (const char *s);
  void sh_invalidsig (const char *s);
  void sh_badpid (const char *s);
  void sh_readonly (const char *s);
  void sh_noassign (const char *s);
  void sh_erange (const char *s, const char *desc);
  void sh_badjob (const char *s);
  void sh_invalidjob (const char *s);
  void sh_restricted (const char *s);
  void sh_notbuiltin (const char *s);
  void sh_wrerror (void);
  void sh_ttyerror (int set);
  int sh_chkwrite (int s);
  char ** make_builtin_argv (WORD_LIST *list, int *ip);
  void remember_args (WORD_LIST *list, int destructive);
  void shift_args (int times);
  int number_of_args (void);
  int dollar_vars_changed (void);
  void set_dollar_vars_unchanged (void);
  void set_dollar_vars_changed (void);
  int get_numeric_arg (WORD_LIST *list, int fatal, intmax_t *count);
  int get_exitstat (WORD_LIST *list);
  int read_octal (char *string);
  char * get_working_directory (const char *for_whom);
  void set_working_directory (const char *name);
  int get_job_by_name (const char *name, int flags);
  int get_job_spec (WORD_LIST *list);
  int display_signal_list (WORD_LIST *list, int forcecols);
  struct builtin * builtin_address_internal (const char *name, int disabled_okay);
  sh_builtin_func_t find_shell_builtin (const char *name);
  sh_builtin_func_t builtin_address (const char *name);
  sh_builtin_func_t find_special_builtin (const char *name);
  void initialize_shell_builtins (void);
  SHELL_VAR * builtin_bind_variable (char *name, char *value, int flags);
  SHELL_VAR * builtin_bind_var_to_int (char *name, intmax_t val, int flags);
  SHELL_VAR * builtin_find_indexed_array (char *array_name, int flags);
  int builtin_unbind_variable (const char *vname);
  int builtin_arrayref_flags (WORD_DESC *w, int baseflags);
  int set_expand_once (int nval, int uwp);
  int declare_builtin (WORD_LIST *list);
  int local_builtin (WORD_LIST *list);
  SHELL_VAR * declare_find_variable (const char *name, int mkglobal, int chklocal);
  char * declare_build_newname (char *name, char *subscript_start, int offset, char *value, int aflags);
  char * declare_transform_name (char *name, int flags_on, int flags_off);
  int declare_invalid_opts (int flags_on, int flags_off);
  int declare_internal (WORD_LIST *list, int local_var);
  int echo_builtin (WORD_LIST *list);
  int enable_builtin (WORD_LIST *list);
  void list_some_builtins (int filter);
  int enable_shell_command (char *name, int disable_p);
  int eval_builtin (WORD_LIST *list);
  int evalfile_internal (const char *filename, int flags);
  int maybe_execute_file (const char *fname, int force_noninteractive);
  int force_execute_file (const char *fname, int force_noninteractive);
  int source_file (const char *filename, int sflags);
  void uw_restore_lastcom (void *x);
  void uw_set_current_prompt_level (void *x);
  void uw_pop_stream (void *x);
  void uw_parser_restore_alias (void *x);
  int should_optimize_fork (COMMAND *command, int subshell);
  int should_suppress_fork (COMMAND *command);
  int can_optimize_connection (COMMAND *command);
  void optimize_connection_fork (COMMAND *command);
  void optimize_subshell_command (COMMAND *command);
  void optimize_shell_function (COMMAND *command);
  int can_optimize_cat_file (COMMAND *command);
  void parse_and_execute_cleanup (int old_running_trap);
  void parse_prologue (char *string, int flags, char *tag);
  int parse_and_execute (char *string, const char *from_file, int flags);
  int parse_string (char *string, const char *from_file, int flags, COMMAND **cmdp, char **endp);
  int open_redir_file (REDIRECT *r, char **fnp);
  int cat_file (REDIRECT *r);
  int evalstring (char *string, const char *from_file, int flags);
  char * mkdashname (char *name);
  int exec_builtin (WORD_LIST *list);
  int exit_builtin (WORD_LIST *list);
  int logout_builtin (WORD_LIST *list);
  int exit_or_logout (WORD_LIST *list);
  void bash_logout (void);
  int sh_getopt (int argc, char *const *argv, const char *optstring);
  void sh_getopt_restore_state (char **argv);
  sh_getopt_state_t * sh_getopt_alloc_istate ();
  void sh_getopt_dispose_istate (sh_getopt_state_t *gs);
  sh_getopt_state_t * sh_getopt_save_istate (void);
  void sh_getopt_restore_istate (sh_getopt_state_t *state);
  void getopts_reset (int newind);
  int getopts_unbind_variable (char *name);
  int getopts_bind_variable (char *name, char *value);
  int dogetopts (int argc, char **argv);
  int getopts_builtin (WORD_LIST *list);
  int hash_builtin (WORD_LIST *list);
  int add_hashed_command (char *w, int quiet);
  int print_hash_info (BUCKET_CONTENTS *item);
  int print_portable_hash_info (BUCKET_CONTENTS *item);
  int print_hashed_commands (int fmt);
  int list_hashed_filename_targets (WORD_LIST *list, int fmt);
  int help_builtin (WORD_LIST *list);
  void builtin_help (void);
  int open_helpfile (const char *name);
  void show_longdoc (int i);
  void show_desc (char *name, int i);
  void show_manpage (char *name, int i);
  void dispcolumn (int i, char *buf, size_t bufsize, int width, int height);
  void wdispcolumn (int i, char *buf, size_t bufsize, int width, int height);
  void show_builtin_command_help (void);
  int jobs_builtin (WORD_LIST *list);
  int execute_list_with_replacements (WORD_LIST *list);
  int disown_builtin (WORD_LIST *list);
  int kill_builtin (WORD_LIST *list);
  void kill_error (pid_t pid, int e);
  int let_builtin (WORD_LIST *list);
  int run_callback (const char *callback, unsigned int curindex, const char *curline);
  void do_chop(char *line, unsigned char delim);
  int mapfile (int fd, long line_count_goal, long origin, long nskip, long callback_quantum, char *callback, char *array_name, int delim, int flags);
  int mapfile_builtin (WORD_LIST *list);
  int decodeint (char **str, int diagnose, int overflow_return);
  int printf_builtin (WORD_LIST *list);
  void printf_erange (char *s);
  void report_erange (char *s, char *e);
  int printstr (char *fmt, char *string, size_t len, int fieldwidth, int precision);
  int printwidestr (char *fmt, wchar_t *wstring, size_t len, int fieldwidth, int precision);
  int tescape (char *estart, char *cp, int *lenp, int *sawc);
  char * bexpand (char *string, size_t len, int *sawc, size_t *lenp);
  char * vbadd (char *buf, int blen);
  int vbprintf (const char *format, ...);
  char * mklong (char *str, char *modifiers, size_t mlen);
  char * getarg (void);
  void advancearg (void);
  int getchr (void);
  char * getstr (void);
  void chk_converror (char *s, char *ep);
  int getint (int overflow_retval);
  intmax_t getintmax (void);
  uintmax_t getuintmax (void);
  double getdouble (void);
  floatmax_t getfloatmax (void);
  intmax_t asciicode (void);
  wchar_t * getwidestr (size_t *lenp);
  wint_t getwidechar (void);
  char * convwidestr (wchar_t *ws, int prec);
  char * convwidechar (wint_t wi, int prec);
  int pushd_builtin (WORD_LIST *list);
  int popd_builtin (WORD_LIST *list);
  int dirs_builtin (WORD_LIST *list);
  void pushd_error (int offset, char *arg);
  void clear_directory_stack (void);
  int cd_to_string (char *name);
  int change_to_temp (char *temp);
  void add_dirstack_element (char *dir);
  int get_dirstack_index (intmax_t ind, int sign, int *indexp);
  char * get_dirstack_from_string (char *string);
  void set_dirstack_element (intmax_t ind, int sign, char *value);
  WORD_LIST * get_directory_stack (int flags);
  sighandler sigalrm (int s);
  void reset_timeout (void);
  void uw_reset_timeout (void *ignore);
  void check_read_timeout (void);
  int read_builtin_timeout (int fd);
  int read_builtin (WORD_LIST *list);
  SHELL_VAR * bind_read_variable (char *name, char *value, int flags);
  int read_mbchar (int fd, char *string, int ind, int ch, int delim, int unbuffered);
  void ttyrestore (struct ttsave *ttp);
  void uw_ttyrestore (void *ttp);
  void read_tty_cleanup (void);
  int read_tty_modified (void);
  int return_builtin (WORD_LIST *list);
  int find_minus_o_option (char *name);
  int minus_o_option_value (char *name);
  void print_minus_o_option (char *name, int value, int pflag);
  void list_minus_o_opts (int mode, int reusable);
  char ** get_minus_o_opts (void);
  char * get_current_options (void);
  void set_current_options (const char *bitmap);
  int set_ignoreeof (int on_or_off, char *option_name);
  int set_posix_mode (int on_or_off, char *option_name);
  int set_minus_o_option (int on_or_off, char *option_name);
  void print_all_shell_variables (void);
  void set_shellopts (void);
  void parse_shellopts (char *value);
  void initialize_shell_options (int no_shellopts);
  void reset_shell_options (void);
  int set_builtin (WORD_LIST *list);
  int unset_builtin (WORD_LIST *list);
  int export_builtin (WORD_LIST *list);
  int readonly_builtin (WORD_LIST *list);
  int set_or_show_attributes (WORD_LIST *list, int attribute, int nodefs);
  int show_all_var_attributes (int v, int nodefs);
  int show_local_var_attributes (int v, int nodefs);
  int var_attribute_string (SHELL_VAR *var, int pattr, char *flags);
  int show_var_attributes (SHELL_VAR *var, int pattr, int nodefs);
  int show_name_attributes (char *name, int nodefs);
  int show_localname_attributes (char *name, int nodefs);
  int show_func_attributes (char *name, int nodefs);
  void set_var_attribute (char *name, int attribute, int undo);
  int shift_builtin (WORD_LIST *list);
  int shopt_builtin (WORD_LIST *list);
  void reset_shopt_options (void);
  int find_shopt (char *name);
  void shopt_error (char *s);
  int toggle_shopts (int mode, WORD_LIST *list, int quiet);
  void print_shopt (char *name, int val, int flags);
  int list_shopts (WORD_LIST *list, int flags);
  int list_some_shopts (int mode, int flags);
  int list_shopt_o_options (WORD_LIST *list, int flags);
  int list_some_o_options (int mode, int flags);
  int set_shopt_o_options (int mode, WORD_LIST *list, int quiet);
  int set_shellopts_after_change (char *option_name, int mode);
  int shopt_set_debug_mode (char *option_name, int mode);
  int shopt_set_expaliases (char *option_name, int mode);
  int shopt_set_extglob (char *option_name, int mode);
  int set_compatibility_level (char *option_name, int mode);
  void set_compatibility_opts (void);
  int set_restricted_shell (char *option_name, int mode);
  int set_login_shell (char *option_name, int mode);
  char ** get_shopt_options (void);
  int shopt_setopt (char *name, int mode);
  int shopt_listopt (char *name, int reusable);
  void set_bashopts (void);
  void parse_bashopts (char *value);
  void initialize_bashopts (int no_bashopts);
  int set_array_expand (char *option_name, int mode);
  void uw_maybe_pop_dollar_vars (void *ignore);
  int source_builtin (WORD_LIST *list);
  int test_builtin (WORD_LIST *list);
  int times_builtin (WORD_LIST *list);
  int trap_builtin (WORD_LIST *list);
  void showtrap (int i, int show_default);
  int display_traps (WORD_LIST *list, int flags);
  int type_builtin (WORD_LIST *list);
  int describe_command (char *command, int dflags);
  int _findlim (int opt);
  int ulimit_builtin (WORD_LIST *list);
  int ulimit_internal (int cmd, char *cmdarg, int mode, int multiple);
  int get_limit (int ind, RLIMTYPE *softlim, RLIMTYPE *hardlim);
  int set_limit (int ind, RLIMTYPE newlim, int mode);
  int getmaxvm (RLIMTYPE *softlim, RLIMTYPE *hardlim);
  int filesize (RLIMTYPE *valuep);
  int pipesize (RLIMTYPE *valuep);
  int getmaxuprc (RLIMTYPE *valuep);
  void print_all_limits (int mode);
  void printone (int limind, RLIMTYPE curlim, int pdesc);
  int umask_builtin (WORD_LIST *list);
  void print_symbolic_umask (mode_t um);
  mode_t copyuser (mode_t mask);
  mode_t copygroup (mode_t mask);
  mode_t copyother (mode_t mask);
  int parse_symbolic_mode (char *mode, mode_t initial_bits);
  int symbolic_umask (WORD_LIST *list);
  int wait_builtin (WORD_LIST *list);
  int set_waitlist (WORD_LIST *list);
  void unset_waitlist (void);
  int check_nonjobs (WORD_LIST *list, struct procstat *pstat);
  WORD_DESC * copy_word (WORD_DESC *w);
  WORD_LIST * copy_word_list (WORD_LIST *list);
  PATTERN_LIST * copy_case_clause (PATTERN_LIST *clause);
  PATTERN_LIST * copy_case_clauses (PATTERN_LIST *clauses);
  REDIRECT * copy_redirect (REDIRECT *redirect);
  REDIRECT * copy_redirects (REDIRECT *list);
  FOR_COM * copy_for_command (FOR_COM *com);
  ARITH_FOR_COM * copy_arith_for_command (ARITH_FOR_COM *com);
  GROUP_COM * copy_group_command (GROUP_COM *com);
  SUBSHELL_COM * copy_subshell_command (SUBSHELL_COM *com);
  COPROC_COM * copy_coproc_command (COPROC_COM *com);
  CASE_COM * copy_case_command (CASE_COM *com);
  WHILE_COM * copy_while_command (WHILE_COM *com);
  IF_COM * copy_if_command (IF_COM *com);
  ARITH_COM * copy_arith_command (ARITH_COM *com);
  COND_COM * copy_cond_command (COND_COM *com);
  SIMPLE_COM * copy_simple_command (SIMPLE_COM *com);
  FUNCTION_DEF * copy_function_def_contents (FUNCTION_DEF *old, FUNCTION_DEF *new_def);
  FUNCTION_DEF * copy_function_def (FUNCTION_DEF *com);
  COMMAND * copy_command (COMMAND *command);
  void dispose_command (COMMAND *command);
  void uw_dispose_command (void *command);
  void dispose_cond_node (COND_COM *cond);
  void dispose_function_def_contents (FUNCTION_DEF *c);
  void dispose_function_def (FUNCTION_DEF *c);
  void dispose_word (WORD_DESC *w);
  void dispose_word_desc (WORD_DESC *w);
  void dispose_words (WORD_LIST *list);
  void uw_dispose_words (void *list);
  void dispose_redirects (REDIRECT *list);
  void error_prolog (int print_lineno);
  char * get_name_for_error (void);
  void file_error (const char *filename);
  void programming_error (const char *format, ...);
  void report_error (const char *format, ...);
  void fatal_error (const char *format, ...);
  void internal_error (const char *format, ...);
  void internal_warning (const char *format, ...);
  void internal_inform (const char *format, ...);
  void internal_debug (const char *format, ...);
  void sys_error (const char *format, ...);
  void parser_error (int lineno, const char *format, ...);
  void command_error (const char *func, int code, int e, int flags);
  char * command_errstr (int code);
  void err_badarraysub (const char *s);
  void err_unboundvar (const char *s);
  void err_readonly (const char *s);
  void err_invalidid (const char *s);
  int reader_loop (void);
  int pretty_print_loop (void);
  sighandler alrm_catcher(int i);
  int parse_command (void);
  int read_command (void);
  struct fd_bitmap * new_fd_bitmap (int size);
  void dispose_fd_bitmap (struct fd_bitmap *fdbp);
  void uw_dispose_fd_bitmap (void *fdbp);
  void close_fd_bitmap (struct fd_bitmap *fdbp);
  void uw_close_fd_bitmap (void *fdbp);
  void uw_close (void *fd);
  void uw_restore_lineno (void *line);
  int executing_line_number (void);
  int execute_command (COMMAND *command);
  int shell_control_structure (enum command_type type);
  void cleanup_redirects (REDIRECT *list);
  void uw_cleanup_redirects (void *list);
  void uw_dispose_redirects (void *list);
  void undo_partial_redirects (void);
  void dispose_exec_redirects (void);
  void dispose_partial_redirects (void);
  void uw_restore_signal_mask (void *set);
  void async_redirect_stdin (void);
  int execute_command_internal (COMMAND *command, int asynchronous, int pipe_in, int pipe_out, struct fd_bitmap *fds_to_close);
  int mkfmt (char *buf, int prec, int lng, time_t sec, long sec_fraction);
  void print_formatted_time (FILE *fp, char *format, time_t rs, long rsf, time_t us, long usf, time_t ss, long ssf, int cpu);
  int time_command (COMMAND *command, int asynchronous, int pipe_in, int pipe_out, struct fd_bitmap *fds_to_close);
  int execute_in_subshell (COMMAND *command, int asynchronous, int pipe_in, int pipe_out, struct fd_bitmap *fds_to_close);
  struct cpelement * cpe_alloc (Coproc *cp);
  void cpe_dispose (struct cpelement *cpe);
  struct cpelement * cpl_add (Coproc *cp);
  struct cpelement * cpl_delete (pid_t pid);
  void cpl_reap (void);
  void cpl_flush (void);
  void cpl_closeall (void);
  void cpl_fdchk (int fd);
  struct cpelement * cpl_search (pid_t pid);
  struct cpelement * cpl_searchbyname (const char *name);
  pid_t cpl_firstactive (void);
  struct coproc * getcoprocbypid (pid_t pid);
  struct coproc * getcoprocbyname (const char *name);
  void coproc_init (struct coproc *cp);
  struct coproc * coproc_alloc (char *name, pid_t pid);
  void coproc_free (struct coproc *cp);
  void coproc_dispose (struct coproc *cp);
  void coproc_flush (void);
  void coproc_close (struct coproc *cp);
  void coproc_closeall (void);
  void coproc_reap (void);
  void coproc_rclose (struct coproc *cp, int fd);
  void coproc_wclose (struct coproc *cp, int fd);
  void coproc_checkfd (struct coproc *cp, int fd);
  void coproc_fdchk (int fd);
  void coproc_fdclose (struct coproc *cp, int fd);
  void coproc_fdsave (struct coproc *cp);
  void coproc_fdrestore (struct coproc *cp);
  int coproc_getstate (WAIT status);
  void coproc_setstatus (struct coproc *cp, WAIT status);
  void coproc_pidchk (pid_t pid, WAIT status);
  pid_t coproc_active (void);
  void coproc_setvars (struct coproc *cp);
  void coproc_unsetvars (struct coproc *cp);
  int execute_coproc (COMMAND *command, int pipe_in, int pipe_out, struct fd_bitmap *fds_to_close);
  void restore_stdin (int s);
  void uw_restore_stdin (void *s);
  void uw_merge_temporary_env (void *ignore);
  void uw_lastpipe_cleanup (void *s);
  int execute_pipeline (COMMAND *command, int asynchronous, int pipe_in, int pipe_out, struct fd_bitmap *fds_to_close);
  int execute_connection (COMMAND *command, int asynchronous, int pipe_in, int pipe_out, struct fd_bitmap *fds_to_close);
  int execute_for_command (FOR_COM *for_command);
  intmax_t eval_arith_for_expr (WORD_LIST *l, int *okp);
  int execute_arith_for_command (ARITH_FOR_COM *arith_for_command);
  int displen (const char *s);
  int print_index_and_element (int len, int ind, WORD_LIST *list);
  void indent (int from, int to);
  void print_select_list (WORD_LIST *list, int list_len, int max_elem_len, int indices_len);
  char * select_query (WORD_LIST *list, int list_len, char *prompt, int print_menu);
  int execute_select_command (SELECT_COM *select_command);
  int execute_case_command (CASE_COM *case_command);
  int execute_while_command (WHILE_COM *while_command);
  int execute_until_command (WHILE_COM *while_command);
  int execute_while_or_until (WHILE_COM *while_command, int type);
  int execute_if_command (IF_COM *if_command);
  int execute_arith_command (ARITH_COM *arith_command);
  int execute_cond_node (COND_COM *cond);
  int execute_cond_command (COND_COM *cond_command);
  char * save_lastarg (void);
  void bind_lastarg (char *arg);
  int execute_null_command (REDIRECT *redirects, int pipe_in, int pipe_out, int async);
  void fix_assignment_words (WORD_LIST *words);
  void fix_arrayref_words (WORD_LIST *words);
  WORD_LIST * check_command_builtin (WORD_LIST *words, int *typep);
  int is_dirname (char *pathname);
  int execute_simple_command (SIMPLE_COM *simple_command, int pipe_in, int pipe_out, int async, struct fd_bitmap *fds_to_close);
  int builtin_status (int result);
  int execute_builtin (sh_builtin_func_t builtin, WORD_LIST *words, int flags, int subshell);
  void uw_maybe_restore_getopt_state (void *arg);
  void restore_funcarray_state (struct func_array_state *fa);
  void uw_restore_funcarray_state (void *fa);
  void function_misc_cleanup (void);
  void uw_function_misc_cleanup (void *ignore);
  int execute_function (SHELL_VAR *var, WORD_LIST *words, int flags, struct fd_bitmap *fds_to_close, int async, int subshell);
  int execute_shell_function (SHELL_VAR *var, WORD_LIST *words);
  void execute_subshell_builtin_or_function (WORD_LIST *words, REDIRECT *redirects, sh_builtin_func_t builtin, SHELL_VAR *var, int pipe_in, int pipe_out, int async, struct fd_bitmap *fds_to_close, int flags);
  int execute_builtin_or_function (WORD_LIST *words, sh_builtin_func_t builtin, SHELL_VAR *var, REDIRECT *redirects, struct fd_bitmap *fds_to_close, int flags);
  void setup_async_signals (void);
  int execute_disk_command (WORD_LIST *words, REDIRECT *redirects, char *command_line, int pipe_in, int pipe_out, int async, struct fd_bitmap *fds_to_close, int cmdflags);
  int spawn_external_command (char *command, WORD_LIST *words, REDIRECT *redirects, char *command_line, struct fd_bitmap *fds_to_close, int cmdflags);
  void uw_dispose_strvec (void *array);
  int shell_script_file (char *command);
  int shell_exec_error (char *command, int i);
  char * getinterp (char *sample, int sample_len, int *endp);
  void initialize_subshell (void);
  int shell_execve (char *command, char **args, char **env);
  int execute_intern_function (WORD_DESC *name, FUNCTION_DEF *funcdef);
  void close_pipes (int in, int out);
  void dup_error (int oldd, int newd);
  void do_piping (int pipe_in, int pipe_out);
  void pushexp (void);
  void popexp (void);
  void expr_unwind (void);
  void expr_bind_variable (const char *lhs, const char *rhs);
  int expr_skipsubscript (char *vp, char *cp);
  void expr_bind_array_element (const char *tok, arrayind_t ind, const char *rhs);
  intmax_t evalexp (const char *expr, int flags, int *validp);
  intmax_t subexpr (const char *expr);
  intmax_t expcomma (void);
  intmax_t expassign (void);
  intmax_t expcond (void);
  intmax_t explor (void);
  intmax_t expland (void);
  intmax_t expbor (void);
  intmax_t expbxor (void);
  intmax_t expband (void);
  intmax_t expeq (void);
  intmax_t expcompare (void);
  intmax_t expshift (void);
  intmax_t expaddsub (void);
  intmax_t expmuldiv (void);
  intmax_t ipow (intmax_t base, intmax_t exp);
  intmax_t exppower (void);
  intmax_t expunary (void);
  intmax_t exp0 (void);
  void init_lvalue (struct lvalue *lv);
  struct lvalue * alloc_lvalue (void);
  void free_lvalue (struct lvalue *lv);
  intmax_t expr_streval (char *tok, int e, struct lvalue *lvalue);
  int is_multiop (int c);
  int is_arithop (int c);
  void readtok (void);
  void evalerror (const char *msg);
  intmax_t strlong (char *num);
  void setup_exec_ignore (const char *varname);
  int exec_name_should_ignore (const char *name);
  int file_status (const char *name);
  int executable_file (const char *file);
  int is_directory (const char *file);
  int executable_or_directory (const char *file);
  char * find_user_command (const char *name);
  char * find_path_file (const char *name);
  char * path_value (const char *pathvar, int use_tempenv);
  char * _find_user_command_internal (const char *name, int flags);
  char * find_user_command_internal (const char *name, int flags);
  char * get_next_path_element (char *path_list, int *path_index_pointer);
  char * search_for_command (const char *pathname, int flags);
  char * user_command_matches (const char *name, int flags, int state);
  char * find_absolute_program (const char *name, int flags);
  char * find_in_path_element (const char *name, char *path, int flags, size_t name_len, struct stat *dotinfop, int *rflagsp);
  char * find_user_command_in_path (const char *name, char *path_list, int flags, int *rflagsp);
  char * find_in_path (const char *name, char *path_list, int flags);
  int * find_flag (int name);
  int change_flag (int flag, int on_or_off);
  char * which_set_flags (void);
  char * get_current_flags (void);
  void set_current_flags (const char *bitmap);
  void reset_shell_flags (void);
  void initialize_flags (void);
  void posix_initialize (int on);
  size_t num_posix_options (void);
  char * get_posix_options (char *bitmap);
  void save_posix_options (void);
  void set_posix_options (const char *bitmap);
  RLIMTYPE string_to_rlimtype (const char *string, char **ep);
  void print_rlimtype (RLIMTYPE n, int addnl);
  int all_digits (const char *string);
  int valid_number (const char *string, intmax_t *result);
  int valid_identifier (const char *name);
  int valid_nameref_value (const char *name, int flags);
  int check_selfref (const char *name, char *value, int flags);
  int check_identifier (WORD_DESC *word, int check_word);
  int importable_function_name (const char *string, size_t len);
  int exportable_function_name (const char *string);
  int valid_alias_name (const char *string, int flags);
  int valid_function_name (const char *name, int flags);
  int valid_function_word (WORD_DESC *word, int flags);
  int assignment (const char *string, int flags);
  int line_isblank (const char *line);
  int sh_unset_nodelay_mode (int fd);
  int sh_setnodelay (int fd);
  int sh_setclexec (int fd);
  int sh_validfd (int fd);
  int fd_ispipe (int fd);
  void check_dev_tty (void);
  int same_file (const char *path1, const char *path2, struct stat *stp1, struct stat *stp2);
  int move_to_high_fd (int fd, int check_new, int maxfd);
  int check_binary_file (const char *sample, int sample_len);
  int sh_openpipe (int *pv);
  int sh_closepipe (int *pv);
  int file_exists (const char *fn);
  int file_isdir (const char *fn);
  int file_iswdir (const char *fn);
  int path_dot_or_dotdot (const char *string);
  int absolute_pathname (const char *string);
  int absolute_program (const char *string);
  char * make_absolute (const char *string, const char *dot_path);
  char * base_pathname (char *string);
  char * full_pathname (char *file);
  char * polite_directory_format (char *name);
  char * printable_filename (char *fn, int flags);
  char * extract_colon_unit (char *string, int *p_index);
  char * bash_special_tilde_expansions (char *text);
  void tilde_initialize (void);
  int unquoted_tilde_word (const char *s);
  char * bash_tilde_find_word (const char *s, int flags, size_t *lenp);
  char * bash_tilde_expand (const char *s, int assign_p);
  void initialize_group_array (void);
  int sh_group_member (gid_t gid);
  char ** get_group_list (int *ngp);
  int * get_group_array (int *ngp);
  char * conf_standard_path (void);
  int default_columns (void);
  void phash_create (void);
  void phash_freedata (PTR_T data);
  void phash_flush (void);
  int phash_remove (const char *filename);
  void phash_insert (char *filename, char *full_path, int check_dot, int found);
  char * phash_search (const char *filename);
  HASH_TABLE * hash_create (int buckets);
  int hash_size (HASH_TABLE *table);
  BUCKET_CONTENTS * copy_bucket_array (BUCKET_CONTENTS *ba, sh_copy_func_t cpdata);
  void hash_rehash (HASH_TABLE *table, int nsize);
  void hash_grow (HASH_TABLE *table);
  void hash_shrink (HASH_TABLE *table);
  HASH_TABLE * hash_copy (HASH_TABLE *table, sh_copy_func_t cpdata);
  unsigned int hash_string (const char *s);
  int hash_bucket (const char *string, HASH_TABLE *table);
  BUCKET_CONTENTS * hash_search (const char *string, HASH_TABLE *table, int flags);
  BUCKET_CONTENTS * hash_remove (const char *string, HASH_TABLE *table, int flags);
  BUCKET_CONTENTS * hash_insert (char *string, HASH_TABLE *table, int flags);
  void hash_flush (HASH_TABLE *table, sh_free_func_t free_data);
  void hash_dispose (HASH_TABLE *table);
  void hash_walk (HASH_TABLE *table, hash_wfunc func);
  int getc_with_restart (FILE *stream);
  int ungetc_with_restart (int c, FILE *stream);
  void allocate_buffers (int n);
  BUFFERED_STREAM * make_buffered_stream (int fd, char *buffer, size_t bufsize);
  BUFFERED_STREAM * copy_buffered_stream (BUFFERED_STREAM *bp);
  int set_bash_input_fd (int fd);
  int fd_is_bash_input (int fd);
  int save_bash_input (int fd, int new_fd);
  int check_bash_input (int fd);
  int duplicate_buffered_stream (int fd1, int fd2);
  BUFFERED_STREAM * fd_to_buffered_stream (int fd);
  BUFFERED_STREAM * open_buffered_stream (char *file);
  void free_buffered_stream (BUFFERED_STREAM *bp);
  int close_buffered_stream (BUFFERED_STREAM *bp);
  int close_buffered_fd (int fd);
  BUFFERED_STREAM * set_buffered_stream (int fd, BUFFERED_STREAM *bp);
  BUFFERED_STREAM * get_buffered_stream (int fd);
  int fd_berror (int fd);
  int b_fill_buffer (BUFFERED_STREAM *bp);
  int bufstream_ungetc(int c, BUFFERED_STREAM *bp);
  int sync_buffered_stream (int bfd);
  int buffered_getchar (void);
  int buffered_ungetchar (int c);
  void with_input_from_buffered_stream (int bfd, char *name);
  void init_job_stats (void);
  char * current_working_directory (void);
  char * job_working_directory (void);
  void making_children (void);
  void stop_making_children (void);
  void cleanup_the_pipeline (void);
  void discard_last_procsub_child (void);
  struct pipeline_saver * alloc_pipeline_saver (void);
  void save_pipeline (int clear);
  PROCESS * restore_pipeline (int discard);
  void start_pipeline (void);
  int stop_pipeline (int async, COMMAND *deferred);
  void bgp_resize (void);
  ps_index_t bgp_getindex (void);
  ps_index_t * pshash_getbucket (pid_t pid);
  struct pidstat * bgp_add (pid_t pid, int status);
  void pshash_delindex (ps_index_t psi);
  int bgp_delete (pid_t pid);
  void bgp_clear (void);
  int bgp_search (pid_t pid);
  struct pidstat * bgp_findone (void);
  void save_proc_status (pid_t pid, int status);
  int retrieve_proc_status (pid_t pid, int block);
  void delete_proc_status (pid_t pid, int block);
  void procsub_free (PROCESS *p);
  PROCESS * procsub_add (PROCESS *p);
  PROCESS * procsub_search (pid_t pid, int block);
  PROCESS * procsub_delete (pid_t pid, int block);
  int procsub_waitpid (pid_t pid);
  void procsub_waitall (void);
  void procsub_clear (void);
  void procsub_prune (void);
  void procsub_reap (void);
  void procsub_setflag (pid_t pid, int flag, int block);
  void procsub_unsetflag (pid_t pid, int flag, int block);
  void reset_job_indices (void);
  void cleanup_dead_jobs (void);
  int processes_in_job (int job);
  void delete_old_job (pid_t pid);
  void realloc_jobs_list (void);
  int compact_jobs_list (int flags);
  void delete_job (int job_index, int dflags);
  void nohup_job (int job_index);
  PROCESS * alloc_process (char *name, pid_t pid);
  void dispose_process (PROCESS *t);
  int discard_pipeline (PROCESS *chain);
  PROCESS * add_process (char *name, pid_t pid);
  void append_process (char *name, pid_t pid, int status, int jid);
  int map_over_jobs (sh_job_map_func_t func, int arg1, int arg2);
  void terminate_current_pipeline (void);
  void hangup_all_jobs (void);
  void kill_current_pipeline (void);
  PROCESS * find_pid_in_pipeline (pid_t pid, PROCESS *pipeline, int alive_only);
  PROCESS * find_pipeline (pid_t pid, int alive_only, int *jobp);
  PROCESS * find_process (pid_t pid, int alive_only, int *jobp);
  int find_job (pid_t pid, int alive_only, PROCESS **procp);
  int get_job_by_pid (pid_t pid, int block, PROCESS **procp);
  void describe_pid (pid_t pid);
  char * j_strsignal (int s);
  char * printable_job_status (int j, PROCESS *p, int format);
  void print_pipeline (PROCESS *p, int job_index, int format, FILE *stream);
  int should_notify (int job);
  void pretty_print_job (int job_index, int format, FILE *stream);
  int print_job (JOB *job, int format, int state, int job_index);
  void list_one_job (JOB *job, int format, int ignore, int job_index);
  void list_stopped_jobs (int format);
  void list_running_jobs (int format);
  void list_all_jobs (int format);
  pid_t make_child (char *command, int flags);
  PROCESS * find_last_proc (int job, int block);
  pid_t find_last_pid (int job, int block);
  int wait_for_single_pid (pid_t pid, int flags);
  int wait_for_background_pids (struct procstat *ps);
  void wait_sigint_cleanup (void);
  void restore_sigint_handler (void);
  sighandler wait_sigint_handler (int sig);
  int process_exit_signal (WAIT status);
  int process_exit_status (WAIT status);
  WAIT job_signal_status (int job);
  WAIT raw_job_exit_status (int job);
  int job_exit_status (int job);
  int job_exit_signal (int job);
  int job_killed_by_signal (int job);
  int wait_for (pid_t pid, int flags);
  int wait_for_job (int job, int flags, struct procstat *ps);
  int wait_for_any_job (int flags, struct procstat *ps);
  void notify_and_cleanup (int job);
  void reap_dead_jobs (void);
  int most_recent_job_in_state (int job, JOB_STATE state);
  int job_last_stopped (int job);
  int job_last_running (int job);
  void set_current_job (int job);
  void reset_current (void);
  void set_job_running (int job);
  int kill_pid (pid_t pid, int sig, int group);
  sighandler sigchld_handler (int sig);
  int waitchld (pid_t wpid, int block);
  int set_job_status_and_cleanup (int job);
  void setjstatus (int j);
  void run_sigchld_trap (int nchild);
  void notify_of_job_status (int wanted);
  void maybe_print_job_notifications (int job);
  void initialize_jobs (void);
  void delete_all_jobs (int running_only);
  void nohup_all_jobs (int running_only);
  int count_all_jobs (void);
  void mark_all_jobs_as_dead (void);
  void mark_dead_jobs_as_notified (int force);
  int freeze_jobs_list (int n);
  int unfreeze_jobs_list (void);
  void set_jobs_list_frozen (int s);
  int jobs_list_frozen_status (void);
  void without_job_control (void);
  void set_maxchild (int nchild);
  void set_sigchld_handler (void);
  void udequote_pathname (unsigned char *p);
  int glob_pattern_p (const char *pattern);
  int extglob_skipname (char *pat, char *dname, int flags);
  int skipname (char *pat, char *dname, int flags);
  int wskipname (wchar_t *pat, wchar_t *dname, int flags);
  int wextglob_skipname (wchar_t *pat, wchar_t *dname, int flags);
  int mbskipname (char *pat, char *dname, int flags);
  void udequote_pathname (char *pathname);
  void wcdequote_pathname (wchar_t *wpathname);
  void wdequote_pathname (char *pathname);
  void dequote_pathname (char *pathname);
  int glob_testdir (char *dir, int flags);
  struct globval * finddirs (char *pat, char *sdir, int flags, struct globval **ep, int *np);
  char ** glob_vector (char *pat, char *dir, int flags);
  char ** glob_dir_to_array (char *dir, char **array, int flags);
  char ** glob_filename (char *pathname, int flags);
  char * glob_dirscan (char *pat, int dirsep);
  int _fnmatch_fallback (int s, int p);
  int charcmp (int c1, int c2, int forcecoll);
  int rangecmp (int c1, int c2, int forcecoll);
  int collseqcmp (int c, int equiv);
  int collsym (unsigned char *s, int len);
  enum char_class is_valid_cclass (const char *name);
  int cclass_test (int c, enum char_class char_class);
  int is_cclass (int c, const char *name);
  char *glob_patscan (char *a, char *b, int c, int d);
  int _fnmatch_fallback_wc (wchar_t c1, wchar_t c2);
  int charcmp_wc (wint_t c1, wint_t c2, int forcecoll);
  int rangecmp_wc (wint_t c1, wint_t c2, int forcecoll);
  int collseqcmp_wc (wint_t c, wint_t equiv);
  wint_t collwcsym (wchar_t *s, int len);
  int is_wcclass (wint_t wc, wchar_t *name);
  int posix_cclass_only (char *pattern);
  int xstrmatch (char *pattern, char *string, int flags);
  int strmatch (char *pattern, char *string, int flags);
  int wcsmatch (wchar_t *wpattern, wchar_t *wstring, int flags);
  size_t xmbsrtowcs (wchar_t *dest, const char **src, size_t len, mbstate_t *pstate);
  size_t xdupmbstowcs2 (wchar_t **destp, const char *src);
  size_t xdupmbstowcs (wchar_t **destp, char ***indicesp, const char *src);
  size_t xwcsrtombs (char *dest, const wchar_t **srcp, size_t len, mbstate_t *ps);
  int anonopen (const char *name, int flags, char **fn);
  int anonclose (int fd, const char *name);
  int anonunlink (const char *fn);
  wchar_t cval (char *s, int i, int l);
  char * sh_modcase (const char *string, char *pat, int flags);
  long get_clk_tck (void);
  void clock_t_to_secs (clock_t t, time_t *sp, long *sfp);
  void print_clock_t (FILE *fp, clock_t t);
  int path_is_devfd (const char *path);
  int sh_stat (const char *path, struct stat *finfo);
  int sh_stataccess (const char *path, int mode);
  int sh_euidaccess (const char *path, int mode);
  int sh_eaccess (const char *path, int mode);
  char * fmtulong (UNSIGNED_LONG ui, int base, char *buf, size_t len, int flags);
  char * curencoding (void);
  void init_tofs (void);
  void init_fromfs (void);
  char * fnx_tofs (char *string, size_t len);
  char * fnx_fromfs (char *string, size_t len);
  int fpurge (FILE *fp);
  char * getenv (const char *name);
  char * _getenv (const char *name);
  int putenv (char *str);
  int setenv (const char *name, const char *value, int rewrite);
  int unsetenv (const char *name);
  int input_avail (int fd);
  int nchars_avail (int fd, int nchars);
  char * inttostr (intmax_t i, char *buf, size_t len);
  char * itos (intmax_t i);
  char * mitos (intmax_t i);
  char * uinttostr (uintmax_t i, char *buf, size_t len);
  char * uitos (uintmax_t i);
  char * sh_makepath (const char *path, const char *dir, int flags);
  int mbscasecmp (const char *mbs1, const char *mbs2);
  char * mbschr (const char *s, int c);
  int mbscmp (const char *mbs1, const char *mbs2);
  int mbsncmp (const char *mbs1, const char *mbs2, size_t n);
  int isnetconn (int fd);
  int _netopen6 (const char *host, const char *serv, int typ);
  int _netopen(const char *host, const char *serv, int typ);
  int netopen (char *path);
  int getmaxgroups (void);
  long getmaxchild (void);
  int _path_isdir (char *path);
  char * sh_canonpath (char *path, int flags);
  ssize_t _path_readlink (char *path, char *buf, size_t bufsiz);
  char * sh_physpath (char *path, int flags);
  char * sh_realpath (const char *pathname, char *resolved);
  u_bits32_t intrand32 (u_bits32_t last);
  u_bits32_t genseed (void);
  int brand (void);
  void sbrand (unsigned long seed);
  void seedrand (void);
  u_bits32_t brand32 (void);
  void sbrand32 (u_bits32_t seed);
  void seedrand32 (void);
  void perturb_rand32 (void);
  void urandom_close (void);
  u_bits32_t get_urandom32 (void);
  int sh_setlinebuf (FILE *stream);
  char * strregerror (int err, const regex_t *regex_p);
  int sh_regmatch (const char *string, const char *pattern, int flags, char **errbuf);
  size_t mbstrlen (const char *s);
  char * mbsmbchar (const char *s);
  int sh_mbsnlen(const char *src, size_t srclen, int maxlen);
  char * sh_single_quote (const char *string);
  char * sh_double_quote (const char *string);
  char * sh_mkdoublequoted (const char *s, size_t slen, int flags);
  char * sh_un_double_quote (char *string);
  char * sh_backslash_quote (char *string, const char *table, int flags);
  char * sh_backslash_quote_for_double_quotes (char *string, int flags);
  char * sh_quote_reusable (char *s, int flags);
  int sh_contains_shell_metas (const char *string);
  int sh_contains_quotes (const char *string);
  int ttgetattr(int fd, TTYSTRUCT *ttp);
  int ttsetattr(int fd, TTYSTRUCT *ttp);
  void ttsave(void);
  void ttrestore(void);
  TTYSTRUCT * ttattr (int fd);
  int tt_setonechar(TTYSTRUCT *ttp);
  int ttfd_onechar (int fd, TTYSTRUCT *ttp);
  int ttonechar (void);
  int tt_setnoecho(TTYSTRUCT *ttp);
  int ttfd_noecho (int fd, TTYSTRUCT *ttp);
  int ttnoecho (void);
  int tt_seteightbit (TTYSTRUCT *ttp);
  int ttfd_eightbit (int fd, TTYSTRUCT *ttp);
  int tteightbit (void);
  int tt_setnocanon (TTYSTRUCT *ttp);
  int ttfd_nocanon (int fd, TTYSTRUCT *ttp);
  int ttnocanon (void);
  int tt_setcbreak(TTYSTRUCT *ttp);
  int ttfd_cbreak (int fd, TTYSTRUCT *ttp);
  int ttcbreak (void);
  int spname(char *oldname, char *newname);
  int mindist(const char *dir, char *guess, char *best);
  int spdist(char *cur, char *newp);
  char * dirspell (char *dirname);
  STRINGLIST * strlist_create (size_t n);
  STRINGLIST * strlist_resize (STRINGLIST *sl, size_t n);
  void strlist_flush (STRINGLIST *sl);
  void strlist_dispose (STRINGLIST *sl);
  int strlist_remove (STRINGLIST *sl, const char *s);
  STRINGLIST * strlist_copy (STRINGLIST *sl);
  STRINGLIST * strlist_merge (STRINGLIST *m1, STRINGLIST *m2);
  STRINGLIST * strlist_append (STRINGLIST *m1, STRINGLIST *m2);
  STRINGLIST * strlist_prefix_suffix (STRINGLIST *sl, const char *prefix, const char *suffix);
  void strlist_print (STRINGLIST *sl, const char *prefix);
  void strlist_walk (STRINGLIST *sl, sh_strlist_map_func_t func);
  void strlist_sort (STRINGLIST *sl);
  STRINGLIST * strlist_from_word_list (WORD_LIST *list, int alloc, int starting_index, int *ip);
  WORD_LIST * strlist_to_word_list (STRINGLIST *sl, int alloc, int starting_index);
  char ** strvec_create (size_t n);
  char ** strvec_mcreate (size_t n);
  char ** strvec_resize (char **array, size_t nsize);
  char ** strvec_mresize (char **array, size_t nsize);
  size_t strvec_len (char * const *array);
  void strvec_flush (char **array);
  void strvec_dispose (char **array);
  int strvec_remove (char **array, const char *name);
  ptrdiff_t strvec_search (char **array, const char *name);
  char ** strvec_copy (char * const *array);
  void strvec_sort (char **array, int posix);
  char ** strvec_from_word_list (WORD_LIST *list, int alloc, int starting_index, int *ip);
  WORD_LIST * strvec_to_word_list (char **array, int alloc, int starting_index);
  ssize_t strscpy (char *d, const char *s, size_t len);
  char * ansicstr (const char *string, size_t len, int flags, int *sawc, size_t *rlen);
  char * ansic_quote (const char *str, int flags, int *rlen);
  int ansic_wshouldquote (const char *string);
  int ansic_shouldquote (const char *string);
  char * ansiexpand (const char *string, int start, int end, size_t *lenp);
  int sh_charvis (const char *s, size_t *sindp, size_t slen, char *ret, size_t *rindp);
  char * sh_strvis (const char *string);
  void shtimer_zero (sh_timer *t);
  sh_timer * shtimer_alloc (void);
  void shtimer_flush (sh_timer *t);
  void shtimer_dispose (sh_timer *t);
  void shtimer_set (sh_timer *t, time_t sec, long usec);
  void shtimer_unset (sh_timer *t);
  void shtimer_cleanup (sh_timer *t);
  void shtimer_clear (sh_timer *t);
  int shtimer_chktimeout (sh_timer *t);
  int shtimer_select (sh_timer *t);
  int shtimer_alrm (sh_timer *t);
  struct timeval * difftimeval (struct timeval *d, struct timeval *t1, struct timeval *t2);
  struct timeval * addtimeval (struct timeval *d, struct timeval *t1, struct timeval *t2);
  struct timeval * multimeval (struct timeval *d, int m);
  struct timeval * divtimeval (struct timeval *d, int m);
  int timeval_to_cpu (struct timeval *rt, struct timeval *ut, struct timeval *st);
  void timeval_to_secs (struct timeval *tvp, time_t *sp, long *sfp, int maxval);
  void print_timeval (FILE *fp, struct timeval *tvp);
  char * get_sys_tmpdir (void);
  char * get_tmpdir (int flags);
  void sh_seedrand (void);
  int tmpunlink (const char *fn);
  char * sh_mktmpname (const char *nameroot, int flags);
  int sh_mktmpfd (const char *nameroot, int flags, char **namep);
  FILE * sh_mktmpfp (const char *nameroot, int flags, char **namep);
  char * sh_mktmpdir (const char *nameroot, int flags);
  int uconvert(const char *s, long *ip, long *up, char **ep);
  int nsleep (unsigned int sec, unsigned int usec);
  int ssleep (unsigned int sec, unsigned int usec);
  int fsleep(unsigned int sec, unsigned int usec);
  char * stub_charset (void);
  void u32reset (void);
  int u32tochar (unsigned long x, char *s);
  int u32tocesc (u_bits32_t wc, char *s);
  int u32toutf8 (u_bits32_t wc, char *s);
  int u32toutf16 (u_bits32_t c, wchar_t *s);
  int u32cconv (unsigned long c, char *s);
  char * utf8_mbschr (const char *s, int c);
  int utf8_mbscmp (const char *s1, const char *s2);
  char * utf8_mbsmbchar (const char *str);
  int utf8_mbsnlen(const char *src, size_t srclen, int maxlen);
  int utf8_mblen (const char *s, size_t n);
  size_t utf8_mbstrlen (const char *s);
  int wcsnwidth(const wchar_t *pwcs, size_t n, size_t max);
  int zcatfd (int fd, int ofd, const char *fn);
  ssize_t zgetline (int fd, char **lineptr, size_t *n, int delim, int unbuffered_read);
  ssize_t zmapfd (int fd, char **ostr, const char *fn);
  int zbufpop(unsigned char *cp);
  int zbufpush(int c);
  int zungetc (int c);
  ssize_t zread (int fd, char *buf, size_t len);
  ssize_t zreadretry (int fd, char *buf, size_t len);
  ssize_t zreadintr (int fd, char *buf, size_t len);
  ssize_t zreadc (int fd, char *cp);
  ssize_t zreadcintr (int fd, char *cp);
  ssize_t zreadn (int fd, char *cp, size_t len);
  void zreset (void);
  void zsyncfd (int fd);
  int zwrite (int fd, char *buf, size_t nb);
  int tilde_find_prefix (const char *string, int *len);
  int tilde_find_suffix (const char *string);
  char * tilde_expand (const char *string);
  char * isolate_tilde_prefix (const char *fname, int *lenp);
  char * glue_prefix_and_suffix (char *prefix, const char *suffix, int suffind);
  char * tilde_expand_word (const char *filename);
  GENERIC_LIST * list_reverse (GENERIC_LIST *list);
  int list_length (GENERIC_LIST *list);
  GENERIC_LIST * list_append (GENERIC_LIST *head, GENERIC_LIST *tail);
  void set_default_locale (void);
  void set_default_locale_vars (void);
  int set_locale_var (const char *var, const char *value);
  int set_lang (const char *var, const char *value);
  void set_default_lang (void);
  char * get_locale_var (const char *var);
  int reset_locale_vars (void);
  char * localetrans (const char *string, int len, size_t *lenp);
  char * mk_msgstr (char *string, int *foundnlp);
  char * locale_expand (const char *string, int start, int end, int lineno, size_t *lenp);
  void locale_setblanks (void);
  int locale_isutf8 (char *lspec);
  int locale_decpoint (void);
  void cmd_init (void);
  WORD_DESC * alloc_word_desc (void);
  WORD_DESC * make_bare_word (const char *string);
  WORD_DESC * make_word_flags (WORD_DESC *w, const char *string);
  WORD_DESC * make_word (const char *string);
  WORD_DESC * make_word_from_token (int token);
  WORD_LIST * make_word_list (WORD_DESC *word, WORD_LIST *wlink);
  COMMAND * make_command (enum command_type type, SIMPLE_COM *pointer);
  COMMAND * command_connect (COMMAND *com1, COMMAND *com2, int connector);
  COMMAND * make_for_or_select (enum command_type type, WORD_DESC *name, WORD_LIST *map_list, COMMAND *action, int lineno);
  COMMAND * make_for_command (WORD_DESC *name, WORD_LIST *map_list, COMMAND *action, int lineno);
  COMMAND * make_select_command (WORD_DESC *name, WORD_LIST *map_list, COMMAND *action, int lineno);
  WORD_LIST * make_arith_for_expr (char *s);
  COMMAND * make_arith_for_command (WORD_LIST *exprs, COMMAND *action, int lineno);
  COMMAND * make_group_command (COMMAND *command);
  COMMAND * make_case_command (WORD_DESC *word, PATTERN_LIST *clauses, int lineno);
  PATTERN_LIST * make_pattern_list (WORD_LIST *patterns, COMMAND *action);
  COMMAND * make_if_command (COMMAND *test, COMMAND *true_case, COMMAND *false_case);
  COMMAND * make_until_or_while (enum command_type which, COMMAND *test, COMMAND *action);
  COMMAND * make_while_command (COMMAND *test, COMMAND *action);
  COMMAND * make_until_command (COMMAND *test, COMMAND *action);
  COMMAND * make_arith_command (WORD_LIST *exp);
  struct cond_com * make_cond_node (int type, WORD_DESC *op, struct cond_com *left, struct cond_com *right);
  COMMAND * make_cond_command (COND_COM *cond_node);
  COMMAND * make_bare_simple_command (int line);
  COMMAND * make_simple_command (ELEMENT element, COMMAND *command, int line);
  void make_here_document (REDIRECT *temp, int lineno);
  REDIRECT * make_redirection (REDIRECTEE source, enum r_instruction instruction, REDIRECTEE dest_and_filename, int flags);
  COMMAND * make_function_def (WORD_DESC *name, COMMAND *command, int lineno, int lstart);
  COMMAND * make_subshell_command (COMMAND *command);
  COMMAND * make_coproc_command (char *name, COMMAND *command);
  COMMAND * clean_simple_command (COMMAND *command);
  COMMAND * connect_async_list (COMMAND *command, COMMAND *command2, int connector);
  int unquoted_glob_pattern_p (char *string);
  int ere_char (int c);
  int glob_char_p (const char *s);
  int glob_quote_char (const char *s);
  char * quote_string_for_globbing (const char *pathname, int qflags);
  char * quote_globbing_chars (const char *string);
  char ** shell_glob_filename (const char *pathname, int qflags);
  void setup_glob_ignore (const char *name);
  int should_ignore_glob_matches (void);
  int glob_name_is_acceptable (const char *name);
  void ignore_globbed_names (char **names, sh_ignore_func_t name_func);
  void ignore_glob_matches (char **names);
  char * split_ignorespec (char *s, int *ip);
  void setup_ignore_patterns (struct ignorevar *ivp);
  int glob_findtype (char *t);
  void setup_globsort (const char *varname);
  int globsort_namecmp (char **s1, char **s2);
  int globsort_sizecmp (struct globsort_t *g1, struct globsort_t *g2);
  int globsort_timecmp (struct globsort_t *g1, struct globsort_t *g2);
  int globsort_blockscmp (struct globsort_t *g1, struct globsort_t *g2);
  int gs_checknum (char *string, intmax_t *val);
  int globsort_numericcmp (struct globsort_t *g1, struct globsort_t *g2);
  struct globsort_t * globsort_buildarray (char **array, size_t len);
  void globsort_sortbyname (char **results);
  void globsort_sortarray (struct globsort_t *garray, size_t len);
  void sh_sortglob (char **results);
  void print_command (COMMAND *command);
  char * make_command_string (COMMAND *command);
  char * print_comsub (COMMAND *command);
  void make_command_string_internal (COMMAND *command);
  void _print_word_list (WORD_LIST *list, char *separator, PFUNC pfunc);
  void print_word_list (WORD_LIST *list, char *separator);
  void xtrace_set (int fd, FILE *fp);
  void xtrace_init (void);
  void xtrace_reset (void);
  void xtrace_fdchk (int fd);
  char * indirection_level_string (void);
  void xtrace_print_assignment (char *name, char *value, int assign_list, int xflags);
  void xtrace_print_word_list (WORD_LIST *list, int xtflags);
  void command_print_word_list (WORD_LIST *list, char *separator);
  void print_for_command_head (FOR_COM *for_command);
  void xtrace_print_for_command_head (FOR_COM *for_command);
  void print_for_command (FOR_COM *for_command);
  void print_arith_for_command (ARITH_FOR_COM *arith_for_command);
  void print_select_command_head (SELECT_COM *select_command);
  void xtrace_print_select_command_head (SELECT_COM *select_command);
  void print_select_command (SELECT_COM *select_command);
  void print_group_command (GROUP_COM *group_command);
  void print_case_command_head (CASE_COM *case_command);
  void xtrace_print_case_command_head (CASE_COM *case_command);
  void print_case_command (CASE_COM *case_command);
  void print_case_clauses (PATTERN_LIST *clauses);
  void print_while_command (WHILE_COM *while_command);
  void print_until_command (WHILE_COM *while_command);
  void print_until_or_while (WHILE_COM *while_command, char *which);
  void print_if_command (IF_COM *if_command);
  void print_arith_command (WORD_LIST *arith_cmd_list);
  void print_cond_node (COND_COM *cond);
  void print_cond_command (COND_COM *cond);
  void xtrace_print_cond_term (int type, int invert, WORD_DESC *op, char *arg1, char *arg2);
  void xtrace_print_arith_cmd (WORD_LIST *list);
  void print_simple_command (SIMPLE_COM *simple_command);
  void print_heredocs (REDIRECT *heredocs);
  void print_heredoc_bodies (REDIRECT *heredocs);
  void print_deferred_heredocs (const char *cstring);
  void print_redirection_list (REDIRECT *redirects);
  void print_heredoc_header (REDIRECT *redirect);
  void print_heredoc_body (REDIRECT *redirect);
  void print_redirection (REDIRECT *redirect);
  void uw_reset_locals (void *ignore);
  void print_function_def (FUNCTION_DEF *func);
  char * named_function_string (char *name, COMMAND *command, int flags);
  void newline (char *string);
  void indent (int amount);
  void semicolon (void);
  void cprintf (const char *control, ...);
  void the_printed_command_resize (size_t length);
  void xprintf (const char *format, ...);
  void redirection_error (REDIRECT *temp, int error, char *fn);
  int do_redirections (REDIRECT *list, int flags);
  int expandable_redirection_filename (REDIRECT *redirect);
  char * redirection_expand (WORD_DESC *word);
  char * heredoc_expand (WORD_DESC *redirectee, enum r_instruction ri, size_t *lenp);
  int heredoc_write (int fd, const char *heredoc, size_t herelen);
  int here_document_to_fd (WORD_DESC *redirectee, enum r_instruction ri);
  int redir_special_open (int spec, char *filename, int flags, int mode, enum r_instruction ri);
  int noclobber_open (const char *filename, int flags, int mode, enum r_instruction ri);
  int redir_open (char *filename, int flags, int mode, enum r_instruction ri);
  int undoablefd (int fd);
  int do_redirection_internal (REDIRECT *redirect, int flags, char **fnp);
  int add_undo_redirect (int fd, enum r_instruction ri, int fdbase);
  int add_undo_close_redirect (int fd);
  int add_undo_fd_redirect (int sfd, int rfd);
  void add_exec_redirect (REDIRECT *dummy_redirect);
  int stdin_redirection (enum r_instruction ri, int redirector);
  int stdin_redirects (REDIRECT *redirs);
  int redir_varassign (REDIRECT *redir, int fd);
  int redir_varvalue (REDIRECT *redir);
  int main (int argc, char **argv, char **env);
  int run_main (int argc, char **argv, char **env);
  /* stage 6: the instance's exit boundary (DESIGN.md 6 exit row).  sh_exit
     ends the instance: longjmp here and main returns the status. */
  /* stage 6 (DESIGN.md 6, fd table row, shadow stdio): the instance's stdio
     streams and the real fds behind virtual 0/1/2.  Step (a): the members
     route every stdout/stdin/stderr/printf/putchar/puts reference of the
     shell through them; init_stdio attaches them to the process's 0/1/2.
     Private CLOEXEC shadow fds and redirection follow when redir.c is
     rewritten. */
  FILE *sh_stdin = (FILE *)NULL;
  FILE *sh_stdout = (FILE *)NULL;
  FILE *sh_stderr = (FILE *)NULL;
  int stdiofd[3] = {0, 1, 2};
  /* stage 8: real fds lent as the shell's 0, 1, 2 (negative: the host's k) */
  int sh_stdio_lend[3] = {0, 1, 2};
  void init_stdio (void);
  /* stage 6 (DESIGN.md 6, fd table row): the virtual fd table for the
     instance's standard fds.  stdiofd[k] is the real fd behind virtual k;
     vfd_real maps a virtual fd to its real one, vfd_of_real back, and
     vfd_of_fileno gives the virtual fd a stdio stream stands for.  Outside
     0..2 the virtual number is the real fd. */
  int vfd_real (int vfd);
  int vfd_of_real (int real_fd);
  int vfd_of_fileno (FILE *f);
  /* stage 6 (DESIGN.md 6, cwd row): the instance's directory — an O_PATH
     handle kept current on cd (fchdir is done only in children before exec,
     spawn_spec.chdir_fd).  The *at() rewriting of the shell's own path
     calls is the rest of the row. */
  int sh_cwd_fd = -1;
  void init_cwd (void);
  void refresh_cwd_fd (void);
  DIR *sh_opendir (const char *name);
  char *sh_getcwd (char *buf, size_t size);
  int cd_into (const char *path);
  /* stage 6 (DESIGN.md 6, locale row): the instance's locale through
     newlocale/uselocale (per thread), never the process setlocale. */
  locale_t sh_locale = (locale_t)0;
  locale_t sh_locale_c = (locale_t)0;
  /* stage 8: per-instance copies of the two tables stage 4 still found as
     process-wide writable storage: the multibyte-locale flag (read by the
     shmbutil.h macros) and the syntax class table locale_setblanks rewrites */
  int locale_utf8locale = 0;
  size_t mbcharlen (char *s, size_t maxlen);
  int sh_syntabsiz = 0;
  int sh_syntaxtab[256] = {0};
  void init_syntaxtab (void);
  char *sh_setlocale (int category, const char *name);
  const char *sh_env_lookup (const char *name);
  /* stage 6 (DESIGN.md 6, non-reentrant libc row): the reentrant forms,
     bound to the instance's locale (or the C locale before one is set). */
  locale_t sh_c_locale (void);
  const char *sh_codeset (void);
  char *sh_strerror (int err);
  size_t sh_mbstowcs (wchar_t *pwcs, const char *s, size_t n);
  int sh_wctomb (char *s, wchar_t wc);
  int sh_encoding_stateful (void);
  /* stage 6 (DESIGN.md 6, time zone row): the instance's time zone from its
     TZ variable through tzcode's timezone_t (tzalloc/localtime_rz/mktime_z),
     never the process TZ (no tzset); sh_tz_utc is the fixed UTC zone. */
  /* stage 6 (DESIGN.md 6, CPU accounting row): the instance's own thread
     CPU from /proc/thread-self/stat (CLOCK_THREAD_CPUTIME_ID fallback) and
     reaped children's times accumulated from wait4. */
  /* stage 6 (DESIGN.md 6, blocking points row): the instance eventfd (the
     signals row delivers into it), the one ppoll wrapper every blocking
     site uses, and the interactive TMOUT input deadline (no SIGALRM). */
  int sh_event_fd = -1;
  int sh_private_event_fd = -1;
  int sh_shared_wake_fd = -1;
  int sh_clone_inherited_private_event = -1;
  /* stage 6 (DESIGN.md 6, children/pidfd/epoll row): the instance's own
     children, each by pid and pidfd, in an epoll set; no wait(-1) and no
     SIGCHLD handler. */
  struct sh_child_entry *sh_children = (struct sh_child_entry *)NULL;
  struct sh_child_entry *sh_clone_inherited_children = (struct sh_child_entry *)NULL;
  int sh_clone_inherited_nchildren = 0;
  int sh_clone_inherited_event_fd = -1;
  int sh_clone_inherited_epoll = -1;
  int sh_nchildren = 0;
  int sh_children_cap = 0;
  int sh_child_epoll = -1;
  int sh_reaping = 0;
  /* stage 6 (DESIGN.md 6, signals + SIGPIPE row): per-instance logical
     signal state.  The library installs no handlers: the host hands
     signals to host_signal_deliver, which records them or dispatches the
     instance's handler table; sh_sigmask is the instance's logical mask
     (no process sigprocmask). */
  sigset_t sh_sigmask;
  volatile sig_atomic_t sh_sig_blocked[NSIG];
  volatile sig_atomic_t sh_sig_pending[NSIG];
  SigHandler *sh_sig_handlers[NSIG];
  int sh_in_signal_dispatch = 0;
  /* stage 8 (DESIGN.md 7/8, Q7/Q8): the API session.  $$ and $PPID are
     virtual ids above pid_max unless a config selects the real ones; the
     worker thread has its own fd table; the host wakes it through the
     eventfd created by the API before the thread starts. */
  int sh_pid_virtual = 1;
  int sh_ppid_virtual = 1;
  int sh_api_wake_fd = -1;
  sigset_t sh_api_mask;
  int sh_has_api_mask = 0;
  int sh_umask_set = 0;
  int sh_rlimits_set = 0;
  int sh_thread_fd_private = 0;
  int sh_isolate_fds = 1;
  void init_signal_dispositions (void);
  void sh_session_shutdown (int wake_fd);
  pid_t sh_self_pid = 0;
  int sh_sigprocmask (int operation, const sigset_t *newset, sigset_t *oldset);
  void sh_sig_update_blocked (void);
  void host_signal_deliver (int sig);
  void sh_dispatch_signal (int sig);
  void sh_default_signal (int sig);
  void sh_raise (int sig);
  volatile sig_atomic_t sh_sig_pending_any = 0;
  int sh_process_pending_signals (void);
  void sh_child_track (pid_t pid, int pidfd);
  void sh_child_track_clone (pid_t pid, int done_fd, struct sh_clone *cl);
  void sh_child_untrack (int idx);
  int sh_child_index (pid_t pid);
  pid_t sh_reap_child (pid_t wpid, int *statusp, int options);
  void sh_reap_ready (void);
  /* stage 7 (DESIGN.md 6.3): clones.  make_clone_child is make_child's
     clone branch: it copies the instance state to a new Bash object, starts
     it on a thread (pthread_create, then unshare(CLONE_FILES) for a private
     fd table) and returns the clone's virtual pid to the parent. */
  int sh_is_clone = 0;
  int sh_clone_thread_active = 0;
  struct sh_clone *sh_cl = (struct sh_clone *)NULL;
  Bash *sh_clone_parent = (Bash *)NULL;
  pid_t sh_vpid = 0;
  int sh_clone_exit_signal = 0;
  int sh_done_fd = -1;
  int sh_ready_fd = -1;
  void (Bash::*sh_clone_body)(void *);
  void *sh_clone_body_arg = (void *)NULL;
  struct sh_clone *sh_new_clone = (struct sh_clone *)NULL;
  void clone_state_from (Bash &p);
  void clone_relink (void);
  void clone_copy_strings (Bash &p);
  void clone_copy_variables (Bash &p);
  void clone_copy_traps (Bash &p);
  void clone_reset_transient (void);
  void clone_init_runtime (void);
  void clone_thread_main (void);
  void clone_finish (int status);
  void clone_dispose (void);
  void clone_free_funcdef_data (PTR_T f);
  void * clone_var_copy (void *v);
  void * clone_alias_copy (void *a);
  void * clone_pathdata_copy (void *d);
  void * clone_funcdef_copy (void *f);
  SHELL_VAR * clone_shell_var (SHELL_VAR *v);
  struct sh_clone * sh_clone_make (void);
  void sh_clone_reap_thread (struct sh_clone *h);
  int sh_thread_spawn (struct sh_api_thread *t, void (*fn) (void *), void *arg);
  void sh_thread_join (struct sh_api_thread *t);
  void sh_thread_glibc_tid_set (void);
  void *(*sh_dl_alloc_tls) (void *) = (void *(*)(void *))NULL;
  void (*sh_dl_free_tls) (void *, int) = (void (*)(void *, int))NULL;
  COMMAND *sh_clone_owned_command = (COMMAND *)NULL;
  struct fd_bitmap *sh_clone_owned_fds = (struct fd_bitmap *)NULL;
  void *sh_clone_owned_arg = (void *)NULL;
  COMMAND *sh_clone_pending_command = (COMMAND *)NULL;
  struct fd_bitmap *sh_clone_pending_fds = (struct fd_bitmap *)NULL;
  void *sh_clone_pending_arg = (void *)NULL;
  void (Bash::*sh_clone_pending_arg_dispose) (void *) = (void (Bash::*)(void *))NULL;
  void (Bash::*sh_clone_owned_arg_dispose) (void *) = (void (Bash::*)(void *))NULL;
  int sh_clone_simple_reenter = 0;
  void dispose_simple_arg (void *p);
  void dispose_disk_arg (void *p);
  void dispose_procsub_arg (void *p);
  void dispose_null_arg (void *p);
  void dispose_coproc_arg (void *p);
  void simple_clone_child_body (void *arg);
  void disk_clone_child_body (void *arg);
  void procsub_clone_child_body (void *arg);
  void null_clone_child_body (void *arg);
  void coproc_clone_child_body (void *arg);
  int disk_child_run (WORD_LIST *words, REDIRECT *redirects, char *command, char *pathname, int pipe_in, int pipe_out, int async, int cmdflags, struct fd_bitmap *fds);
  struct fd_bitmap * clone_fd_bitmap_copy (struct fd_bitmap *f);
  void subshell_child_body (void *arg);
  /* virtual pid registry: owned by the root instance (sh_root), shared by
     its clones; the spinlock is taken only for short list edits */
  Bash *sh_root = (Bash *)NULL;
  struct sh_vpid_slot *sh_vpids = (struct sh_vpid_slot *)NULL;
  int sh_nvpids = 0;
  int sh_vpids_cap = 0;
  volatile int sh_vpid_lock = 0;
  pid_t sh_vpid_base = 1;
  pid_t sh_vpid_next = 0;
  int sh_vpid_init_done = 0;
  int sh_threads_ready = 0;
  pid_t sh_vpid_alloc (void);
  void sh_vpid_register (pid_t pid, Bash *inst);
  void sh_vpid_unregister (pid_t pid);
  Bash *sh_vpid_lookup (pid_t pid);
  void sh_vpid_lock_acquire (void);
  void sh_vpid_lock_release (void);
  int sh_kill (pid_t pid, int sig);
  int sh_dup2 (int src, int dst);
  const char *sh_magic_path (const char *path, char *buf, size_t bufsz);
  int sh_openat (int dirfd, const char *path, int flags, ...);
  int sh_fstatat (int dirfd, const char *path, struct stat *st, int flags);
  int sh_faccessat (int dirfd, const char *path, int mode, int flags);
  ssize_t sh_readlinkat (int dirfd, const char *path, char *buf, size_t bufsiz);
  int sh_killpg (pid_t pgid, int sig);
  void comsub_child_body (void *arg);
  void sh_child_cputime_add (long ut, long st);
  void init_events (void);
  int sh_poll_fd (int fd, const struct timespec *timeout, const sigset_t *sigmask);
  struct timespec sh_input_deadline = { 0, 0 };
  int sh_input_tmout = 0;
  void check_input_deadline (int fd);
  void input_tmout_expired (void);
  struct timeval sh_child_utime = { 0, 0 };
  struct timeval sh_child_stime = { 0, 0 };
  void sh_self_cpu (struct timeval *ut, struct timeval *st);
  void sh_kids_cpu (struct timeval *ut, struct timeval *st);
  timezone_t sh_tz = (timezone_t)0;
  timezone_t sh_tz_utc = (timezone_t)0;
  void init_tz (void);
  void update_tz (void);
  struct tm *sh_localtime (time_t t, struct tm *tm);
  time_t sh_mktime (struct tm *tm);
  struct tm *sh_gmtime (time_t t, struct tm *tm);
  size_t sh_strftime (char *s, size_t maxsize, const char *format, const struct tm *timeptr, timezone_t tz, locale_t loc);
  int sh_puts (const char *s);
  int sh_putchar (int c);
  int sh_putchar_unlocked (int c);
  procenv_t sh_exit_jmp;
  int sh_exit_status = 0;
  int parse_long_options (char **argv, int arg_start, int arg_end);
  int parse_shell_options (char **argv, int arg_start, int arg_end);
  void exit_shell (int s);
  void sh_exit (int s);
  void subshell_exit (int s);
  void set_exit_status (int s);
  void execute_env_file (char *env_file);
  void execute_profile_file (void);
  void execute_bashrc_file (void);
  void run_startup_files (void);
  int shell_is_restricted (char *name);
  int maybe_make_restricted (char *name);
  int uidget (void);
  void disable_priv_mode (void);
  int run_one_command (char *command);
  int bind_args (char **argv, int arg_start, int arg_end, int start_index);
  void unbind_args (void);
  void start_debugger (void);
  int open_shell_script (char *script_name);
  void set_bash_input (void);
  void unset_bash_input (int check_zero);
  void set_shell_name (char *argv0);
  void init_interactive (void);
  void init_noninteractive (void);
  void init_interactive_script (void);
  void get_current_user_info (void);
  void shell_initialize (void);
  void shell_reinitialize (void);
  void show_shell_usage (FILE *fp, int extra);
  void add_shopt_to_alist (char *opt, int on_or_off);
  void run_shopt_alist (void);
  void initialize_signals (int reinit);
  void initialize_terminating_signals (void);
  void initialize_shell_signals (void);
  void reset_terminating_signals (void);
  void top_level_cleanup (void);
  void throw_to_top_level (void);
  [[noreturn]] void jump_to_top_level (int value);
  void restore_sigmask (void);
  sighandler termsig_sighandler (int sig);
  void termsig_handler (int sig);
  void kill_shell (int sig);
  sighandler sigint_sighandler (int sig);
  sighandler sigterm_sighandler (int sig);
  void sigpipe_handler (int sig);
  SigHandler * set_signal_handler (int sig, SigHandler *handler);
  int find_string_in_alist (char *string, STRING_INT_ALIST *alist, int flags);
  char * find_token_in_alist (int token, STRING_INT_ALIST *alist, int flags);
  int find_index_in_alist (char *string, STRING_INT_ALIST *alist, int flags);
  char * substring (const char *string, size_t start, size_t end);
  char * strsub (const char *string, const char *pat, const char *rep, int global);
  char * strcreplace (const char *string, int c, const char *text, int flags);
  void strip_trailing (char *string, int len, int newlines_only);
  int str_firstdiff (const char *s, const char *t);
  int str_lastsame (const char *old, const char *newp);
  void xbcopy (const void *s, void *d, size_t n);
  char * sub_append_string (char *source, char *target, size_t *indx, size_t *size);
  char * string_extract (const char *string, size_t *sindex, const char *charlist, int flags);
  char * string_extract_double_quoted (const char *string, size_t *sindex, int flags);
  int skip_double_quoted (const char *string, size_t slen, size_t sind, int flags);
  char * string_extract_single_quoted (const char *string, size_t *sindex, int allowesc);
  size_t skip_single_quoted (const char *string, size_t slen, size_t sind, int flags);
  char * string_extract_verbatim (const char *string, size_t slen, size_t *sindex, char *charlist, int flags);
  char * extract_command_subst (const char *string, size_t *sindex, int xflags);
  char * extract_function_subst (const char *string, size_t *sindex, int quoted, int xflags);
  char * extract_arithmetic_subst (const char *string, size_t *sindex);
  char * extract_process_subst (const char *string, char *starter, size_t *sindex, int xflags);
  char * extract_array_assignment_list (const char *string, size_t *sindex);
  char * extract_delimited_string (const char *string, size_t *sindex, char *opener, char *alt_opener, char *closer, int flags);
  char * extract_heredoc_dolbrace_string (const char *string, size_t *sindex, int quoted, int flags);
  char * extract_dollar_brace_string (const char *string, size_t *sindex, int quoted, int flags);
  char * de_backslash (char *string, int qflags);
  int skip_matched_pair (const char *string, int start, int open, int close, int flags);
  int skipsubscript (const char *string, int start, int flags);
  int skip_to_delim (const char *string, int start, const char *delims, int flags);
  char * string_list_internal (WORD_LIST *list, char *sep);
  char * string_list (WORD_LIST *list);
  char * ifs_firstchar (int *lenp);
  char * string_list_dollar_star (WORD_LIST *list, int quoted, int flags);
  char * string_list_dollar_at (WORD_LIST *list, int quoted, int flags);
  char * string_list_pos_params (int pchar, WORD_LIST *list, int quoted, int pflags);
  WORD_LIST * list_string (char *string, char *separators, int quoted);
  char * get_word_from_string (char **stringp, char *separators, char **endptr);
  char * strip_trailing_ifs_whitespace (char *string, char *separators, int saw_escape);
  SHELL_VAR * do_compound_assignment (const char *name, char *value, int flags);
  int do_assignment_internal (const WORD_DESC *word, int expand);
  int do_assignment (char *string);
  int do_word_assignment (const WORD_DESC *word, int flags);
  int do_assignment_no_expand (char *string);
  WORD_LIST * list_rest_of_args (void);
  char * get_dollar_var_value (intmax_t ind);
  char * string_rest_of_args (int dollar_star);
  char * pos_params (const char *string, int start, int end, int quoted, int pflags);
  char * expand_string_if_necessary (char *string, int quoted, EXPFUNC func);
  char * expand_string_to_string_internal (char *string, int quoted, EXPFUNC func);
  char * expand_string_to_string (char *string, int quoted);
  char * expand_string_unsplit_to_string (char *string, int quoted);
  char * expand_assignment_string_to_string (char *string, int quoted);
  char * quote_string_for_repl (const char *string, int flags);
  char * expand_string_for_patsub (char *string, int quoted);
  char * expand_arith_string (char *string, int quoted);
  char * remove_backslashes (const char *string);
  char * cond_expand_word (WORD_DESC *w, int special);
  char * expand_string_dollar_quote (const char *string, int flags);
  WORD_LIST * call_expand_word_internal (WORD_DESC *w, int q, int i, int *c, int *e);
  WORD_LIST * expand_string_internal (const char *string, int quoted);
  WORD_LIST * expand_string_unsplit (const char *string, int quoted);
  WORD_LIST * expand_string_assignment (const char *string, int quoted);
  WORD_LIST * expand_prompt_string (const char *string, int quoted, int wflags);
  WORD_LIST * expand_string_leave_quoted (const char *string, int quoted);
  WORD_LIST * expand_string_for_rhs (const char *string, int quoted, int op, int pflags, int *dollar_at_p, int *expanded_p);
  WORD_LIST * expand_string_for_pat (const char *string, int quoted, int *dollar_at_p, int *expanded_p);
  WORD_LIST * expand_string (const char *string, int quoted);
  WORD_LIST * expand_word (WORD_DESC *word, int quoted);
  WORD_LIST * expand_word_unsplit (WORD_DESC *word, int quoted);
  WORD_LIST * expand_word_leave_quoted (WORD_DESC *word, int quoted);
  char * quote_escapes_internal (const char *string, int flags);
  char * quote_escapes (const char *string);
  char * quote_nosplit (const char *string);
  WORD_LIST * list_quote_escapes (WORD_LIST *list);
  char * dequote_escapes (const char *string);
  char * make_quoted_char (int c);
  char * quote_string (const char *string);
  char * dequote_string (const char *string);
  WORD_LIST * quote_list (WORD_LIST *list);
  WORD_DESC * dequote_word (WORD_DESC *word);
  WORD_LIST * dequote_list (WORD_LIST *list);
  char * remove_quoted_escapes (char *string);
  char * quote_ifs (const char *string);
  WORD_LIST * list_quote_ifs (WORD_LIST *list);
  char * remove_quoted_ifs (const char *string);
  char * remove_quoted_nulls (char *string);
  void word_list_remove_quoted_nulls (WORD_LIST *list);
  char * quote_var_value (char *temp, int quoted, int pflags);
  char * remove_upattern (char *param, char *pattern, int op);
  wchar_t * remove_wpattern (wchar_t *wparam, size_t wstrlen, wchar_t *wpattern, int op);
  char * remove_pattern (char *param, char *pattern, int op);
  int match_upattern (char *string, char *pat, int mtype, char **sp, char **ep);
  int match_wpattern (wchar_t *wstring, char **indices, size_t wstrlen, wchar_t *wpat, int mtype, char **sp, char **ep);
  int match_pattern (char *string, char *pat, int mtype, char **sp, char **ep);
  int getpatspec (int c, const char *value);
  char * getpattern (char *value, int quoted, int expandpat);
  char * list_remove_pattern (WORD_LIST *list, char *pattern, int patspec, int itype, int quoted);
  char * parameter_list_remove_pattern (int itype, char *pattern, int patspec, int quoted);
  char * array_remove_pattern (SHELL_VAR *var, char *pattern, int patspec, int starsub, int quoted);
  char * parameter_brace_remove_pattern (char *varname, char *value, array_eltstate_t *estatep, char *patstr, int rtype, int quoted, int flags);
  void clear_fifo (int i);
  void clear_fifo_list (void);
  void * copy_fifo_list (int *sizep);
  void add_fifo_list (int fd);
  int fifos_pending (void);
  int num_fifos (void);
  void unlink_fifo (int fd);
  void unlink_fifo_list (void);
  void unlink_all_fifos (void);
  void close_new_fifos (void *list, int lsize);
  int find_procsub_child (pid_t pid);
  void set_procsub_status (int ind, pid_t pid, int status);
  void reap_some_procsubs (int max);
  void delete_procsubs (void);
  char * make_dev_fd_filename (int fd);
  char * process_substitute (char *string, int open_for_read_in_child);
  int comsub_shouldquote (int c, int quoted, int flags, int skip_ctlesc, int skip_ctlnul);
  char * optimize_cat_file (REDIRECT *r, int quoted, int flags, int *flagp);
  char * read_comsub (int fd, int quoted, int flags, int *rflag);
  void uw_pop_var_context (void *ignore);
  void uw_restore_pipestatus_array (void *a);
  void restore_stdout (int fd);
  void uw_restore_stdout (void *fd);
  void uw_anonclose (void *fdesc);
  void uw_unbind_variable (void *name);
  void uw_unbind_localvar (void *name);
  void uw_restore_pipeline (void *discard);
  void uw_restore_errexit (void *eflag);
  char * comsub_quote_string (char *string, int quoted, int flags);
  WORD_DESC * function_substitute (char *string, int quoted, int flags);
  WORD_DESC * command_substitute (char *string, int quoted, int flags);
  arrayind_t array_length_reference (const char *s);
  int valid_brace_expansion_word (const char *name, int var_is_special);
  int chk_atstar (const char *name, int quoted, int pflags, int *quoted_dollar_atp, int *contains_dollar_at);
  WORD_DESC * parameter_brace_expand_word (char *name, int var_is_special, int quoted, int pflags, array_eltstate_t *estatep);
  char * parameter_brace_find_indir (char *name, int var_is_special, int quoted, int find_nameref);
  WORD_DESC * parameter_brace_expand_indir (char *name, int var_is_special, int quoted, int pflags, int *quoted_dollar_atp, int *contains_dollar_at);
  WORD_DESC * parameter_brace_expand_rhs (char *name, char *value, int op, int quoted, int pflags, int *qdollaratp, int *hasdollarat);
  void parameter_brace_expand_error (char *name, char *value, int check_null);
  int valid_length_expression (const char *name);
  intmax_t parameter_brace_expand_length (char *name);
  char * skiparith (char *substr, int delim);
  int verify_substring_values (SHELL_VAR *v, char *value, char *substr, int vtype, intmax_t *e1p, intmax_t *e2p);
  int get_var_and_type (char *varname, char *value, array_eltstate_t *estatep, int quoted, int flags, SHELL_VAR **varp, char **valp);
  char * string_var_assignment (SHELL_VAR *v, char *s);
  char * array_var_assignment (SHELL_VAR *v, int itype, int quoted, int atype);
  char * pos_params_assignment (WORD_LIST *list, int itype, int quoted);
  char * string_transform (int xc, SHELL_VAR *v, char *s);
  char * list_transform (int xc, SHELL_VAR *v, WORD_LIST *list, int itype, int quoted);
  char * parameter_list_transform (int xc, int itype, int quoted);
  char * array_transform (int xc, SHELL_VAR *var, int starsub, int quoted);
  int valid_parameter_transform (const char *xform);
  char * parameter_brace_transform (char *varname, char *value, array_eltstate_t *estatep, char *xform, int rtype, int quoted, int pflags, int flags);
  char * mb_substring (const char *string, int s, int e);
  char * parameter_brace_substring (char *varname, char *value, array_eltstate_t *estatep, char *substr, int quoted, int pflags, int flags);
  int shouldexp_replacement (const char *s);
  char * pat_subst (char *string, char *pat, char *rep, int mflags);
  char * pos_params_pat_subst (char *string, char *pat, char *rep, int mflags);
  char * parameter_brace_patsub (char *varname, char *value, array_eltstate_t *estatep, char *patsub, int quoted, int pflags, int flags);
  char * pos_params_modcase (char *string, char *pat, int modop, int mflags);
  char * parameter_brace_casemod (char *varname, char *value, array_eltstate_t *estatep, int modspec, char *patspec, int quoted, int pflags, int flags);
  int chk_arithsub (const char *s, int len);
  WORD_DESC * parameter_brace_expand (char *string, size_t *indexp, int quoted, int pflags, int *quoted_dollar_atp, int *contains_dollar_at);
  WORD_DESC * param_expand (char *string, size_t *sindex, int quoted, int *expanded_something, int *contains_dollar_at, int *quoted_dollar_at_p, int *had_quoted_null_p, int pflags);
  char * expand_subscript_string (const char *string, int quoted);
  char * expand_array_subscript (const char *string, size_t *sindex, int quoted, int flags);
  void bash_variable_assignment_error (int force_exit);
  void posix_variable_assignment_error (int force_exit);
  void invalidate_cached_quoted_dollar_at (void);
  WORD_LIST * expand_word_internal (WORD_DESC *word, int quoted, int isexp, int *contains_dollar_at, int *expanded_something);
  char * string_quote_removal (const char *string, int quoted);
  void setifs (SHELL_VAR *v);
  char * getifs (void);
  WORD_LIST * word_split (WORD_DESC *w, char *ifs_chars);
  WORD_LIST * word_list_split (WORD_LIST *list);
  void exp_jump_to_top_level (int v);
  WORD_LIST * separate_out_assignments (WORD_LIST *tlist);
  WORD_LIST * expand_words (WORD_LIST *list);
  WORD_LIST * expand_words_no_vars (WORD_LIST *list);
  WORD_LIST * expand_words_shellexp (WORD_LIST *list);
  WORD_LIST * glob_expand_word_list (WORD_LIST *tlist, int eflags);
  WORD_LIST * brace_expand_word_list (WORD_LIST *tlist, int eflags);
  int make_internal_declare (const char *word, const char *opts_on, const char *opts_off, const char *cmd);
  WORD_LIST * expand_oneword (char *value, int atype);
  void expand_compound_assignment_word (WORD_LIST *tlist, int atype);
  WORD_LIST * expand_declaration_argument (WORD_LIST *tlist, WORD_LIST *wcmd);
  WORD_LIST * shell_expand_word_list (WORD_LIST *tlist, int eflags);
  int do_assignment_statements (WORD_LIST *varlist, char *command, int is_nullcmd);
  WORD_LIST * expand_word_list_internal (WORD_LIST *list, int eflags);
  void test_syntax_error (char *format, char *arg);
  void beyond (void);
  void integer_expected_error (char *pch);
  int expr (void);
  int or (void);
  int and (void);
  int term (void);
  int stat_mtime (const char *fn, struct stat *st, struct timespec *ts);
  int filecomp (const char *s, const char *t, int op);
  int arithcomp (char *s, char *t, int op, int flags);
  int patcomp (char *string, char *pat, int op);
  int binary_test (char *op, char *arg1, char *arg2, int flags);
  int binary_operator (void);
  int unary_operator (void);
  int unary_test (char *op, char *arg, int flags);
  int test_binop (char *op);
  int test_unop (char *op);
  int two_arguments (void);
  int three_arguments (void);
  int posixtest (int nargs);
  int cond_test (char *op, char *arg1, char *arg2, int flags);
  int test_command (int margc, char **margv);
  void initialize_traps (void);
  char * signal_name (int sig);
  int decode_signal (const char *string, int flags);
  char * save_bash_trapsig (void);
  void set_bash_trapsig (int sig);
  void restore_bash_trapsig (char *oldval);
  void run_pending_traps (void);
  void set_trap_state (int sig);
  sighandler trap_handler (int sig);
  int next_pending_trap (int start);
  int first_pending_trap (void);
  int any_signals_trapped (void);
  void clear_pending_traps (void);
  void check_signals (void);
  void check_signals_and_traps (void);
  void uw_maybe_set_sigchld_trap (void *command_string);
  void set_impossible_sigchld_trap (void);
  void queue_sigchld_trap (int nchild);
  void trap_if_untrapped (int sig, const char *command);
  void set_debug_trap (const char *command);
  void uw_maybe_set_debug_trap (void *command);
  void set_error_trap (const char *command);
  void uw_set_error_trap (void *command);
  void uw_maybe_set_error_trap (void *command);
  void set_return_trap (const char *command);
  void uw_maybe_set_return_trap (void *command);
  SigHandler * set_sigint_handler (void);
  SigHandler * trap_to_sighandler (int sig);
  void set_signal (int sig, const char *string);
  void free_trap_command (int sig);
  void change_signal (int sig, char *value);
  void get_original_signal (int sig);
  void get_all_original_signals (void);
  void set_original_signal (int sig, SigHandler *handler);
  void restore_default_signal (int sig);
  void ignore_signal (int sig);
  int run_exit_trap (void);
  void run_trap_cleanup (int sig);
  int _run_trap_internal (int sig, char *tag);
  int run_debug_trap (void);
  void run_error_trap (void);
  void run_return_trap (void);
  void run_interrupt_trap (int will_throw);
  void free_trap_strings (void);
  void free_trap_string (int sig);
  void reset_signal (int sig);
  void restore_signal (int sig);
  void reset_or_restore_signal_handlers (sh_resetsig_func_t reset);
  void reset_signal_handlers (void);
  void restore_original_signals (void);
  void reinit_trap (int sig);
  void restore_traps (void);
  int maybe_call_trap_handler (int sig);
  int signal_is_trapped (int sig);
  int signal_is_pending (int sig);
  int signal_is_special (int sig);
  int signal_is_ignored (int sig);
  int signal_is_hard_ignored (int sig);
  void set_signal_hard_ignored (int sig);
  void set_signal_ignored (int sig);
  void set_signal_async_ignored (int sig);
  int signal_is_async_ignored (int sig);
  int signal_in_progress (int sig);
  void uwp_init (void);
  void begin_unwind_frame (char *tag);
  void discard_unwind_frame (char *tag);
  void run_unwind_frame (char *tag);
  void add_unwind_protect (sh_uwfunc_t cleanup, void *arg);
  void remove_unwind_protect (void);
  void run_unwind_protects (void);
  void clear_unwind_protect_list (int flags);
  int have_unwind_protects (void);
  int unwind_protect_tag_on_stack (const char *tag);
  void add_unwind_protect_internal (sh_uwfunc_t cleanup, void *arg);
  void remove_unwind_protect_internal (void);
  void run_unwind_protects_internal (void);
  void clear_unwind_protects_internal (int flag);
  void unwind_frame_discard_internal (char *tag);
  void restore_variable (void *arg);
  void unwind_frame_run_internal (char *tag);
  void unwind_protect_mem_internal (void *var, int size);
  void unwind_protect_mem (char *var, int size);
  void create_variable_tables (void);
  void initialize_shell_variables (char **env, int privmode);
  void set_machine_vars (void);
  char * sh_get_home_dir (void);
  void set_home_var (void);
  void set_shell_var (void);
  char * get_bash_name (void);
  void adjust_shell_level (int change);
  void initialize_shell_level (void);
  void set_pwd (void);
  void set_ppid (void);
  void uidset (void);
  void make_vers_array (void);
  void print_var_list (SHELL_VAR **list);
  void print_func_list (SHELL_VAR **list);
  void print_assignment (SHELL_VAR *var);
  void print_var_value (SHELL_VAR *var, int quote);
  void print_var_function (SHELL_VAR *var);
  SHELL_VAR * null_assign (SHELL_VAR *self, char *value, arrayind_t unused, char *key);
  SHELL_VAR * null_array_assign (SHELL_VAR *self, char *value, arrayind_t ind, char *key);
  SHELL_VAR * get_self (SHELL_VAR *self);
  SHELL_VAR * init_dynamic_array_var (char *name, sh_var_value_func_t getfunc, sh_var_assign_func_t setfunc, int attrs);
  SHELL_VAR * init_dynamic_assoc_var (char *name, sh_var_value_func_t getfunc, sh_var_assign_func_t setfunc, int attrs);
  SHELL_VAR * set_int_value (SHELL_VAR *var, intmax_t value, int flags);
  SHELL_VAR * set_string_value (SHELL_VAR *var, const char *value, int flags);
  SHELL_VAR * assign_seconds (SHELL_VAR *self, char *value, arrayind_t unused, char *key);
  SHELL_VAR * get_seconds (SHELL_VAR *var);
  SHELL_VAR * init_seconds_var (void);
  SHELL_VAR * get_monoseconds (SHELL_VAR *self);
  SHELL_VAR * assign_random (SHELL_VAR *self, char *value, arrayind_t unused, char *key);
  int get_random_number (void);
  SHELL_VAR * get_random (SHELL_VAR *var);
  SHELL_VAR * get_urandom (SHELL_VAR *var);
  SHELL_VAR * assign_lineno (SHELL_VAR *var, char *value, arrayind_t unused, char *key);
  SHELL_VAR * get_lineno (SHELL_VAR *var);
  SHELL_VAR * assign_subshell (SHELL_VAR *var, char *value, arrayind_t unused, char *key);
  SHELL_VAR * get_subshell (SHELL_VAR *var);
  SHELL_VAR * get_epochseconds (SHELL_VAR *var);
  SHELL_VAR * get_epochrealtime (SHELL_VAR *var);
  SHELL_VAR * get_bashpid (SHELL_VAR *var);
  SHELL_VAR * get_bash_argv0 (SHELL_VAR *var);
  SHELL_VAR * assign_bash_argv0 (SHELL_VAR *var, char *value, arrayind_t unused, char *key);
  void set_argv0 (void);
  SHELL_VAR * get_bash_command (SHELL_VAR *var);
  SHELL_VAR * assign_dirstack (SHELL_VAR *self, char *value, arrayind_t ind, char *key);
  SHELL_VAR * get_dirstack (SHELL_VAR *self);
  SHELL_VAR * get_groupset (SHELL_VAR *self);
  SHELL_VAR * get_bashargcv (SHELL_VAR *self);
  SHELL_VAR * build_hashcmd (SHELL_VAR *self);
  SHELL_VAR * get_hashcmd (SHELL_VAR *self);
  SHELL_VAR * assign_hashcmd (SHELL_VAR *self, char *value, arrayind_t ind, char *key);
  SHELL_VAR * build_aliasvar (SHELL_VAR *self);
  SHELL_VAR * get_aliasvar (SHELL_VAR *self);
  SHELL_VAR * assign_aliasvar (SHELL_VAR *self, char *value, arrayind_t ind, char *key);
  SHELL_VAR * get_funcname (SHELL_VAR *self);
  void make_funcname_visible (int on_or_off);
  SHELL_VAR * init_funcname_var (void);
  void initialize_dynamic_variables (void);
  SHELL_VAR * hash_lookup (const char *name, HASH_TABLE *hashed_vars);
  SHELL_VAR * var_lookup (const char *name, VAR_CONTEXT *vcontext);
  SHELL_VAR * find_variable_internal (const char *name, int flags);
  SHELL_VAR * find_variable_nameref (SHELL_VAR *v);
  SHELL_VAR * find_variable_last_nameref (const char *name, int vflags);
  SHELL_VAR * find_global_variable_last_nameref (const char *name, int vflags);
  SHELL_VAR * find_nameref_at_context (SHELL_VAR *v, VAR_CONTEXT *vc);
  SHELL_VAR * find_variable_nameref_context (SHELL_VAR *v, VAR_CONTEXT *vc, VAR_CONTEXT **nvcp);
  SHELL_VAR * find_variable_last_nameref_context (SHELL_VAR *v, VAR_CONTEXT *vc, VAR_CONTEXT **nvcp);
  SHELL_VAR * find_variable_nameref_for_create (const char *name, int flags);
  SHELL_VAR * find_variable_nameref_for_assignment (const char *name, int flags);
  char * nameref_transform_name (const char *name, int flags);
  SHELL_VAR * find_variable_tempenv (const char *name);
  SHELL_VAR * find_variable_notempenv (const char *name);
  SHELL_VAR * find_global_variable (const char *name);
  SHELL_VAR * find_global_variable_noref (const char *name);
  SHELL_VAR * find_shell_variable (const char *name);
  SHELL_VAR * find_variable (const char *name);
  SHELL_VAR * find_variable_no_invisible (const char *name);
  SHELL_VAR * find_variable_for_assignment (const char *name);
  SHELL_VAR * find_variable_noref (const char *name);
  SHELL_VAR * find_function (const char *name);
  FUNCTION_DEF * find_function_def (const char *name);
  char * get_variable_value (SHELL_VAR *var);
  char * get_string_value (const char *name);
  char * sh_get_env_value (const char *v);
  int validate_inherited_value (SHELL_VAR *var, int type);
  SHELL_VAR * set_if_not (const char *name, const char *value);
  SHELL_VAR * make_local_variable (const char *name, int flags);
  void init_variable (SHELL_VAR *entry);
  SHELL_VAR * new_shell_variable (const char *name);
  SHELL_VAR * make_new_variable (const char *name, HASH_TABLE *table);
  SHELL_VAR * make_new_array_variable (const char *name);
  SHELL_VAR * make_local_array_variable (const char *name, int flags);
  SHELL_VAR * make_new_assoc_variable (const char *name);
  SHELL_VAR * make_local_assoc_variable (const char *name, int flags);
  char * make_variable_value (SHELL_VAR *var, const char *value, int flags);
  int can_optimize_assignment (SHELL_VAR *entry, const char *value, int aflags);
  SHELL_VAR * optimized_assignment (SHELL_VAR *entry, const char *value, int aflags);
  SHELL_VAR * bind_variable_internal (const char *name, const char *value, HASH_TABLE *table, int hflags, int aflags);
  SHELL_VAR * bind_variable (const char *name, const char *value, int flags);
  SHELL_VAR * bind_global_variable (const char *name, const char *value, int flags);
  SHELL_VAR * bind_invalid_envvar (const char *name, const char *value, int aflags);
  SHELL_VAR * bind_variable_value (SHELL_VAR *var, char *value, int aflags);
  SHELL_VAR * bind_int_variable (const char *lhs, const char *rhs, int flags);
  SHELL_VAR * bind_var_to_int (const char *var, intmax_t val, int flags);
  SHELL_VAR * bind_function (const char *name, COMMAND *value);
  void bind_function_def (const char *name, FUNCTION_DEF *value, int flags);
  int assign_in_env (const WORD_DESC *word, int flags);
  void dispose_variable_value (SHELL_VAR *var);
  void dispose_variable (SHELL_VAR *var);
  int posix_unbind_tempvar (const char *name);
  int unbind_variable (const char *name);
  int unbind_nameref (const char *name);
  int unbind_variable_noref (const char *name);
  int unbind_global_variable (const char *name);
  int unbind_global_variable_noref (const char *name);
  int check_unbind_variable (const char *name);
  int unbind_func (const char *name);
  int unbind_function_def (const char *name);
  int delete_var (const char *name, VAR_CONTEXT *vc);
  int makunbound (const char *name, VAR_CONTEXT *vc);
  void kill_all_local_variables (void);
  void free_variable_hash_data (PTR_T data);
  void delete_all_variables (HASH_TABLE *hashed_vars);
  void set_var_read_only (char *name);
  VARLIST * vlist_alloc (size_t nentries);
  VARLIST * vlist_realloc (VARLIST *vlist, size_t n);
  void vlist_add (VARLIST *vlist, SHELL_VAR *var, int flags);
  SHELL_VAR ** map_over (sh_var_map_func_t function, VAR_CONTEXT *vc);
  SHELL_VAR ** map_over_funcs (sh_var_map_func_t function);
  void flatten (HASH_TABLE *var_hash_table, sh_var_map_func_t func, VARLIST *vlist, int flags);
  void sort_variables (SHELL_VAR **array);
  SHELL_VAR ** vapply (sh_var_map_func_t func);
  SHELL_VAR ** fapply (sh_var_map_func_t func);
  SHELL_VAR ** all_shell_variables (void);
  SHELL_VAR ** all_shell_functions (void);
  int visible_var (SHELL_VAR *var);
  SHELL_VAR ** all_visible_functions (void);
  SHELL_VAR ** all_visible_variables (void);
  int visible_and_exported (SHELL_VAR *var);
  int export_environment_candidate (SHELL_VAR *var);
  int local_and_exported (SHELL_VAR *var);
  SHELL_VAR ** all_exported_variables (void);
  SHELL_VAR ** local_exported_variables (void);
  int variable_in_context (SHELL_VAR *var);
  int visible_variable_in_context (SHELL_VAR *var);
  SHELL_VAR ** all_local_variables (int visible_only);
  int visible_array_vars (SHELL_VAR *var);
  SHELL_VAR ** all_array_variables (void);
  char ** all_variables_matching_prefix (const char *prefix);
  SHELL_VAR * bind_tempenv_variable (const char *name, const char *value);
  SHELL_VAR * find_tempenv_variable (const char *name);
  void push_posix_temp_var (PTR_T data);
  void push_temp_var (PTR_T data);
  void propagate_temp_var (PTR_T data);
  void dispose_temporary_env (sh_free_func_t pushf);
  void dispose_used_env_vars (void);
  void merge_temporary_env (void);
  void merge_function_temporary_env (void);
  void flush_temporary_env (void);
  char * mk_env_string (const char *name, const char *value, int attributes);
  char ** make_env_array_from_var_list (SHELL_VAR **vars);
  char ** make_var_export_array (VAR_CONTEXT *vcxt);
  char ** make_func_export_array (void);
  char ** add_or_supercede_exported_var (char *assign, int do_alloc);
  void add_temp_array_to_env (char **temp_array, int do_alloc, int do_supercede);
  int n_shell_variables (void);
  int chkexport (char *name);
  void maybe_make_export_env (void);
  void update_export_env_inplace (char *env_prefix, int preflen, char *value);
  void put_command_name_into_env (char *command_name);
  VAR_CONTEXT * new_var_context (char *name, int flags);
  void dispose_var_context (VAR_CONTEXT *vc);
  int set_context (SHELL_VAR *var);
  VAR_CONTEXT * push_var_context (char *name, int flags, HASH_TABLE *tempvars);
  void push_posix_tempvar_internal (SHELL_VAR *var, int isbltin);
  void push_func_var (PTR_T data);
  void push_builtin_var (PTR_T data);
  void pop_var_context (void);
  void delete_local_contexts (VAR_CONTEXT *vcxt);
  void delete_all_contexts (VAR_CONTEXT *vcxt);
  void reset_local_contexts (void);
  VAR_CONTEXT * push_scope (int flags, HASH_TABLE *tmpvars);
  void push_exported_var (PTR_T data);
  void pop_scope (void *is_special);
  char ** save_dollar_vars (void);
  void restore_dollar_vars (char **args);
  void free_dollar_vars (void);
  void free_saved_dollar_vars (char **args);
  void clear_dollar_vars (void);
  void push_context (char *name, int is_subshell, HASH_TABLE *tempvars);
  void pop_context (void *ignore);
  void push_dollar_vars (void);
  void pop_dollar_vars (void);
  void dispose_saved_dollar_vars (void);
  void init_bash_argv (void);
  void save_bash_argv (void);
  void push_args (WORD_LIST *list);
  void pop_args (void);
  void uw_pop_args (void *ignore);
  void push_source (ARRAY *a, char *filename);
  int find_special_var (const char *name);
  void stupidly_hack_special_variables (const char *name);
  void reinit_special_variables (void);
  void sv_ifs (const char *name);
  void sv_path (const char *name);
  void sv_funcnest (const char *name);
  void sv_execignore (const char *name);
  void sv_globignore (const char *name);
  void sv_globsort (const char *name);
  void sv_tz (const char *name);
  void sv_ignoreeof (const char *name);
  void sv_optind (const char *name);
  void sv_opterr (const char *name);
  void sv_strict_posix (const char *name);
  void sv_locale (const char *name);
  void set_pipestatus_array (int *ps, int nproc);
  ARRAY * save_pipestatus_array (void);
  void restore_pipestatus_array (ARRAY *a);
  void set_pipestatus_from_exit (int s);
  void sv_xtracefd (const char *name);
  void sv_shcompat (const char *name);
  void sv_childmax (const char *name);
  void allocerr (const char *func, size_t bytes);
  PTR_T xmalloc (size_t bytes);
  PTR_T xrealloc (PTR_T pointer, size_t bytes);
  PTR_T xreallocarray (PTR_T ptr, size_t nmemb, size_t size);
  void xfree (PTR_T string);
  void yydestruct (const char *yymsg, yysymbol_kind_t yykind, YYSTYPE *yyvaluep);
  int yyparse (void);
  int return_EOF (void);
  void initialize_bash_input (void);
  void init_yy_io (sh_cget_func_t get, sh_cunget_func_t unget, enum stream_type type, const char *name, INPUT_STREAM location);
  char * yy_input_name (void);
  int yy_getc (void);
  int yy_ungetc (int c);
  int yy_string_get (void);
  int yy_string_unget (int c);
  void with_input_from_string (char *string, const char *name);
  void rewind_input_string (void);
  int yy_stream_get (void);
  int yy_stream_unget (int c);
  void with_input_from_stream (FILE *stream, const char *name);
  void push_stream (int reset_lineno);
  void pop_stream (void);
  int stream_on_stack (enum stream_type type);
  int * save_token_state (void);
  void restore_token_state (int *ts);
  void push_string (char *s, int expand, alias_t *ap);
  void pop_string (void);
  void free_string_list (void);
  void free_pushed_string_input (void);
  int parser_expanding_alias (void);
  void parser_save_alias (void);
  void parser_restore_alias (void);
  void clear_string_list_expander (alias_t *ap);
  void clear_shell_input_line (void);
  char * read_a_line (int remove_quoted_newline);
  char * read_secondary_line (int remove_quoted_newline);
  int shell_getc (int remove_quoted_newline);
  void shell_ungetc (int c);
  void shell_ungets (char *s);
  char * parser_remaining_input (void);
  int discard_until (int character);
  void push_token (int x);
  int yylex (void);
  void push_heredoc (REDIRECT *r);
  void gather_here_documents (void);
  char * mk_alexpansion (const char *s);
  int alias_expand_token (const char *tokstr);
  int time_command_acceptable (void);
  int special_case_tokens (const char *tokstr);
  void reset_parser (void);
  void reset_readahead_token (void);
  void unset_readahead_token (void);
  int read_token (int command);
  char * parse_matched_pair (int qc, int open, int close, size_t *lenp, int flags);
  char * parse_comsub (int qc, int open, int close, size_t *lenp, int flags);
  char * xparse_dolparen (const char *base, char *string, size_t *indp, int flags);
  COMMAND * parse_string_to_command (char *string, int flags);
  int parse_dparen (int c);
  int parse_arith_cmd (char **ep, int adddq);
  void cond_error (void);
  COND_COM * cond_expr (void);
  COND_COM * cond_or (void);
  COND_COM * cond_and (void);
  int cond_skip_newlines (void);
  COND_COM * cond_term (void);
  COMMAND * parse_cond_command (void);
  int token_is_assignment (const char *t, int i);
  int token_is_ident (char *t, int i);
  int read_token_word (int character);
  int set_compoundcmd_top (int t);
  int reserved_word_acceptable (int toksym);
  int find_reserved_word (const char *tokstr);
  int parser_in_command_position (void);
  void prompt_again (int force);
  int get_current_prompt_level (void);
  void set_current_prompt_level (int x);
  void print_prompt (void);
  char * expand_prompt (char *string);
  int yyerror (const char *msg);
  char * error_token_from_token (int tok);
  char * error_token_from_text (void);
  void print_offending_line (void);
  void report_syntax_error (const char *message);
  void discard_parser_constructs (int error_p);
  int handle_ignoreeof (int reset_prompt);
  void handle_eof_input_unit (void);
  WORD_LIST * parse_string_to_word_list (char *s, int flags, const char *whom);
  char * parse_compound_assignment (size_t *retlenp);
  sh_parser_state_t * save_parser_state (sh_parser_state_t *ps);
  void restore_parser_state (sh_parser_state_t *ps);
  void uw_restore_parser_state (void *ps);
  void flush_parser_state (sh_parser_state_t *ps);
  sh_input_line_state_t * save_input_line_state (sh_input_line_state_t *ls);
  void restore_input_line_state (sh_input_line_state_t *ls);
  void set_line_mbstate (void);
  char * fmtullong (unsigned long long ui, int base, char *buf, size_t len, int flags);
  char * fmtumax (uintmax_t ui, int base, char *buf, size_t len, int flags);
  int internal_glob_pattern_p (const unsigned char *pattern);
  int internal_glob_wpattern_p (const wchar_t *pattern);
  int extglob_pattern_p (const char *pat);
  int wextglob_pattern_p (const wchar_t *pat);
  int match_pattern_char (char *pat, char *string, int flags);
  int match_pattern_wchar (wchar_t *pat, wchar_t *string, int flags);
  int umatchlen (char *pat, size_t max);
  int wmatchlen (wchar_t *pat, size_t max);
  int internal_strmatch (unsigned char *pattern, unsigned char *string, int flags);
  int internal_wstrmatch (wchar_t *pattern, wchar_t *string, int flags);
  int gmatch (unsigned char *string, unsigned char *se, unsigned char *pattern, unsigned char *pe, struct smat_struct *ends, int flags);
  int gmatch_wc (wchar_t *string, wchar_t *se, wchar_t *pattern, wchar_t *pe, struct wcsmat_struct *ends, int flags);
  unsigned char * brackmatch (unsigned char *p, unsigned char test, int flags);
  wchar_t * brackmatch_wc (wchar_t *p, unsigned int test, int flags);
  int extmatch (int xc, unsigned char *s, unsigned char *se, unsigned char *p, unsigned char *pe, int flags);
  int extmatch_wc (unsigned int xc, wchar_t *s, wchar_t *se, wchar_t *p, wchar_t *pe, int flags);
  int strcompare (unsigned char *p, unsigned char *pe, unsigned char *s, unsigned char *se);
  int wscompare (wchar_t *p, wchar_t *pe, wchar_t *s, wchar_t *se);
  unsigned char * glob_patscan (unsigned char *string, unsigned char *end, int delim, int flags);
  wchar_t * glob_patscan_wc (wchar_t *string, wchar_t *end, unsigned int delim, int flags);
  unsigned char * parse_subbracket (unsigned char *p, int flags);
  wchar_t * parse_subbracket_wc (wchar_t *p, int flags);
  /* builtins table, generated by mkbuiltins */
  struct builtin *static_shell_builtins;
  struct builtin *shell_builtins;
  struct builtin *current_builtin;
  int num_shell_builtins;
  void builtins_table_setup (void);
};
#endif
