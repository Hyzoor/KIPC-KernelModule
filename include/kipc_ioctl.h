#ifndef KIPC_IOCTL_H
#define KIPC_IOCTL_H

#include <linux/ioctl.h>

#define KIPC_MAGIC 'K'
#define KIPC_REGISTER		_IOW(KIPC_MAGIC, 1, char[MAX_LEN_USRNAME])
#define KIPC_UNREGISTER		_IO(KIPC_MAGIC, 2)
#define KIPC_GET_PENDING_COUNT	_IOR(KIPC_MAGIC, 3, size_t*)

#endif
