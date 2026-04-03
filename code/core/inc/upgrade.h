#ifndef _UPGRADE_H_
#define _UPGRADE_H_

#include <stdint.h>
#include <stddef.h>
#include <string.h>

int do_verify(const char *filepath);

int do_apply();


#endif