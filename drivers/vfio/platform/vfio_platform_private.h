/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Copyright (C) 2013 - Virtual Open Systems
 * Author: Antonios Motakis <a.motakis@virtualopensystems.com>
 */

#ifndef VFIO_PLATFORM_PRIVATE_H
#define VFIO_PLATFORM_PRIVATE_H

#include <linux/types.h>
#include <linux/interrupt.h>
#include <linux/vfio.h>

#define VFIO_PLATFORM_OFFSET_SHIFT   40
#define VFIO_PLATFORM_OFFSET_MASK (((u64)(1) << VFIO_PLATFORM_OFFSET_SHIFT) - 1)

#define VFIO_PLATFORM_OFFSET_TO_INDEX(off)	\
	(off >> VFIO_PLATFORM_OFFSET_SHIFT)

#define VFIO_PLATFORM_INDEX_TO_OFFSET(index)	\
	((u64)(index) << VFIO_PLATFORM_OFFSET_SHIFT)

struct vfio_platform_irq {
	u32			flags;
	u32			count;
	int			hwirq;
	char			*name;
	struct eventfd_ctx	*trigger;
	bool			masked;
	spinlock_t		lock;
	struct virqfd		*unmask;
	struct virqfd		*mask;
};

struct vfio_platform_region {
	u64			addr;
	resource_size_t		size;
	u32			flags;
	u32			type;
#define VFIO_PLATFORM_REGION_TYPE_MMIO	1
#define VFIO_PLATFORM_REGION_TYPE_PIO	2
	void __iomem		*ioaddr;
};

struct clk_devres {
	struct clk_bulk_data		*clk_bulk;
	struct vhost_dev 		**vdev;
	int				num_clks;
	struct device			**pm_devs;
	int				num_pm;
};

struct regulator_devres {
	struct regulator_bulk_data	*regulator_bulk;
	struct vhost_dev 		**vdev;
	int				num_regulators;
};

struct intercon_devres {
	struct icc_bulk_data		*path_bulk;
	struct vhost_dev 		**vdev;
	int				num_intercon;
};

struct phy_devres {
	struct phy_bulk_data		*phy_bulk;
	struct vhost_dev 		**vdev;
	int				num_phy;
};

struct pinctrl_devres {
	struct pinctrl			*pinctrl;
	struct vhost_dev 		**vdev;
	int				num_pinctrl;
	struct gpio_bulk_data		*gpio_bulk;
	int				num_gpio_func;
};

struct vfio_platform_ext_irq {
	u32				type;
	u32				subtype;
	u32				flags;
	struct eventfd_ctx		*trigger;
};

struct vfio_platform_device;
struct vfio_platform_ext_region;

struct vfio_platform_regops {
	size_t	(*rw)(struct vfio_platform_device *vdev, char __user *buf,
		      size_t count, loff_t *ppos, bool iswrite);
	void	(*release)(struct vfio_platform_device *vdev,
			   struct vfio_platform_ext_region *region);
	int	(*mmap)(struct vfio_platform_device *vdev,
			struct vfio_platform_ext_region *region,
			struct vm_area_struct *vma);
	int	(*add_capability)(struct vfio_platform_device *vdev,
				  struct vfio_platform_ext_region *region,
				  struct vfio_info_cap *caps);
};

struct vfio_platform_ext_region {
	u32				type;
	u32				subtype;
	const struct vfio_platform_regops *ops;
	void				*data;
	size_t				size;
	u32				flags;
};

struct vfio_platform_device {
	struct vfio_platform_region	*regions;
	u32				num_regions;
	struct vfio_platform_ext_region	*ext_region;
	int				num_ext_regions;
	struct vfio_platform_irq	*irqs;
	u32				num_irqs;
	struct vfio_platform_ext_irq	*ext_irqs;
	int				num_ext_irqs;
	int				refcnt;
	struct mutex			igate;
	struct module			*parent_module;
	const char			*compat;
	const char			*acpihid;
	struct module			*reset_module;
	struct device			*device;
	struct clk_devres		clk_res;
	struct notifier_block		clk_nb;
	struct regulator_devres		regulator_res;
	struct intercon_devres		intercon_res;
	struct phy_devres		phy_res;
	struct pinctrl_devres		pinctrl_res;
	u8				*fault_pages;
	struct mutex			fault_queue_lock;

	/*
	 * These fields should be filled by the bus specific binder
	 */
	void		*opaque;
	const char	*name;
	uint32_t	flags;
	/* callbacks to discover device resources */
	struct resource*
		(*get_resource)(struct vfio_platform_device *vdev, int i);
	int	(*get_irq)(struct vfio_platform_device *vdev, int i);
	int	(*of_reset)(struct vfio_platform_device *vdev);

