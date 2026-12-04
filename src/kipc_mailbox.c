#include "../include/kipc_mailbox.h"
#include "../include/kipc_internal.h"
#include "../include/kipc_session.h"

#include <linux/slab.h>
#include <linux/uaccess.h>
#include <linux/mutex.h>



/*******************************************************************************/
struct kipc_mailbox *kipc_create_mailbox(void)
/*******************************************************************************/
{
	
	struct kipc_mailbox *mbox = kzalloc(sizeof(*mbox), GFP_KERNEL);

	if(!mbox)
	{
		pr_err("KIPC: Error allocating memory for new mailbox\n");
		return NULL;
	}

	mbox->message_count = 0;	
	INIT_LIST_HEAD(&mbox->messages);
	init_waitqueue_head(&mbox->waitq);
	mutex_init(&mbox->lock);

	pr_info("KIPC: Mailbox created\n");
	return mbox;

} /* kipc_create_mailbox */


/*******************************************************************************/
int kipc_destroy_mailbox(struct kipc_mailbox *mbox)
/*******************************************************************************/
{

	struct kipc_message *tmp;
	struct kipc_message *msg;


	if(!mbox)
		return SUCCESS;

	mutex_lock(&mbox->lock);

	list_for_each_entry_safe(msg, tmp, &mbox->messages, link)
	{
		list_del(&msg->link);
		kfree(msg->data);
		kfree(msg);
	}

	list_del(&mbox->messages);
	mutex_unlock(&mbox->lock);
	kfree(mbox);

	pr_info("KIPC: Mailbox destroyed\n");
	return SUCCESS;

} /* kipc_destroy_mailbox */


/*******************************************************************************/
int kipc_send_broadcast(struct kipc_session *src, void *data, size_t length)
/*******************************************************************************/
{

	kipc_lock_sessions();
	struct kipc_session *session = kipc_first_session();
	
	while(session){

		if(session != src)
			kipc_send_message(session, src, data, length);
	
		session = kipc_next_session(session);
	}

	kipc_unlock_sessions();
	return SUCCESS;
}

/*******************************************************************************/
int kipc_send_message(struct kipc_session *dest, struct kipc_session *src, void *data, size_t length)
/*******************************************************************************/
{
	
	struct kipc_message *msg = kzalloc(sizeof(*msg), GFP_KERNEL);

	if(!msg) return -ENOMEM;
	
	msg->data = kzalloc(length, GFP_KERNEL);

	if(!msg->data)
	{
		kfree(msg);
		return -ENOMEM;
	}

	INIT_LIST_HEAD(&msg->link);
	strscpy(msg->dest, dest->username, sizeof(msg->dest));
	strscpy(msg->src, src->username, sizeof(msg->src));
	memcpy(msg->data, data, length);
	msg->length = length;

	
	mutex_lock(&dest->mailbox->lock);

	if(dest->mailbox->message_count >= MAX_PENDING_MSGS) {
		mutex_unlock(&dest->mailbox->lock);
		return -ENOSPC;
	}

	list_add_tail(&msg->link, &dest->mailbox->messages);
	wake_up_interruptible(&dest->mailbox->waitq);
	dest->mailbox->message_count++;

	mutex_unlock(&dest->mailbox->lock);

	pr_info("KIPC: Message sent from %s to %s with total of %zu bytes\n", msg->src, msg->dest, msg->length);
	return SUCCESS;

} /* kipc_send_message */


/*****************************************************************************/
struct kipc_message *kipc_read_message(struct kipc_session *session, bool nonblock)
/*****************************************************************************/
{

    if (!session) return ERR_PTR(-EINVAL);

    struct kipc_message *msg;
	int ret;

	if(nonblock){

		if (kipc_is_mailbox_empty(session->mailbox))
			return ERR_PTR(-EAGAIN);
	}
	else {
		ret = wait_event_interruptible(session->mailbox->waitq, !kipc_is_mailbox_empty(session->mailbox));
		if(ret) return ERR_PTR(ret);
	}
	
    mutex_lock(&session->mailbox->lock);

    msg = list_first_entry(&session->mailbox->messages, struct kipc_message, link);

    list_del(&msg->link);
    session->mailbox->message_count--;

    mutex_unlock(&session->mailbox->lock);

    return msg;

} /* kicp_read_message */


/*******************************************************************************/
bool kipc_is_mailbox_empty(struct kipc_mailbox *pmbox)
/*******************************************************************************/
{
	if(!pmbox) return true;
	return (pmbox->message_count == 0) ? true : false;

} /* kipc_is_mailbox_empty */


