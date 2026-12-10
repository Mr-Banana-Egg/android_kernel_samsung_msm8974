/* SPDX-License-Identifier: GPL-2.0 WITH Linux-syscall-note */
#ifndef _UAPI_LINUX_PN547_H
#define _UAPI_LINUX_PN547_H

#include <linux/ioctl.h>

#define PN547_MAGIC	0xE9
#define PN547_SET_PWR	_IOW(PN547_MAGIC, 0x01, unsigned int)

#endif
