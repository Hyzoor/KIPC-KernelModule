#include "../include/kipc_device.h"
#include "../include/kipc_mailbox.h"
#include "../include/kipc_session.h"
#include "../include/kipc_ioctl.h"
#include "../include/kipc_internal.h"

#include <linux/module.h>
#include <linux/fs.h>
#include <linux/device.h>
#include <linux/types.h>
#include <linux/cdev.h>
#include <linux/errno.h>
#include <linux/types.h>



static int kipc_open(struct inode *, struct file *);
static int kipc_release(struct inode *, struct file *);

static ssize_t kipc_write(struct file *, const char __user *, size_t , loff_t *);
static ssize_t kipc_read(struct file *, char __user *, size_t , loff_t *);

static long kipc_ioctl(struct file *, unsigned int, unsigned long);



/* Informacion del dispositivo */
static dev_t kipc_dev;					// Representa Major y Minor
static struct cdev kipc_cdev;			// Representa el device y permite asociarle las operaciones
static struct class *kipc_class;		// Representa la clase, el tipo de cdev
static struct device *kipc_device;		// Representa el device ?



/* Operaciones del dispositivo */
static struct file_operations kipc_fops = {
	.owner = THIS_MODULE,
	.open = kipc_open,
	.release = kipc_release,
	.unlocked_ioctl = kipc_ioctl,
	.read = kipc_read,
	.write = kipc_write,
};


/*******************************************************************************/
static int kipc_open(struct inode *inode, struct file *file)
/*******************************************************************************/
{

	struct kipc_session *session = NULL;

	session = kipc_create_session();

	if(session == NULL)
		return -ENOMEM;

	file->private_data = session;

	pr_info("KIPC: Device opened\n");
	return SUCCESS;

} /* kipc_open */


/*******************************************************************************/
static int kipc_release(struct inode *inode, struct file *file)
/*******************************************************************************/
{
	struct kipc_session *session = file->private_data;
	kipc_destroy_session(session);
	file->private_data = NULL;

	pr_info("KIPC: Device closed\n");
	return SUCCESS;

} /* kipc_release */




/*******************************************************************************/
static ssize_t kipc_write(struct file *file, const char __user *buffer, size_t length, loff_t *offset)
/*******************************************************************************/
{

	struct kipc_session *src = file->private_data;

	if(!src->registered) return -EINVAL;

	ssize_t ret;
	struct kipc_user_msg usr_msg;

	if(copy_from_user(&usr_msg, buffer, sizeof(usr_msg)))
		return -EFAULT;

	void *kbuf = kzalloc(usr_msg.length, GFP_KERNEL);
	if(!kbuf) return -ENOMEM;

	if(copy_from_user(kbuf, usr_msg.data, usr_msg.length))
	{
		ret = -EFAULT;		
		goto cleanup;
	}
	
	if(strncmp(usr_msg.username, KIPC_DEST_BROADCAST, sizeof(usr_msg.username)) == 0)
	{
		ret = kipc_send_broadcast(src, kbuf, usr_msg.length);
	}
	else
	{
		struct kipc_session *dest = kipc_find_session(usr_msg.username);

		if(dest == NULL)
		{
			ret = -ENOENT;
			goto cleanup;
		}

		ret = kipc_send_message(dest, src, kbuf, usr_msg.length);
	}

cleanup:

	kfree(kbuf);
	return ret;

} /* kipc_write */


/*****************************************************************************/
static ssize_t kipc_read(struct file *file, char __user *buffer, size_t length, loff_t *offset)
/*****************************************************************************/
{
    struct kipc_session *session = file->private_data;

	if(!session->registered) return -EINVAL;


    struct kipc_message *msg;
	struct kipc_user_msg usr_msg;

    ssize_t ret;

    msg = kipc_read_message(session, file->f_flags & O_NONBLOCK);

    if(IS_ERR(msg)) return PTR_ERR(msg);
	
	if(copy_from_user(&usr_msg, (char __user *)buffer, sizeof(usr_msg)) != SUCCESS)
	{
		ret = -EFAULT;
		goto cleanup;
	}

    usr_msg.length = msg->length;
    strscpy(usr_msg.username, msg->src, MAX_LEN_USRNAME);
	
	if(copy_to_user(usr_msg.data, msg->data, msg->length))
	{
		ret = -EFAULT;
        goto cleanup;
	}

    if(copy_to_user(buffer, &usr_msg, sizeof(usr_msg)))
    {
        ret = -EFAULT;
        goto cleanup;
    }

    pr_info("KIPC: Session %s read message from %s (%zu bytes)\n", session->username, msg->src, msg->length);
    ret = SUCCESS;

cleanup:
    kfree(msg->data);
    kfree(msg);
	
    return ret;

} /* kipc_read */


