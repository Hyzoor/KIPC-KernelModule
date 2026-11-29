#ifndef KIPC_IOCTL_H
#define KIPC_IOCTL_H

#include <linux/ioctl.h>

#define MAX_LEN_USRNAME 32

#define KIPC_MAGIC 'K'
#define KIPC_REGISTER		_IOW(KIPC_MAGIC, 1, char[MAX_LEN_USRNAME])
#define KIPC_UNREGISTER		_IO(KIPC_MAGIC, 2)





struct kipc_user_message {
	char dest[MAX_LEN_USRNAME];
	char data[256];
};


#endif
