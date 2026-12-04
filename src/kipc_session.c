#include "../include/kipc_session.h"
#include "../include/kipc_internal.h"
#include "../include/kipc_mailbox.h"

#include <linux/list.h>
#include <linux/string.h>
#include <linux/slab.h>


//#define LIST_HEAD(name) struct list_head name = LIST_HEAD_INIT(name)
//#define DEFINE_MUTEX(name) struct mutex name = __MUTEX_INITIALIZER(name);

static LIST_HEAD(registered_sessions);
static DEFINE_MUTEX(session_list_lock);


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

	kfree(session);

	pr_info("KIPC: Session destroyed\n");
	return SUCCESS;

} /* kipc_destroy_session */


/*******************************************************************************/
int kipc_register_session(struct kipc_session *session, char username[MAX_LEN_USRNAME])
/*******************************************************************************/
{

	int ret;
	mutex_lock(&session_list_lock);

	if(session->registered)
	{
		pr_err("KIPC: Session already registered as %s\n", session->username);
		goto unlock;
	}

	if(kipc_username_already_registered(username))
	{
		pr_err("KIPC: Username already being used from another client\n");
		ret = -EINVAL;
		goto unlock;
	}

	session->mailbox = kipc_create_mailbox();

	if(!session->mailbox)
	{
		ret = -ENOMEM;
		goto unlock;
	}

	strscpy(session->username, username, MAX_LEN_USRNAME);

	INIT_LIST_HEAD(&session->link);
	list_add(&session->link, &registered_sessions);

	session->registered = true;
	pr_info("KIPC: Session registered as %s\n", session->username);

unlock:
	mutex_unlock(&session_list_lock);
	return ret ? ret : SUCCESS;

} /* kipc_register_session */


/*******************************************************************************/
int kipc_unregister_session(struct kipc_session *session)
/*******************************************************************************/
{

	char aux[MAX_LEN_USRNAME];

	mutex_lock(&session_list_lock);

	if(!(session->registered))
		return SUCCESS;
	
	strscpy(aux, session->username, MAX_LEN_USRNAME);
	memset(session->username, 0, sizeof(session->username));

	session->registered = false;

	list_del(&session->link);
	kipc_destroy_mailbox(session->mailbox);

	mutex_unlock(&session_list_lock);

	pr_info("KIPC: Session %s unregistered\n", aux);
	return SUCCESS;

} /* kipc_unregister_session */


/*******************************************************************************/
struct kipc_session * kipc_find_session(char username[MAX_LEN_USRNAME])
/*******************************************************************************/
{

	struct kipc_session *isession = NULL;

	mutex_lock(&session_list_lock);

	list_for_each_entry(isession, &registered_sessions, link)
	{
		if(strcmp(isession->username, username) == 0)
			goto unlock;
	}

unlock:
	mutex_unlock(&session_list_lock);
	return isession;

} /* kipc_find_session */


/*******************************************************************************/
struct kipc_session * kipc_first_session(void)
/*******************************************************************************/
{

	if(list_empty(&registered_sessions)) 
		return NULL;

	return list_first_entry(&registered_sessions, struct kipc_session, link);

} /* kipc_first_session */


/*******************************************************************************/
struct kipc_session * kipc_next_session(struct kipc_session *session)
/*******************************************************************************/
{
	if(session->link.next == &registered_sessions)
		return NULL;
	
	return list_next_entry(session, link);

} /* kipc_next_session */


/*******************************************************************************/
bool kipc_username_already_registered(char username[MAX_LEN_USRNAME])
/*******************************************************************************/
{
	
	struct kipc_session *isession;	

	list_for_each_entry(isession, &registered_sessions, link)
	{
		if(strcmp(isession->username, username) == 0)
		{
			mutex_unlock(&session_list_lock);
			return true;
		}
	}

	return false;

} /* kipc_username_already_registered */


/*******************************************************************************/
void kipc_lock_sessions(void)
/*******************************************************************************/
{
	mutex_lock(&session_list_lock);

} /* kipc_lock_session */


/*******************************************************************************/
void kipc_unlock_sessions(void)
/*******************************************************************************/
{
	mutex_unlock(&session_list_lock);

} /* kipc_unlock_session */














