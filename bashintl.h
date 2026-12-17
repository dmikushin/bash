/* bashintl.h -- Internationalization functions and defines. */

/* Copyright (C) 1996-2009 Free Software Foundation, Inc.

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

#if !defined (_BASHINTL_H_)
#define _BASHINTL_H_

#if defined (HAVE_LOCALE_H)
#  include <locale.h>
#endif

/* Messages are not translated: the shell is built without Native Language
   Support.  _() and N_() mark them as they always have. */
#define _(msgid)	((char *) (msgid))
#define N_(msgid)	((char *) (msgid))

#define P_(m1, m2, n)	((n) == 1 ? (m1) : (m2))

#if defined (HAVE_SETLOCALE) && !defined (LC_ALL)
#  undef HAVE_SETLOCALE
#endif

#if !defined (HAVE_SETLOCALE)
#  define setlocale(cat, loc)
#endif

#if !defined (HAVE_LOCALE_H) || !defined (HAVE_LOCALECONV)
#  define locale_decpoint()	'.'
#endif

#endif /* !_BASHINTL_H_ */
