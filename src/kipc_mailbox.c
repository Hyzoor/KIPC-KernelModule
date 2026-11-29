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
int kipc_send_message(struct kipc_session *dest, struct kipc_session *src, const char __user *usr_data, size_t length)
/*******************************************************************************/
{
	
	struct kipc_message *msg = kzalloc(sizeof(*msg), GFP_KERNEL);
	
	if(!msg)
	{
		pr_err("KIPC: Error allocating memory for new message\n");
		return -ENOMEM;
	}
	
	msg->data = kzalloc(length, GFP_KERNEL);

	if(!msg->data)
	{
		pr_err("KIPC: Error allocating memory for new message data\n");
		kfree(msg);
		return -ENOMEM;
	}

	strscpy(msg->dest, dest->username);
	strscpy(msg->src, src->username);
	

	if(copy_from_user(msg->data, usr_data, length) != 0)
		pr_warn("KIPC: Warning! Did NOT copy all bytes\n");


	INIT_LIST_HEAD(&msg->link);
	list_add_tail(&msg->link, &dest->mailbox->messages);
	dest->mailbox->message_count++;

	pr_info("KIPC Message sent xd\n");
	return SUCCESS;

} /* kipc_send_message */


/*******************************************************************************/
int kipc_receive_message(struct kipc_mailbox *mbox, const char __user *usr_buffer, size_t length)
/*******************************************************************************/
{
	if(!mbox) return -EINVAL;

	if(kipc_is_mailbox_empty(mbox) == true) return -EAGAIN;

	struct kipc_message *msg = list_first_entry(&mbox->messages, struct kipc_message, link);
	
	if(copy_to_user((void*)usr_buffer, msg->data, length) != 0)
		pr_warn("KIPC: Warning! Did NOT copy all bytes\n");
	
	size_t read_bytes = msg->length;
	mbox->message_count--;

	list_del(&msg->link);
	kfree(msg->data);
	kfree(msg);

	return read_bytes;

} /* kipc_read_message */


/*******************************************************************************/
bool kipc_is_mailbox_empty(struct kipc_mailbox *pmbox)
/*******************************************************************************/
{
	return (pmbox->message_count == 0) ? true : false;

} /* kipc_is_mailbox_empty */












