#ifndef KIPC_MAILBOX_H
#define KIPC_MAILBOX_H

#include <linux/list.h>
#include <linux/types.h>
#include <linux/uaccess.h>
#include <linux/mutex.h>
#include <linux/wait.h>
#include "../include/kipc_session.h"

#define MAX_LEN_USRNAME		32
#define MAX_PENDING_MSGS	100
#define KIPC_DEST_BROADCAST "ALL"

struct kipc_session;

struct kipc_mailbox {

	struct list_head messages;
	size_t message_count;
	struct mutex lock;
	wait_queue_head_t waitq;
};

struct kipc_message {

	struct list_head link;
	char src[MAX_LEN_USRNAME];		
	char dest[MAX_LEN_USRNAME];		
	void *data;
	size_t length;
};

struct kipc_user_msg {

	char username[MAX_LEN_USRNAME];
	size_t length;
	void __user *data;
};

struct kipc_msg_req {

	char dest[MAX_LEN_USRNAME];
	size_t length;
	void __user *data;
};

struct kipc_msg_res {

	char src[MAX_LEN_USRNAME];
	size_t length;
	char data[];
};


struct kipc_mailbox* kipc_create_mailbox(void);
int kipc_destroy_mailbox(struct kipc_mailbox*);

int kipc_send_message(struct kipc_session *, struct kipc_session *, void __user *, size_t);
struct kipc_message *kipc_read_message(struct kipc_session *, bool);

int kipc_send_broadcast(struct kipc_session *, void __user *, size_t);
bool kipc_is_mailbox_empty(struct kipc_mailbox *);


#endif