/*******************************************************************************/
static long kipc_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
/*******************************************************************************/
{
	switch(cmd)
	{
		case KIPC_REGISTER:

			char username[MAX_LEN_USRNAME];
			if(copy_from_user(username, (char __user *)arg, MAX_LEN_USRNAME) != SUCCESS)
				pr_err("KIPC: Couldn't register the username correctly\n");

			username[MAX_LEN_USRNAME - 1] = '\0';

			kipc_register_session(file->private_data, username);
			return SUCCESS;

		case KIPC_UNREGISTER:

			kipc_unregister_session(file->private_data);
			return SUCCESS;

		case KIPC_GET_PENDING_COUNT:

			struct kipc_session *s = file->private_data;
			struct kipc_mailbox *mbox = s->mailbox;

			if(!mbox) return -ENOENT;

			if(copy_to_user((size_t __user *)arg, &mbox->message_count, sizeof(size_t)) != SUCCESS)
				pr_err("KIPC: Couldn't get the pending message count\n");

			return SUCCESS;

		default:
			return -EINVAL;
	}

} /* kipc_ioctl */


/*******************************************************************************/
int kipc_device_init(void)
/*******************************************************************************/
{

	// Reservo un numero mayor y menor
	int ret = alloc_chrdev_region(&kipc_dev, 0, 1, "kipc");
	pr_info("KIPC: Minor device number reserved\n");

	if(ret < 0){
		pr_err("KIPC: Error while getting dev number (errno: %d)\n", ret);
		return ret;
	}

	pr_info("KIPC: Reserved number: %d\n", kipc_dev);

	pr_info("KIPC: Init cdev struct\n");
	cdev_init(&kipc_cdev, &kipc_fops);
	kipc_cdev.owner = THIS_MODULE;


	pr_info("KIPC: Registering dev in kernel\n");
	ret = cdev_add(&kipc_cdev, kipc_dev, 1);

	if(ret < 0){
		pr_err("KIPC: Error while registering dev in kernel (errno: %d)\n", ret);
		goto error_unregister;
	}


	pr_info("KIPC: Creating class\n");
	kipc_class = class_create("kipc");

	if(IS_ERR(kipc_class))
	{
		ret = PTR_ERR(kipc_class);
		pr_err("KIPC: Error creating class (errno: %d)\n", ret);
		goto error_cdev;
	}

	pr_info("KIPC: Creating device\n");
	kipc_device = device_create(kipc_class, NULL, kipc_dev, NULL, "kipc");

	if(IS_ERR(kipc_device))
	{
		ret = PTR_ERR(kipc_device);
		pr_err("KIPC: Error creating device (errno: %d)\n", ret);
		goto error_class;
	}

	pr_info("KIPC: Device /dev/kipc registered\n");
	return SUCCESS;

error_class:
	class_destroy(kipc_class);

error_cdev:
	cdev_del(&kipc_cdev);

error_unregister:
	unregister_chrdev_region(kipc_dev, 1);

	return ret;

} /* kipc_device_init */


/*******************************************************************************/
void kipc_device_exit(void)
/*******************************************************************************/
{
	device_destroy(kipc_class, kipc_dev);
	class_destroy(kipc_class);
	cdev_del(&kipc_cdev);
	unregister_chrdev_region(kipc_dev, 1);

	pr_info("KIPC: Device /dev/kipc unregistered\n");

} /* kipc_device_exit */



