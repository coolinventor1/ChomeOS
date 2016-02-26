#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/kobject.h>
#include <linux/sysfs.h>
#include <linux/string.h>
#include <linux/fs.h>
#include <linux/device.h>
#include <linux/kdev_t.h>
#include <linux/pm.h>
#include <linux/pci.h>

static struct class *opal_class;
struct device *opal_device;
static dev_t opaldev;
static int opal_major;
static int ephemeralkey;
static int count=0;

static int opal_probe(struct pci_dev *pdev,
         const struct pci_device_id *pci_id)
{
	int retval;
	if (!count) {
	retval = pci_enable_device(pdev);
         if (retval) {
                 dev_err(&pdev->dev, "pci_enable_device failed!\n");
                 return retval;
        }
	retval = pci_request_regions(pdev, "opal");
        if (retval) {
                 dev_err(&pdev->dev, "pci_request_regions failed!\n");
		 pci_disable_device(pdev);
                 return retval;
        }
	// Create a opal device under the opal class
	if (IS_ERR(opal_device=device_create(opal_class, &pdev->dev,
                                  opaldev, NULL,
                                  "opal"))) {
                 dev_err(&pdev->dev, "can't create device\n");
	}
	pci_set_drvdata(pdev,opal_device);
	}
	count ++;
	return retval;
}
static void opal_remove(struct pci_dev *pdev)
{
	device_destroy(opal_class, opaldev);
	pci_release_regions(pdev);
	pci_disable_device(pdev);
	class_destroy(opal_class);
}

//Suspend late and resume early
#ifdef CONFIG_PM_SLEEP
static int opal_suspend_late(struct pci_dev *pdev, pm_message_t state)
{
	printk(KERN_ERR "opal:%s \n",__func__);
	return 0;
}
static int opal_resume_early(struct pci_dev *pdev)
{
	printk(KERN_ERR "opal:%s \n",__func__);
	return 0;
}
#endif  //CONFIG_PM_SLEEP


// Show and store are the two attributes for the ephemeralkey
static ssize_t epkey_show(struct kobject *kobj,
			struct kobj_attribute *attr, char *buf)
{
	printk("opal: %s is called and ephemeralkey=%d\n",__func__,ephemeralkey);
	return sprintf(buf, "%d\n", ephemeralkey);
}

static ssize_t epkey_store(struct kobject *kobj,
			struct kobj_attribute *attr, const char *buf, size_t count)
{
	printk("SOW: %s is called\n",__func__);
	sscanf(buf, "%du", &ephemeralkey);
	printk("SOW: %s ephemeralkey =%d and count=%zd\n",__func__,ephemeralkey,count);
	return count;
}

static struct kobj_attribute epkey_attrb =
	__ATTR(ephemeralkey, 0600, epkey_show, epkey_store);


static struct pci_device_id opal_pci_tbl[] = {
	{.vendor = PCI_ANY_ID, .device = PCI_ANY_ID },
        {0,}
};
MODULE_DEVICE_TABLE(pci, opal_pci_tbl);

static struct pci_driver opal_pci_driver = {
        .name = "opal",
	.id_table = opal_pci_tbl,
        .probe = opal_probe,
        .remove = opal_remove,
        .suspend_late = opal_suspend_late,
        .resume_early = opal_resume_early
};

static int __init opalunlock_init(void)
{
	int ret;

        if (IS_ERR(opal_class = class_create(THIS_MODULE, "opalclass"))) {
                 printk("opal: can't register opal class\n");
                 return PTR_ERR(opal_class);
        }
	//Allocate a Major number for the device
	if ((ret = alloc_chrdev_region(&opaldev, 0, 0, "opal_char")) < 0)
	{
                 printk("opal : can't register character device\n");
                 return ret;
	}
	opal_major = MAJOR(opaldev);

	ret = pci_register_driver(&opal_pci_driver);
	if (ret)
	{
                printk("opal: can't register opal driver\n");
		unregister_chrdev_region(opaldev, 1);
	}

	// create a attribute file ephemeralkey with  kobject of pci_device
	ret = sysfs_create_file(&opal_device->kobj, &epkey_attrb.attr);
	if (ret)
	{
		printk("opal: Cannot create attribute file ephemeralkey\n");
		kobject_put(&opal_device->kobj);
		return ret;
	}
	return ret;
}

static void __exit opalunlock_exit(void)
{
	pci_unregister_driver(&opal_pci_driver);
        kobject_put(&opal_device->kobj);
	unregister_chrdev_region(opaldev, 1);
	class_destroy(opal_class);

}

module_init(opalunlock_init);
module_exit(opalunlock_exit);

MODULE_DESCRIPTION("S3/S0ix resume to unlock the OPAL Swap partition");
MODULE_LICENSE("GPL");
MODULE_AUTHOR("Sowmya V");
