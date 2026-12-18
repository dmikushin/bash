/* locale.c - Miscellaneous internationalization functions. */

/* Copyright (C) 1996-2009,2012,2016-2024 Free Software Foundation, Inc.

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
#  include <unistd.h>
#endif

#if HAVE_LANGINFO_CODESET
#  include <langinfo.h>
#endif

#include "bashintl.h"
#include "bashansi.h"
#include <stdio.h>
#include "chartypes.h"
#include <errno.h>

#include "shell.h"
#include "input.h"	/* For bash_input */

#ifndef errno
extern int errno;
#endif

#if defined (HAVE_LOCALE_CHARSET)
extern const char *locale_charset (void);
#endif


                                                     ;

                      
                      	/* value of MB_CUR_MAX for current locale (LC_CTYPE) */
                           

                                 	/* single-quote output of $"..." */

/* The current locale when the program begins */
                            

/* tracks the value of LC_ALL; used to override values for other locale
   categories */
                    

/* tracks the value of LC_ALL; used to provide defaults for locale
   categories */
                  

/* Called to reset all of the locale variables to their appropriate values
   if (and only if) LC_ALL has not been assigned a value. */
                                    

                                    
                                  

/* stage 6 (DESIGN.md 6, non-reentrant libc row): non-reentrant libc
   functions replaced by explicit forms on the instance's locale_t, with a
   lazily-made C locale for calls before sh_setlocale has run. */
locale_t
Bash::sh_c_locale (void)
{
  if (sh_locale_c == (locale_t)0)
    sh_locale_c = newlocale (LC_ALL_MASK, "C", (locale_t)0);
  return sh_locale_c;
}

const char *
Bash::sh_codeset (void)
{
#if HAVE_LANGINFO_CODESET
  return nl_langinfo_l (CODESET, sh_locale ? sh_locale : sh_c_locale ());
#else
  return "C";
#endif
}

char *
Bash::sh_strerror (int err)
{
  return strerror_l (err, sh_locale ? sh_locale : sh_c_locale ());
}

size_t
Bash::sh_mbstowcs (wchar_t *pwcs, const char *s, size_t n)
{
  mbstate_t st;
  const char *src = s;

  memset (&st, 0, sizeof st);
  return mbsrtowcs (pwcs, &src, n, &st);
}

int
Bash::sh_wctomb (char *s, wchar_t wc)
{
  mbstate_t st;
  size_t r;

  memset (&st, 0, sizeof st);
  r = wcrtomb (s, wc, &st);
  return (r == (size_t)-1) ? -1 : (int)r;
}

/* mblen (NULL, 0) reported whether the encoding is state-dependent; it has
   no reentrant form, and locale_shiftstates is not read anywhere in the
   shell, so record 0 (the encodings used are stateless). */
int
Bash::sh_encoding_stateful (void)
{
  return 0;
}

/* Set the value of default_locale and make the current locale the
   system default locale.  This should be called very early in main(). */
void
Bash::set_default_locale (void)
{
#if defined (HAVE_SETLOCALE)
  default_locale = sh_setlocale (LC_ALL, "");
  if (default_locale)
    default_locale = savestring (default_locale);
  else
    /* the launch locale is not available: the instance stays in the C
       locale, which gives sh_locale a valid object for nl_langinfo_l,
       strerror_l and the strftime helpers */
    sh_setlocale (LC_ALL, "C");
#else
  default_locale = savestring ("C");
#endif /* HAVE_SETLOCALE */

  locale_mb_cur_max = MB_CUR_MAX;
  locale_utf8locale = locale_isutf8 (default_locale);
#if defined (HANDLE_MULTIBYTE)
  locale_shiftstates = sh_encoding_stateful ();
#else
  locale_shiftstates = 0;
#endif
}

/* Set default values for LC_CTYPE, LC_COLLATE, LC_MESSAGES, LC_NUMERIC and
   LC_TIME if they are not specified in the environment, but LC_ALL is.  This
   should be called from main() after parsing the environment. */
