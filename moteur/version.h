#ifndef TDF_VERSION_H
# define TDF_VERSION_H

# define TDF_VERSION "3.9.0"
# define TDF_DATE "2026-12-11"
# define TDF_NEW_ACTIFS " 3.6 3.7 3.8 3.9 "
# define TDF_NOEL_AN 2026

# if defined(TDF_PRINTF)
#  define TDF_GAME "printf"
# elif defined(TDF_EXAM)
#  define TDF_GAME "exam"
# else
#  define TDF_GAME "libft"
# endif

#endif
