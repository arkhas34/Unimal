/**
    Copyright (c) 2004 MacroExpressions. All rights reserved.

  \brief string utilities
  \file mxstring.h

    Version control:
	$Date: $
	$Change: $
	$Revision: $
*/

/** \brief concatenates up to len2 characters of str2 to str1
    (A slightly more general thing than strdup() )
   \param str1 - base string
   \param str2 - string to join
   \len2 - max number of characters to join (0=unlimited)
   \return newly allocated joined string
*/
extern char *mx_strjoin(const char *str1, const char *str2, size_t len2);