void
Bash::set_default_locale_vars (void)
{
  char *val;

#if defined (HAVE_SETLOCALE)

#  if defined (LC_CTYPE)
  val = get_string_value ("LC_CTYPE");
  if (val == 0 && lc_all && *lc_all)
    {
      sh_setlocale (LC_CTYPE, lc_all);
      locale_mb_cur_max = MB_CUR_MAX;
      locale_utf8locale = locale_isutf8 (lc_all);
      locale_setblanks ();

#    if defined (HANDLE_MULTIBYTE)
      locale_shiftstates = sh_encoding_stateful ();
#    else
      locale_shiftstates = 0;
#    endif

      u32reset ();
    }
#  endif

#  if defined (LC_COLLATE)
  val = get_string_value ("LC_COLLATE");
  if (val == 0 && lc_all && *lc_all)
    sh_setlocale (LC_COLLATE, lc_all);
#  endif /* LC_COLLATE */

#  if defined (LC_MESSAGES)
  val = get_string_value ("LC_MESSAGES");
  if (val == 0 && lc_all && *lc_all)
    sh_setlocale (LC_MESSAGES, lc_all);
#  endif /* LC_MESSAGES */

#  if defined (LC_NUMERIC)
  val = get_string_value ("LC_NUMERIC");
  if (val == 0 && lc_all && *lc_all)
    sh_setlocale (LC_NUMERIC, lc_all);
#  endif /* LC_NUMERIC */

#  if defined (LC_TIME)
  val = get_string_value ("LC_TIME");
  if (val == 0 && lc_all && *lc_all)
    sh_setlocale (LC_TIME, lc_all);
#  endif /* LC_TIME */

#endif /* HAVE_SETLOCALE */

}

/* Set one of the locale categories (specified by VAR) to VALUE.  Returns 1
  if successful, 0 otherwise. */
int
Bash::set_locale_var (const char *var, const char *value)
{
  int r;
  char *x;

  x = (char *)"";
  errno = 0;
  /* var[0] == 'L' && var[1] == 'C' && var[2] == '_' */

  if (var[3] == 'A')			/* LC_ALL */
    {
      FREE (lc_all);
      if (value)
	lc_all = savestring (value);
      else
	{
	  lc_all = (char *)xmalloc (1);
	  lc_all[0] = '\0';
	}
#if defined (HAVE_SETLOCALE)
      r = *lc_all ? ((x = sh_setlocale (LC_ALL, lc_all)) != 0) : reset_locale_vars ();
      if (x == 0)
	{
	  if (errno == 0)
	    internal_warning ("setlocale: LC_ALL: %s (%s)", _("cannot change locale"), lc_all);
	  else
	    internal_warning ("setlocale: LC_ALL: %s (%s): %s", _("cannot change locale"), lc_all, sh_strerror (errno));
	}
      locale_mb_cur_max = MB_CUR_MAX;
      /* if LC_ALL == "", reset_locale_vars has already called this */
      if (*lc_all && x)
	locale_utf8locale = locale_isutf8 (lc_all);
      locale_setblanks ();
#  if defined (HANDLE_MULTIBYTE)
      locale_shiftstates = sh_encoding_stateful ();
#  else
      locale_shiftstates = 0;
#  endif
      u32reset ();
      return r;
#else
      return (1);
#endif
    }

#if defined (HAVE_SETLOCALE)
  else if (var[3] == 'C' && var[4] == 'T')	/* LC_CTYPE */
    {
#  if defined (LC_CTYPE)
      if (lc_all == 0 || *lc_all == '\0')
	{
	  x = sh_setlocale (LC_CTYPE, get_locale_var ("LC_CTYPE"));
	  locale_mb_cur_max = MB_CUR_MAX;
	  /* if setlocale() returns NULL, the locale is not changed */
	  if (x)
	    locale_utf8locale = locale_isutf8 (x);
	  locale_setblanks ();
#if defined (HANDLE_MULTIBYTE)
	  locale_shiftstates = sh_encoding_stateful ();
#else
	  locale_shiftstates = 0;
#endif
	  u32reset ();
	}
#  endif
    }
  else if (var[3] == 'C' && var[4] == 'O')	/* LC_COLLATE */
    {
#  if defined (LC_COLLATE)
      if (lc_all == 0 || *lc_all == '\0')
	x = sh_setlocale (LC_COLLATE, get_locale_var ("LC_COLLATE"));
#  endif /* LC_COLLATE */
    }
  else if (var[3] == 'M' && var[4] == 'E')	/* LC_MESSAGES */
    {
#  if defined (LC_MESSAGES)
      if (lc_all == 0 || *lc_all == '\0')
	x = sh_setlocale (LC_MESSAGES, get_locale_var ("LC_MESSAGES"));
#  endif /* LC_MESSAGES */
    }
  else if (var[3] == 'N' && var[4] == 'U')	/* LC_NUMERIC */
    {
#  if defined (LC_NUMERIC)
      if (lc_all == 0 || *lc_all == '\0')
	x = sh_setlocale (LC_NUMERIC, get_locale_var ("LC_NUMERIC"));
#  endif /* LC_NUMERIC */
    }
  else if (var[3] == 'T' && var[4] == 'I')	/* LC_TIME */
    {
#  if defined (LC_TIME)
      if (lc_all == 0 || *lc_all == '\0')
	x = sh_setlocale (LC_TIME, get_locale_var ("LC_TIME"));
#  endif /* LC_TIME */
    }
#endif /* HAVE_SETLOCALE */
  
  if (x == 0)
    {
      if (errno == 0)
	internal_warning("setlocale: %s: %s (%s)", var, _("cannot change locale"), get_locale_var (var));
      else
	internal_warning("setlocale: %s: %s (%s): %s", var, _("cannot change locale"), get_locale_var (var), sh_strerror (errno));
    }

  return (x != 0);
}

