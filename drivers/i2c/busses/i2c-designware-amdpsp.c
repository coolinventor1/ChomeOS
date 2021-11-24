#include <linux/i2c.h>

#include "i2c-designware-core.h"

/* TODO:
 * 1. Iounmap - add callback in generic code;
 * 2. One more time check case of internal locks - is this required? - what with IRQs
 * 2.5 Fix mailbox mechanisms with pointers!!
 * 3. Add comments
 * 4. Packed/unpacked check!
 * 5. Prepare commits
 * 6. Some extra documentation???
 */

#define AMDPSP_MBOX_STS_BUS_BUSY
#define AMDPSP_MBOX_STS_INV_PARAM

static DEFINE_MUTEX(psp_i2c_access_mutex);
static u32 psp_i2c_access_count;
static bool psp_i2c_mbox_fail = false;
struct device *i2c_dev;

union psp_req_buffer_hdr {
	struct {
	u32 total_size;
	u32 status;
	} __packed;
	u64 hdr_val;
};

enum psp_i2c_req_type {
	PSP_I2C_REQ_ACQUIRE,
	PSP_I2C_REQ_RELEASE,
	PSP_I2C_REQ_MAX,
};

struct psp_req_i2c {
	union psp_req_buffer_hdr hdr;
	enum psp_i2c_req_type type;
};

union psp_mbox_cmd_reg {
	u32 val;
	struct psp_mbox_cmd_fields {
		u16 mbox_status;
		u8 mbox_cmd;
		u32 reserved:6;
		u32 recovery:1;
		u32 ready:1;
	} __packed fields;
};

struct psp_mbox {
	union psp_mbox_cmd_reg fields;
	struct psp_req_i2c i2c_req;
} __packed;

#define MSR_AMD_PSP_ADDR	0xc00110a2
#define AMD_PSP_MBOX_OFFSET	0x10570

void __iomem *mbox_iomem;

static int psp_get_mbox_addr(unsigned long *mbox_addr)
{
	unsigned long long psp_mmio;

	if (rdmsrl_safe(MSR_AMD_PSP_ADDR, &psp_mmio))
		return -EIO;

	mbox_addr = (unsigned long *)(psp_mmio + AMD_PSP_MBOX_OFFSET);

	return 0;
}

static int psp_mbox_probe(void)
{
	unsigned long mbox_addr;

	if (psp_get_mbox_addr(&mbox_addr))
		return -1;

	mbox_iomem = ioremap(mbox_addr, sizeof(struct psp_mbox));
	if (!mbox_iomem)
		return -ENOMEM;

	/*ToDo: what with iounmap()? */
	return 0;
}

static int check_mbox_recovery(struct psp_mbox *mbox)
{
	union psp_mbox_cmd_reg tmp = { 0 };

	tmp.val = readl(&mbox->fields.val);
	return !!tmp.fields.recovery;
}

#define AMDPSP_CMD_TIMEOUT_MS 500 
static int wait_cmd(struct psp_mbox *mbox)
{
	union psp_mbox_cmd_reg and_mask = { .val = ~0 };
	u32 tmp, expected = 0;
	unsigned long start, end;

	/* Expect mbox_cmd and ready to be cleared by PSP */
	and_mask.fields.mbox_cmd = 0;
	and_mask.fields.ready = 0;

	start = jiffies;
	end = start + msecs_to_jiffies(AMDPSP_CMD_TIMEOUT_MS);
	do {
		tmp = readl(&mbox->fields.val);
		tmp &= ~and_mask.val;
		if (tmp == expected)
			return 0;
	} while (time_before(jiffies, end));

	return -ETIMEDOUT;	
}

static int check_mbox_sts(struct psp_mbox *mbox)
{
	union psp_mbox_cmd_reg cmd_reg = {0};

	cmd_reg.val = readl(&mbox->fields.val);
	return cmd_reg.fields.mbox_status;
}

#define PSP_CMD_REQ_I2C_BUS 0x64

