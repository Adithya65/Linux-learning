#include <linux/module.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/device.h>
#include <linux/dmaengine.h>
#include <linux/dma-mapping.h>

#define DEVICE_NAME "dma_copy"
#define BUF_SIZE 128

static struct dma_chan *dma_chan;
static struct class *dma_class;
static int major;


static void* src_buf;
static void* dst_buf;
static dma_addr_t src_dma;
static dma_addr_t dst_dma;

static struct completion dma_completion;

static void dma_complete_func(void *arg)
{
    complete(&dma_completion);
}

static ssize_t dma_write(struct file *f, const char __user *buf,
                         size_t len, loff_t *off)
{
    struct dma_async_tx_descriptor *tx;
    dma_cookie_t cookie;
    int ret;

    if (len > BUF_SIZE)
        len = BUF_SIZE;

    if (copy_from_user(src_buf, buf, len))
        return -EFAULT;

    init_completion(&dma_completion);

    tx = dmaengine_prep_dma_memcpy(
            dma_chan,
            dst_dma,
            src_dma,
            len,
            DMA_PREP_INTERRUPT | DMA_CTRL_ACK);

    if (!tx)
        return -EIO;

    tx->callback = dma_complete_func;

    cookie = dmaengine_submit(tx);
    ret = dma_submit_error(cookie);
    if (ret)
        return ret;

    dma_async_issue_pending(dma_chan);

    wait_for_completion(&dma_completion);

    printk("DMA memcpy completed\n");

    return len;
}

static ssize_t dma_read(struct file *f, char __user *buf,
                        size_t len, loff_t *off)
{
    if (len > BUF_SIZE)
        len = BUF_SIZE;

    if (copy_to_user(buf, dst_buf, len))
        return -EFAULT;

    return len;
}

static struct file_operations fops = {
    .owner = THIS_MODULE,
    .read = dma_read,
    .write = dma_write,
};

static int dma_init(void)
{
    dma_cap_mask_t mask;
    struct device *dev;

    printk("DMA init start\n");

    major = register_chrdev(0, DEVICE_NAME, &fops);

    dma_class = class_create(DEVICE_NAME);
    device_create(dma_class, NULL, MKDEV(major, 0), NULL, DEVICE_NAME);

    printk("Requesting DMA channel\n");

    dma_chan = dma_request_channel(mask, NULL, NULL);
    if (!dma_chan) {
        printk("No DMA channel available\n");
        return -ENODEV;
    }

    printk("DMA channel obtained\n");

    dev = dma_chan->device->dev;

    src_buf = dma_alloc_coherent(dev, BUF_SIZE, &src_dma, GFP_KERNEL);
    dst_buf = dma_alloc_coherent(dev, BUF_SIZE, &dst_dma, GFP_KERNEL);

    if (!src_buf || !dst_buf)
        return -ENOMEM;

    uint8_t i;
    for( i =0; i < BUF_SIZE;i++)
        ((u8*)(src_buf))[i] = 0x3;

    printk("DMA copy driver loaded\n");

    return 0;
}

static void dma_exit(void)
{
    struct device *dev;

    dev = dma_chan->device->dev;

    dma_release_channel(dma_chan);

    dma_free_coherent(dev, BUF_SIZE, src_buf, src_dma);
    dma_free_coherent(dev, BUF_SIZE, dst_buf, dst_dma);

    device_destroy(dma_class, MKDEV(major, 0));
    class_destroy(dma_class);

    printk("DMA driver unloaded\n");
}

module_init(dma_init);
module_exit(dma_exit);

MODULE_LICENSE("GPL");