/* Called when LANG is assigned a value.  Tracks value in `lang'.  Calls
   reset_locale_vars() to reset any default values if LC_ALL is unset or
   null. */
int
Bash::set_lang (const char *var, const char *value)
{
  FREE (lang);
  if (value)
    lang = savestring (value);
  else
    {
      lang = (char *)xmalloc (1);
      lang[0] = '\0';
    }

  return ((lc_all == 0 || *lc_all == 0) ? reset_locale_vars () : 0);
}

/* Set default values for LANG and LC_ALL.  Default values for all other
   locale-related variables depend on these. */
void
Bash::set_default_lang (void)
{
  char *v;

  v = get_string_value ("LC_ALL");
  set_locale_var ("LC_ALL", v);

  v = get_string_value ("LANG");
  set_lang ("LANG", v);
}

/* Get the value of one of the locale variables (LC_MESSAGES, LC_CTYPE).
   The precedence is as POSIX.2 specifies:  LC_ALL has precedence over
   the specific locale variables, and LANG, if set, is used as the default. */
char *
Bash::get_locale_var (const char *var)
{
  char *locale;

  locale = lc_all;

  if (locale == 0 || *locale == 0)
    locale = get_string_value (var);	/* XXX - no mem leak */
  if (locale == 0 || *locale == 0)
    locale = lang;
  if (locale == 0 || *locale == 0)
#if 0
    locale = default_locale;	/* system-dependent; not really portable.  should it be "C"? */
#else
    locale = (char *)"";
#endif
  return (locale);
}

/* Called to reset all of the locale variables to their appropriate values
   if (and only if) LC_ALL has not been assigned a value.  DO NOT CALL THIS
   IF LC_ALL HAS BEEN ASSIGNED A VALUE. */
       int