static int psp_send_i2c_cmd(struct psp_mbox *mbox, enum psp_i2c_req_type i2c_req_type)
{
	struct psp_req_i2c req = {
		.hdr = {
			.total_size = sizeof(req)
		},
		.type = i2c_req_type
	};
	union psp_mbox_cmd_reg cmd_reg = {0};

        if (check_mbox_recovery(mbox))
		return -EIO;

	if (wait_cmd(mbox))
		return -EBUSY;

	/* Fill shared buffer with a request */
	writel(req.type, &mbox->i2c_req.type);
	writeq(req.hdr.hdr_val, &mbox->i2c_req.hdr.hdr_val);

	/* Write command register to trigger processing */
	cmd_reg.fields.mbox_cmd = PSP_CMD_REQ_I2C_BUS;
	writel(cmd_reg.val, &mbox->fields.val);

	if (wait_cmd(mbox))
		return -ETIMEDOUT;

	if (check_mbox_sts(mbox))
		return -EIO;

	return 0;
}

#define PSP_REQ_STS_OK		0x0
#define PSP_REQ_STS_BUS_BUSY	0x1
#define PSP_REQ_STS_INV_PARAM	0x3

static int check_i2c_req_sts(struct psp_mbox *mbox)
{
	int status;

	status = readl(&mbox->i2c_req.hdr.status);

	switch (status) {
	case PSP_REQ_STS_OK:
		return 0;
	case PSP_REQ_STS_BUS_BUSY:
		return -EBUSY;
	case PSP_REQ_STS_INV_PARAM:
	default:
		return -EIO;
	};
}

#define PSP_I2C_REQ_RETRY_CNT 3
#define PSP_I2C_REQ_RETRY_DELAY_MSEC 50

static int psp_send_i2c_req(struct psp_mbox *mbox, enum psp_i2c_req_type i2c_req_type)
{
	int status, retry_cnt = PSP_I2C_REQ_RETRY_CNT;

	do {
		if (psp_send_i2c_cmd(mbox, i2c_req_type)) {
			return -EIO;
		};

		status = check_i2c_req_sts(mbox);
		if (!status) {
			return 0;
		} else if (status == -EBUSY) {
			retry_cnt--;
		} else {
			return -EIO;
		};

		/* Give PSP time to finish its i2c activities */
		mdelay(PSP_I2C_REQ_RETRY_DELAY_MSEC);
	} while (retry_cnt);

	return -ETIMEDOUT;
}

static int psp_acquire_i2c_bus(void)
{
	int status;
	struct psp_mbox *mbox = (struct psp_mbox *)mbox_iomem;

	mutex_lock(&psp_i2c_access_mutex);

	if (psp_i2c_mbox_fail)
		goto cleanup;

	if (psp_i2c_access_count > 0) {
		psp_i2c_access_count++;
		goto cleanup;
	};

	status = psp_send_i2c_req(mbox, PSP_I2C_REQ_ACQUIRE);
	if (!status) {
		psp_i2c_access_count++;
		goto cleanup;
	} else if (status == -ETIMEDOUT) {
		dev_err(i2c_dev, "Timed out waiting for PSP to release I2C bus\n");
	} else {
		dev_err(i2c_dev, "PSP communication error\n");
	};

	dev_err(i2c_dev, "Assume i2c bus is for exclusive host usage\n");
	psp_i2c_mbox_fail = true;

cleanup:
	mutex_unlock(&psp_i2c_access_mutex);
	return 0;
}

static void psp_release_i2c_bus(void)
{
	int status;
	struct psp_mbox *mbox = (struct psp_mbox *)mbox_iomem;

	mutex_lock(&psp_i2c_access_mutex);

	if (psp_i2c_mbox_fail)
		goto cleanup;

	psp_i2c_access_count--;
	if (psp_i2c_access_count > 0)
		goto cleanup;

	/* Send a release command to PSP */
	status = psp_send_i2c_req(mbox, PSP_I2C_REQ_RELEASE);
	if (!status) 
		goto cleanup;
	else if (status == -ETIMEDOUT)
		dev_err(i2c_dev, "Timed out waiting for PSP to acquire I2C bus\n");
	else
		dev_err(i2c_dev, "PSP communication error\n");

	dev_err(i2c_dev, "Assume i2c bus is for exclusive host usage\n");
	psp_i2c_mbox_fail = true;

cleanup:
	mutex_unlock(&psp_i2c_access_mutex);
}


