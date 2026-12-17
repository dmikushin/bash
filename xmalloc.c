/* xmalloc.c -- safe versions of malloc and realloc */

/* Copyright (C) 1991-2016,2023-2024 Free Software Foundation, Inc.

   This file is part of GNU Bash, the GNU Bourne Again SHell.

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

#if defined (HAVE_CONFIG_H)
#include "bash_class.h"
#endif

#include "bashtypes.h"
#include <stdio.h>

#if defined (HAVE_UNISTD_H)
#  include <unistd.h>
#endif

#include "bashansi.h"
#include <stdckdint.h>

#include "error.h"

#include "bashintl.h"

#if !defined (PTR_T)
#  define PTR_T void *
#endif /* !PTR_T */

/* **************************************************************** */
/*								    */
/*		   Memory Allocation and Deallocation.		    */
/*								    */
/* **************************************************************** */

       void
Bash::allocerr (const char *func, size_t bytes)
{
      fatal_error (_("%s: cannot allocate %lu bytes"), func, (unsigned long)bytes);
}

/* Return a pointer to free()able block of memory large enough
   to hold BYTES number of bytes.  If the memory cannot be allocated,
   print an error message and abort. */
PTR_T
Bash::xmalloc (size_t bytes)
{
  PTR_T temp;

#if defined (DEBUG)
  if (bytes == 0)
    internal_warning("xmalloc: size argument is 0");
#endif

  temp = malloc (bytes);

  if (temp == 0)
    allocerr ("xmalloc", bytes);

  return (temp);
}

PTR_T
Bash::xrealloc (PTR_T pointer, size_t bytes)
{
  PTR_T temp;

#if defined (DEBUG)
  if (bytes == 0)
    internal_warning("xrealloc: size argument is 0");
#endif

  temp = pointer ? realloc (pointer, bytes) : malloc (bytes);

  if (temp == 0)
    allocerr ("xrealloc", bytes);

  return (temp);
}

/* Reallocate the storage addressed by POINTER so that it is of
   size NMEMB*SIZE, preserving contents like realloc does.
   If POINTER is null, allocate new storage.  This is like
   glibc reallocarray except that it never returns a null pointer;
   if storage is exhausted it reports an error and exits. */
PTR_T
Bash::xreallocarray (PTR_T ptr, size_t nmemb, size_t size)
{
  size_t nbytes;

  if (ckd_mul (&nbytes, nmemb, size))
    allocerr ("xreallocarray", (size_t)-1);
	        
  return xrealloc (ptr, nbytes);
}

/* Use this as the function to call when adding unwind protects so we
   don't need to know what free() returns. */
void
Bash::xfree (PTR_T string)
{
  if (string)
    free (string);
}