Bash::reset_locale_vars (void)
{
  char *t, *x;
  int retval;

#if defined (HAVE_SETLOCALE)
  if (lang == 0 || *lang == '\0')
    maybe_make_export_env ();		/* trust that this will change environment for setlocale */
  if (sh_setlocale (LC_ALL, lang ? lang : "") == 0)
    return 0;

  retval = 1;
  x = 0;
#  if defined (LC_CTYPE)
  x = sh_setlocale (LC_CTYPE, get_locale_var ("LC_CTYPE"));
  if (x == 0)
    retval = 0;
#  endif
#  if defined (LC_COLLATE)
  t = sh_setlocale (LC_COLLATE, get_locale_var ("LC_COLLATE"));
  if (t == 0)
    retval = 0;
#  endif
#  if defined (LC_MESSAGES)
  t = sh_setlocale (LC_MESSAGES, get_locale_var ("LC_MESSAGES"));
  if (t == 0)
    retval = 0;
#  endif
#  if defined (LC_NUMERIC)
  t = sh_setlocale (LC_NUMERIC, get_locale_var ("LC_NUMERIC"));
  if (t == 0)
    retval = 0;
#  endif
#  if defined (LC_TIME)
  t = sh_setlocale (LC_TIME, get_locale_var ("LC_TIME"));
  if (t == 0)
    retval = 0;
#  endif

  locale_mb_cur_max = MB_CUR_MAX;
  if (x)
    locale_utf8locale = locale_isutf8 (x);
  locale_setblanks ();  
#  if defined (HANDLE_MULTIBYTE)
  locale_shiftstates = sh_encoding_stateful ();
#  else
  locale_shiftstates = 0;
#  endif
  u32reset ();
#endif
  return retval;
}

#if defined (TRANSLATABLE_STRINGS)
/* $"..." strings are not translated (there is no Native Language Support):
   return a copy of STRING, LEN bytes long, and its length in LENP. */
       char *
Bash::localetrans (const char *string, int len, size_t *lenp)
{
  char *t;

  /* Don't try to translate null strings. */
  if (string == 0 || *string == 0)
    {
      if (lenp)
	*lenp = 0;
      return ((char *)NULL);
    }

  t = (char *)xmalloc (len + 1);
  strcpy (t, string);
  if (lenp)
    *lenp = len;
  return (t);
}

/* Change a bash string into a string suitable for inclusion in a `po' file.
   This backslash-escapes `"' and `\' and changes newlines into \\\n"\n". */
char *
Bash::mk_msgstr (char *string, int *foundnlp)
{
   int c, len;
  char *result, *r, *s;

  for (len = 0, s = string; s && *s; s++)
    {
      len++;
      if (*s == '"' || *s == '\\')
	len++;
      else if (*s == '\n')
	len += 5;
    }
  
  r = result = (char *)xmalloc (len + 3);
  *r++ = '"';

  for (s = string; s && (c = *s); s++)
    {
      if (c == '\n')	/* <NL> -> \n"<NL>" */
	{
	  *r++ = '\\';
	  *r++ = 'n';
	  *r++ = '"';
	  *r++ = '\n';
	  *r++ = '"';
	  if (foundnlp)
	    *foundnlp = 1;
	  continue;
	}
      if (c == '"' || c == '\\')
	*r++ = '\\';
      *r++ = c;
    }

  *r++ = '"';
  *r++ = '\0';

  return result;
}

/* $"..." -- the portion of STRING between START and END, untranslated.  The caller will take care of leaving the quotes intact.
   The string will be left without the leading `$' by the caller.
   If translation is performed, the translated string will be double-quoted
   by the caller.  The length of the translated string is returned in LENP,
   if non-null. */
