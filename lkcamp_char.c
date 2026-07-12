// SPDX-License-Identifier: GPL-2.0-only
/*
 *  hello.c - A simple char device driver with an in-kernel storage buffer.
 *
 *  Userspace can:
 *    - write() data into the driver  -> stored via copy_from_user()
 *    - read() the stored data back   -> retrieved via copy_to_user()
 */
#define pr_fmt(fmt) KBUILD_MODNAME ": " fmt

#include    <linux/init.h>      /* __init / __exit */
#include    <linux/module.h>    /* module_init / module_exit / MODULE_* */
#include    <linux/fs.h>        /* register_chrdev / file_operations */
#include    <linux/uaccess.h>   /* copy_to_user / copy_from_user */

#define DEVICE_NAME "hello"     /* name shown in /proc/devices */
#define BUF_LEN     1024        /* size of the storage buffer, in bytes */

static int   major;                 /* major number assigned by the kernel */
static char  device_buffer[BUF_LEN];/* the storage buffer itself */
static size_t data_size;            /* number of valid bytes currently stored */

/*
 * Called on read() from userspace.
 * Copies the stored data out to the user, honoring the file offset (*ppos)
 * so that a reader (e.g. cat) eventually sees EOF and stops.
 */
static ssize_t hello_read(struct file *file, char __user *buf, size_t len,
              loff_t *ppos)
{
    /* Nothing left to read: signal end-of-file. */
    if (*ppos >= data_size)
        return 0;

    /* Never hand out more than what is actually stored. */
    if (*ppos + len > data_size)
        len = data_size - *ppos;

    /* Push the bytes from kernel space to user space. */
    if (copy_to_user(buf, device_buffer + *ppos, len))
        return -EFAULT;

    *ppos += len;           /* advance the reader's position */
    return len;             /* number of bytes actually read */
}

/*
 * Called on write() from userspace.
 * Replaces the buffer contents with whatever the user sent.
 */
static ssize_t hello_write(struct file *file, const char __user *buf,
               size_t len, loff_t *ppos)
{
    /* Clamp to the buffer size just to stay safe. */
    if (len > BUF_LEN)
        len = BUF_LEN;

    /* Pull the bytes from user space into our kernel buffer. */
    if (copy_from_user(device_buffer, buf, len))
        return -EFAULT;

    data_size = len;        /* remember how much is now stored */
    *ppos = len;
    return len;             /* number of bytes actually written */
}

static struct file_operations hello_fops = {
    .owner = THIS_MODULE,
    .read  = hello_read,
    .write = hello_write,
};

static int __init hello_init(void)
{
    /*
     * Passing 0 as the major asks the kernel to pick a free one for us
     * and return it. We need that number to create the /dev node later.
     */
    major = register_chrdev(0, DEVICE_NAME, &hello_fops);
    if (major < 0) {
        pr_err("register_chrdev failed: %d\n", major);
        return major;
    }

    pr_info("Hello world - registered with major %d\n", major);
    pr_info("Create the node with: mknod /dev/%s c %d 0\n",
        DEVICE_NAME, major);

    return 0;
}

static void __exit hello_exit(void)
{
    unregister_chrdev(major, DEVICE_NAME);
    pr_info("Goodbye world\n");
}

module_init(hello_init);
module_exit(hello_exit);

MODULE_AUTHOR("Pietro Fernandes Magaldi <p236842@dac.unicamp.br>");
MODULE_DESCRIPTION("A simple char driver with a storage buffer");
MODULE_LICENSE("GPL");
