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

	mutex_init(&mbox->lock);

	pr_info("KIPC: Mailbox created\n");
	return mbox;

} /* kipc_create_mailbox */


/*******************************************************************************/
int kipc_destroy_mailbox(struct kipc_mailbox *mbox)
/*******************************************************************************/
{

	if(!mbox)
		return SUCCESS;

	mutex_destroy(&mbox->lock);

	list_del(&mbox->messages);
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

	list_add_tail(&msg->link, &dest->mailbox->messages);
	dest->mailbox->message_count++;

	mutex_unlock(&dest->mailbox->lock);


	pr_info("KIPC: Message sent from %s to %s with total of %zu bytes\n", msg->src, msg->dest, msg->length);
	return SUCCESS;

} /* kipc_send_message */


/*****************************************************************************/
struct kipc_message *kipc_read_message(struct kipc_session *session)
/*****************************************************************************/
{

    if (!session) return ERR_PTR(-EINVAL);

    struct kipc_message *msg;

    mutex_lock(&session->mailbox->lock);

    if (kipc_is_mailbox_empty(session->mailbox)) {
        mutex_unlock(&session->mailbox->lock);
        return ERR_PTR(-EAGAIN);
    }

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