char *
Bash::locale_expand (const char *string, int start, int end, int lineno, size_t *lenp)
{
  int tlen, foundnl;
  char *temp, *t, *t2;
  size_t len;

  temp = (char *)xmalloc (end - start + 1);
  for (tlen = 0, len = start; len < end; )
    temp[tlen++] = string[len++];
  temp[tlen] = '\0';

  /* If we're just dumping translatable strings, don't do anything with the
     string itself, but if we're dumping in `po' file format, convert it into
     a form more palatable to gettext(3) and friends by quoting `"' and `\'
     with backslashes and converting <NL> into `\n"<NL>"'.  If we find a
     newline in TEMP, we first output a `msgid ""' line and then the
     translated string; otherwise we output the `msgid' and translated
     string all on one line. */
  if (dump_translatable_strings)
    {
      if (dump_po_strings)
	{
	  foundnl = 0;
	  t = mk_msgstr (temp, &foundnl);
	  t2 = (char *)(foundnl ? "\"\"\n" : "");

	  fprintf (sh_stdout, "#: %s:%d\nmsgid %s%s\nmsgstr \"\"\n",
			yy_input_name (), lineno, t2, t);
	  free (t);
	}
      else
	fprintf (sh_stdout, "\"%s\"\n", temp);

      if (lenp)
	*lenp = tlen;
      return (temp);
    }
  else if (*temp)
    {
      t = localetrans (temp, tlen, &len);
      free (temp);
      if (lenp)
	*lenp = len;
      return (t);
    }
  else
    {
      if (lenp)
	*lenp = 0;
      return (temp);
    }
}
#endif

/* Is character C in the [:blank:] class in the current locale? Work around
   systems like macOS that treat some characters 0x80-0xff as blanks even in
   a UTF-8 locale where they are multibyte characters. */
#define locale_isblank(c) \
  ((locale_utf8locale == 0 || ((c) & 0x80) == 0) && isblank ((unsigned char)(c)))

/* Set every character in the <blank> character class to be a shell break
   character for the lexical analyzer when the locale changes. */
       void
Bash::locale_setblanks (void)
{
  int x;

  for (x = 0; x < sh_syntabsiz; x++)
    {
      if (locale_isblank (x))
	sh_syntaxtab[x] |= CSHBRK|CBLANK;
      else if (member (x, shell_break_chars))
	{
	  sh_syntaxtab[x] |= CSHBRK;
	  sh_syntaxtab[x] &= ~CBLANK;
	}
      else
	sh_syntaxtab[x] &= ~(CSHBRK|CBLANK);
    }
}

/* Parse a locale specification
     language[_territory][.codeset][@modifier][+special][,[sponsor][_revision]]
   and return TRUE if the codeset is UTF-8 or utf8 */
       int
Bash::locale_isutf8 (char *lspec)
{
#if HAVE_LOCALE_CHARSET
  const char *cp;
#else
  char *cp, *encoding;
#endif

#if HAVE_LANGINFO_CODESET
  {
    const char *cs = sh_codeset ();
    return (STREQ (cs, "UTF-8") || STREQ (cs, "utf8"));
  }
#elif HAVE_LOCALE_CHARSET
  /* gettext claims this is superior to nl_langinfo on macOS */
  cp = locale_charset ();
  return (STREQ (cp, "UTF-8") || STREQ (cp, "utf8"));
#else
  /* Take a shot */
  for (cp = lspec; *cp && *cp != '@' && *cp != '+' && *cp != ','; cp++)
    {
      if (*cp == '.')
	{
	  for (encoding = ++cp; *cp && *cp != '@' && *cp != '+' && *cp != ','; cp++)
	    ;
	  /* The encoding (codeset) is the substring between encoding and cp */
	  if ((cp - encoding == 5 && STREQN (encoding, "UTF-8", 5)) ||
	      (cp - encoding == 4 && STREQN (encoding, "utf8", 4)))
	    return 1;
	  else
	    return 0;
	}
    }
  return 0;
#endif
}

#if defined (HAVE_LOCALECONV)
int
Bash::locale_decpoint (void)
{
  const char *dp;

  dp = nl_langinfo_l (RADIXCHAR, sh_locale ? sh_locale : sh_c_locale ());
  return (dp && dp[0]) ? dp[0] : '.';
}
#else
#  undef locale_decpoint
int
locale_decpoint (void)
{
  return '.';
}
#endif

/* stage 8: locale_utf8locale is a member of Bash (bash_class.h) */

