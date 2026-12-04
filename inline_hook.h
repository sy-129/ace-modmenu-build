#ifndef INLINE_HOOK_H
#define INLINE_HOOK_H
#include <stdbool.h>
bool hook_install(void *target, void *replacement, void **orig_out);
bool patch_ret(void *target);
bool hook_check_head(void *target);
#endif
