#include "../include/kipc_session.h"
#include "../include/kipc_internal.h"
#include "../include/kipc_mailbox.h"

#include <linux/list.h>
#include <linux/string.h>
#include <linux/slab.h>

//#define LIST_HEAD(name) struct list_head name = LIST_HEAD_INIT(name)
static LIST_HEAD(opened_sessions);


/*******************************************************************************/
struct kipc_session *kipc_create_session(void)
/*******************************************************************************/
{
	struct kipc_session *session = kzalloc(sizeof(*session), GFP_KERNEL);

	if(!session)
	{
		pr_err("KIPC: Error allocating memory for new session\n");
		return NULL;
	}

	/* Init session */
	session->pid = current->pid;
	session->registered = false;
	session->mailbox = NULL;
	INIT_LIST_HEAD(&session->link);

	list_add(&session->link, &opened_sessions);

	pr_info("KIPC: Session created\n");
	return session;

} /* kipc_create_session */


/*******************************************************************************/
int kipc_destroy_session(struct kipc_session *session)
/*******************************************************************************/
{

	if(!session)
		return SUCCESS;

	if(session->registered)
		kipc_unregister_session(session);

	list_del(&session->link);
	kfree(session);

	pr_info("KIPC: Session destroyed\n");
	return SUCCESS;

} /* kipc_destroy_session */


/*******************************************************************************/
int kipc_register_session(struct kipc_session *session, char username[MAX_LEN_USRNAME])
/*******************************************************************************/
{

	if(session->registered){
		pr_err("KIPC: Session already registered as %s\n", session->username);
		return FAILURE;
	}

	strscpy(session->username, username, MAX_LEN_USRNAME);
	session->registered = true;

	session->mailbox = kipc_create_mailbox();

	pr_info("KIPC: Session registered as %s\n", session->username);
	return SUCCESS;

} /* kipc_register_session */


/*******************************************************************************/
int kipc_unregister_session(struct kipc_session *session)
/*******************************************************************************/
{

	if(!(session->registered)){
		pr_warn("KIPC: Session not registered\n");
		return SUCCESS;
	}
	
	char aux[MAX_LEN_USRNAME];
	strscpy(aux, session->username, MAX_LEN_USRNAME);
	memset(session->username, 0, sizeof(session->username));

	session->registered = false;

	kipc_destroy_mailbox(session->mailbox);


	pr_info("KIPC: Session %s unregistered\n", aux);
	return SUCCESS;

} /* kipc_unregister_session */


/*******************************************************************************/
struct kipc_session * kipc_find_session(char username[MAX_LEN_USRNAME])
/*******************************************************************************/
{

	struct kipc_session *isession;

	list_for_each_entry(isession, &opened_sessions, link){
		if(strcmp(isession->username, username) == 0)
			return isession;	
	}

	return NULL;

} /* kipc_find_session */

