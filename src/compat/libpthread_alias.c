/*
 * -lpthread compatibility DSO.
 *
 * pthread lives in libc.so.  A real second implementation would give the
 * process two mutex/thread state sets, so this DSO is only a link target; the
 * symbols resolve from libc.so.
 */

const int __astia_libpthread_alias = 0;
