// What src/os.c, claudeplugin's one OS file, gives the rest of it.
#ifndef CLAUDEPLUGIN_OS_H
#define CLAUDEPLUGIN_OS_H

#include "base.h"

// Appends the value of this process's environment variable called name to out, as UTF-8 (on
// Windows from the wide environment, each unpaired surrogate as U+FFFD, as Rust's
// to_string_lossy gave it). An unset variable appends nothing.
void claudeplugin_os_getenv(str name, struct buf *out);

#endif