	bool				reset_required;
};

typedef int (*vfio_platform_reset_fn_t)(struct vfio_platform_device *vdev);

struct vfio_platform_reset_node {
	struct list_head link;
	char *compat;
	struct module *owner;
	vfio_platform_reset_fn_t of_reset;
};

extern int vfio_platform_probe_common(struct vfio_platform_device *vdev,
				      struct device *dev);
extern struct vfio_platform_device *vfio_platform_remove_common
				     (struct device *dev);

extern int vfio_platform_irq_init(struct vfio_platform_device *vdev);
extern void vfio_platform_irq_cleanup(struct vfio_platform_device *vdev);

extern int vfio_platform_set_irqs_ioctl(struct vfio_platform_device *vdev,
					uint32_t flags, unsigned index,
					unsigned start, unsigned count,
					void *data);

int vfio_platform_get_ext_irq_index(struct vfio_platform_device *vdev,
			       unsigned int type, unsigned int subtype);
int vfio_platform_register_irq(struct vfio_platform_device *vdev,
			  unsigned int type, unsigned int subtype,
			  u32 flags);

struct vfio_vhost_req;
extern int vfio_platform_clk_init(struct vfio_platform_device *vdev);
extern void vfio_platform_clk_cleanup(struct vfio_platform_device *vdev);
extern int vfio_platform_clk_register_vhost(struct vfio_platform_device *vdev,
					    struct vhost_dev *dev,
					    int index, bool add);
extern int vfio_platform_clk_handle_req(unsigned int dev_type,
					struct vfio_platform_device *vdev,
					struct vfio_vhost_req *req);

int vfio_platform_regulator_init(struct vfio_platform_device *vdev);
int vfio_platform_regulator_register_vhost(struct vfio_platform_device *vdev,
					   struct vhost_dev *vhost, int index,
					   bool add);
void vfio_platform_regulator_cleanup(struct vfio_platform_device *vdev);
int vfio_platform_regulator_handle_req(struct vfio_platform_device *vdev,
				       struct vfio_vhost_req *req);

int vfio_platform_intercon_init(struct vfio_platform_device *vdev);
int vfio_platform_intercon_register_vhost(struct vfio_platform_device *vdev,
					   struct vhost_dev *vhost, int index,
					   bool add);
void vfio_platform_intercon_cleanup(struct vfio_platform_device *vdev);
int vfio_platform_intercon_handle_req(struct vfio_platform_device *vdev,
				       struct vfio_vhost_req *req);

int vfio_platform_phy_init(struct vfio_platform_device *vdev);
int vfio_platform_phy_register_vhost(struct vfio_platform_device *vdev,
				     struct vhost_dev *vhost, int index,
				     bool add);
void vfio_platform_phy_cleanup(struct vfio_platform_device *vdev);
int vfio_platform_phy_handle_req(struct vfio_platform_device *vdev,
				   struct vfio_vhost_req *req);

int vfio_platform_pinctrl_init(struct vfio_platform_device *vdev);
int vfio_platform_pinctrl_register_vhost(struct vfio_platform_device *vdev,
				     struct vhost_dev *vhost, int index,
				     bool add);
void vfio_platform_pinctrl_cleanup(struct vfio_platform_device *vdev);
int vfio_platform_pinctrl_handle_req(struct vfio_platform_device *vdev,
				     struct vfio_vhost_req *req);

extern void __vfio_platform_register_reset(struct vfio_platform_reset_node *n);
extern void vfio_platform_unregister_reset(const char *compat,
					   vfio_platform_reset_fn_t fn);
#define vfio_platform_register_reset(__compat, __reset)		\
static struct vfio_platform_reset_node __reset ## _node = {	\
	.owner = THIS_MODULE,					\
	.compat = __compat,					\
	.of_reset = __reset,					\
};								\
__vfio_platform_register_reset(&__reset ## _node)

#define module_vfio_reset_handler(compat, reset)		\
MODULE_ALIAS("vfio-reset:" compat);				\
static int __init reset ## _module_init(void)			\
{								\
	vfio_platform_register_reset(compat, reset);		\
	return 0;						\
};								\
static void __exit reset ## _module_exit(void)			\
{								\
	vfio_platform_unregister_reset(compat, reset);		\
};								\
module_init(reset ## _module_init);				\
module_exit(reset ## _module_exit)

#endif /* VFIO_PLATFORM_PRIVATE_H */