/* stage 6 (DESIGN.md 6, locale row): the instance's locale via
   newlocale/uselocale (the thread's locale; one thread per instance).  A
   small emulation of setlocale for the shell's uses: succeed/fail, and the
   name kept for locale_isutf8 and error messages.  "" means the instance's
   own LC_ALL / category / LANG values (from the shell variables, or from
   the launch environment before they exist), never the host's environ. */
const char *
Bash::sh_env_lookup (const char *name)
{
  SHELL_VAR *v;

  if (shell_variables)
    {
      v = find_variable ((char *)name);
      if (v && value_cell (v) && *value_cell (v))
	return (value_cell (v));
    }
  if (sh_launch_env)
    {
      int i;
      size_t len = strlen (name);
      for (i = 0; sh_launch_env[i]; i++)
	if (STREQN (sh_launch_env[i], name, len) && sh_launch_env[i][len] == '=' && sh_launch_env[i][len + 1])
	  return (sh_launch_env[i] + len + 1);
    }
  return ((const char *)NULL);
}

static const char *
sh_locale_cat_var (int category)
{
  switch (category)
    {
#if defined (LC_CTYPE)
    case LC_CTYPE: return "LC_CTYPE";
#endif
#if defined (LC_COLLATE)
    case LC_COLLATE: return "LC_COLLATE";
#endif
#if defined (LC_MESSAGES)
    case LC_MESSAGES: return "LC_MESSAGES";
#endif
#if defined (LC_NUMERIC)
    case LC_NUMERIC: return "LC_NUMERIC";
#endif
#if defined (LC_TIME)
    case LC_TIME: return "LC_TIME";
#endif
    default: return (const char *)NULL;
    }
}

char *
Bash::sh_setlocale (int category, const char *name)
{
  locale_t loc, base;
  const char *use = name;
  int mask;
  const char *v;

  if (name == (const char *)NULL)
    return ((char *)NULL);
  if (*name == '\0')
    {
      /* the instance's own defaults */
      if (category != LC_ALL)
	{
	  const char *cv = sh_locale_cat_var (category);
	  use = (cv && (v = sh_env_lookup ("LC_ALL"))) ? v : (const char *)NULL;
	  if (use == NULL && cv)
	    use = sh_env_lookup (cv);
	  if (use == NULL)
	    use = sh_env_lookup ("LANG");
	}
      else
	{
	  use = sh_env_lookup ("LC_ALL");
	  if (use == NULL)
	    use = sh_env_lookup ("LANG");
	}
      if (use == NULL || *use == '\0')
	use = "C";
    }

  if (category == LC_ALL)
    mask = LC_ALL_MASK;
  else switch (category)
    {
#if defined (LC_CTYPE)
    case LC_CTYPE: mask = LC_CTYPE_MASK; break;
#endif
#if defined (LC_COLLATE)
    case LC_COLLATE: mask = LC_COLLATE_MASK; break;
#endif
#if defined (LC_MESSAGES)
    case LC_MESSAGES: mask = LC_MESSAGES_MASK; break;
#endif
#if defined (LC_NUMERIC)
    case LC_NUMERIC: mask = LC_NUMERIC_MASK; break;
#endif
#if defined (LC_TIME)
    case LC_TIME: mask = LC_TIME_MASK; break;
#endif
    default:
      errno = EINVAL;
      return ((char *)NULL);
    }

  base = sh_locale;
  if (base == (locale_t)0 && mask != LC_ALL_MASK)
    base = newlocale (LC_ALL_MASK, "C", (locale_t)0);
  loc = newlocale (mask, use, base);
  if (loc == (locale_t)0)
    {
      if (base != (locale_t)0 && base != sh_locale)
	freelocale (base);
      return ((char *)NULL);
    }
  /* the previous locale object is kept (not freelocale'd): a locale built
     on another base may share its data, and freeing it there was a crash;
     locales change rarely, and stage 8's API can release them at destroy */
  sh_locale = loc;
  uselocale (loc);
  return ((char *)use);
}
