#ifndef KIPC_MAILBOX_H
#define KIPC_MAILBOX_H

#include <linux/list.h>
#include <linux/types.h>
#include "../include/kipc_session.h"

#define MAX_LEN_USRNAME 32

struct kipc_session;

struct kipc_mailbox {

	struct list_head messages;
	size_t message_count;
	//wait_queue_head_t read_queue;
};

struct kipc_message {

	struct list_head link;
	char src[MAX_LEN_USRNAME];		
	char dest[MAX_LEN_USRNAME];		
	char *data;
	size_t length;
};


struct kipc_mailbox* kipc_create_mailbox(void);
int kipc_destroy_mailbox(struct kipc_mailbox*);

int kipc_send_message(struct kipc_session *, struct kipc_session *, const char __user *, size_t);
int kipc_receive_message(struct kipc_mailbox *, const char __user *, size_t);

bool kipc_is_mailbox_empty(struct kipc_mailbox *);

#endif