/* Locking operations are based on the default version from i2c-core-base.c but with psp lock & unlock operations applied */
/* We need to ensure that i2c clients on the i2c bus shared with psp are able to lock HW for the requested amount of operations
 * that is for example read-modify-write.
 */
/* psp_acquire_i2c_bus/release_i2c_bus() may be called both by i2c client driver and internal designware core, but
 * it's safe to do so - we are counting number of entities which took the lock */

/*
 * i2c_adapter_lock_bus - Get exclusive access to an I2C bus segment
 * @adapter: Target I2C bus segment
 * @flags: I2C_LOCK_ROOT_ADAPTER locks the root i2c adapter, I2C_LOCK_SEGMENT
 *      locks only this branch in the adapter tree
 */
static void i2c_adapter_dw_psp_lock_bus(struct i2c_adapter *adapter,
                                 unsigned int flags)
{
	psp_acquire_i2c_bus();
        rt_mutex_lock_nested(&adapter->bus_lock, i2c_adapter_depth(adapter));
}

/*
 * i2c_adapter_trylock_bus - Try to get exclusive access to an I2C bus segment
 * @adapter: Target I2C bus segment
 * @flags: I2C_LOCK_ROOT_ADAPTER trylocks the root i2c adapter, I2C_LOCK_SEGMENT
 *      trylocks only this branch in the adapter tree
 */
static int i2c_adapter_dw_psp_trylock_bus(struct i2c_adapter *adapter,
                                   unsigned int flags)
{
	int ret;
	
	ret = rt_mutex_trylock(&adapter->bus_lock);
	if (!ret)
		psp_acquire_i2c_bus();

	return ret;
}

/*
 * i2c_adapter_unlock_bus - Release exclusive access to an I2C bus segment
 * @adapter: Target I2C bus segment
 * @flags: I2C_LOCK_ROOT_ADAPTER unlocks the root i2c adapter, I2C_LOCK_SEGMENT
 *      unlocks only this branch in the adapter tree
 */
static void i2c_adapter_dw_psp_unlock_bus(struct i2c_adapter *adapter,
                                   unsigned int flags)
{
	psp_release_i2c_bus();
        rt_mutex_unlock(&adapter->bus_lock);
}

static const struct i2c_lock_operations i2c_dw_psp_lock_ops = {
	.lock_bus = i2c_adapter_dw_psp_lock_bus,
	.trylock_bus = i2c_adapter_dw_psp_trylock_bus,
	.unlock_bus = i2c_adapter_dw_psp_unlock_bus,
};

int i2c_dw_probe_lock_support(struct dw_i2c_dev *dev)
{
	acpi_status status;
	unsigned long long psp_semaphore;
	acpi_handle handle;

	if (!dev || !dev->dev)
		return 0;

	handle = ACPI_HANDLE(dev->dev);
	if (!handle)
		return 0;

	status = acpi_evaluate_integer(handle, "_PSP", NULL, &psp_semaphore);
	if (ACPI_FAILURE(status))
		return 0;

	if (!psp_semaphore)
		return 0;

	if (psp_mbox_probe())
		return -1;

	dev_info(dev->dev, "I2C bus managed by AMD PSP\n");

	dev->adapter.lock_ops = &i2c_dw_psp_lock_ops;
	dev->acquire_lock = psp_acquire_i2c_bus;
	dev->release_lock = psp_release_i2c_bus;

	i2c_dev = dev->dev;

	return 0;
}

/* Unmap area used as a mailbox with PSP */
void i2c_dw_remove_lock_support(struct dw_i2c_dev *dev)
{
	iounmap(mbox_iomem);
}
