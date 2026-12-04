#ifndef KIPC_SESSION_H
#define KIPC_SESSION_H

#include <linux/list.h>
#include "kipc_mailbox.h"


#define MAX_LEN_USRNAME 32

struct kipc_mailbox;

struct kipc_session {

	pid_t pid;
	bool registered;
	char username[MAX_LEN_USRNAME];
	struct list_head link;
	struct kipc_mailbox *mailbox;
};

struct kipc_session *kipc_create_session(void);
int kipc_destroy_session(struct kipc_session*);

int kipc_register_session(struct kipc_session*, char[MAX_LEN_USRNAME]);
int kipc_unregister_session(struct kipc_session*);

struct kipc_session *kipc_find_session(char[MAX_LEN_USRNAME]);

struct kipc_session * kipc_first_session(void);
struct kipc_session * kipc_next_session(struct kipc_session *);

void kipc_lock_sessions(void);
void kipc_unlock_sessions(void);

bool kipc_username_already_registered(char[MAX_LEN_USRNAME]);



#endif
