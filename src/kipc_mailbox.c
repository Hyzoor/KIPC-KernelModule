#include "../include/kipc_mailbox.h"
#include "../include/kipc_internal.h"
#include "../include/kipc_session.h"

#include <linux/slab.h>
#include <linux/uaccess.h>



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

	pr_info("KIPC: Mailbox created\n");
	return mbox;

} /* kipc_create_mailbox */


/*******************************************************************************/
int kipc_destroy_mailbox(struct kipc_mailbox *pmbox)
/*******************************************************************************/
{

	if(!pmbox)
		return SUCCESS;

	list_del(&pmbox->messages);
	kfree(pmbox);

	pr_info("KIPC: Mailbox destroyed\n");
	return SUCCESS;

} /* kipc_destroy_mailbox */


/*******************************************************************************/
int kipc_send_message(struct kipc_session *dest, struct kipc_session *src, void *data, size_t length)
/*******************************************************************************/
{
	
	struct kipc_message *msg = kzalloc(sizeof(*msg), GFP_KERNEL);
	
	if(!msg)
		return -ENOMEM;
	
	msg->data = kzalloc(length, GFP_KERNEL);

	if(!msg->data)
	{
		kfree(msg);
		return -ENOMEM;
	}

	strscpy(msg->dest, dest->username, sizeof(msg->dest));
	strscpy(msg->src, src->username, sizeof(msg->src));
	memcpy(msg->data, data, length);
	msg->length = length;


	INIT_LIST_HEAD(&msg->link);
	list_add_tail(&msg->link, &dest->mailbox->messages);
	dest->mailbox->message_count++;

	pr_info("KIPC: Message sent from %s to %s with total of %zu bytes\n", msg->src, msg->dest, msg->length);
	return SUCCESS;

} /* kipc_send_message */


/*******************************************************************************/
size_t kipc_read_message(struct kipc_session *session, void **buf)
/*******************************************************************************/
{
	if(!session) return -EINVAL;
	if(kipc_is_mailbox_empty(session->mailbox) == true) return -EAGAIN;

	struct kipc_message *msg = list_first_entry(&session->mailbox->messages, struct kipc_message, link);
	
	*buf = kzalloc(msg->length, GFP_KERNEL);

	if(!*buf)
		return -ENOMEM;

	memcpy(*buf, msg->data, msg->length);

	size_t len = msg->length;
	pr_info("KIPC: Session %s reading message from %s with total of %zu bytes\n", session->username, msg->src, msg->length);

	session->mailbox->message_count--;
	list_del(&msg->link);
	kfree(msg->data);
	kfree(msg);

	return len;

} /* kipc_read_message */


/*******************************************************************************/
bool kipc_is_mailbox_empty(struct kipc_mailbox *pmbox)
/*******************************************************************************/
{
	if(!pmbox) return true;
	return (pmbox->message_count == 0) ? true : false;

} /* kipc_is_mailbox_empty */












