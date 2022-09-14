// SPDX-License-Identifier: GPL-2.0
//
// Copyright (c) 2022 MediaTek Inc.
//
#include <asm/barrier.h>
#include <linux/module.h>
#include <linux/remoteproc/mtk_scp.h>
#include <linux/tee_drv.h>
#include <linux/uuid.h>

#include "mtk_common.h"

static const uuid_t scp_ta_uuid =
	UUID_INIT(0xe60a54be, 0x9707, 0x434b,
		  0xb8, 0x57, 0x45, 0x98, 0x4a, 0xa1, 0xb9, 0xc2);

#define TA_CMD_HELLO		0x0

/*
 * TA_CMD_SCP_IPI_GET
 *
 * param[0] (inout value) - in:core ID, out:return value
 * param[1] (out value) - IPI buffer address
 * param[2] unused
 * param[3] unused
 *
 * Result:
 * TEE_SUCCESS - Invoke command success
 * TEE_ERROR_BAD_PARAMETERS - Incorrect input param
 * TEE_ERROR_NOT_SUPPORTED - Unknown command or core ID
 */
enum scp_ta_cmd {
	TA_CMD_SCP_RESET_ASSERT = 0,
	TA_CMD_SCP_RESET_DEASSERT,
	TA_CMD_SCP_BEFORE_LOAD,
	TA_CMD_SCP_LOAD_FW,
	TA_CMD_SCP_STOP,
	TA_CMD_SCP_WDT_CLEAR,
	TA_CMD_SCP_ELF_ADDR_GET,
};

static int scp_optee_invoke_command(struct mtk_scp *scp, u32 cmd)
{
	struct device *dev = scp->dev;
	struct tee_ioctl_invoke_arg inv_arg;
	struct tee_param param[4];
	int ret = 0;

	if (IS_ERR(scp->tee_ctx)) {
		dev_err(dev, "INVALID tee ctx\n");
		return -ENODEV;
	}

	memset(&inv_arg, 0, sizeof(inv_arg));
	memset(&param, 0, sizeof(param));

	inv_arg.func = cmd;
	inv_arg.session = scp->tee_session;
	inv_arg.num_params = 4;

	/* Fill invoke cmd params */
	param[0].attr = TEE_IOCTL_PARAM_ATTR_TYPE_VALUE_INOUT;
	param[0].u.value.a = scp->data->tee_soc_id;

	dev_err(dev, "ctx %x(%d)\n", scp->tee_ctx, scp->tee_ctx);
	dev_err(dev, "cmd %d input %x\n", cmd, param[0].u.value.a);

	ret = tee_client_invoke_func(scp->tee_ctx, &inv_arg, param);
	if ((ret < 0) || (inv_arg.ret != 0)) {
		dev_err(dev, "invoke err: %x\n", inv_arg.ret);
		return -EINVAL;
	}

	return 0;
}

void scp_optee_reset_assert(struct mtk_scp *scp)
{
	scp_optee_invoke_command(scp, TA_CMD_SCP_RESET_ASSERT);
}
EXPORT_SYMBOL_GPL(scp_optee_reset_assert);

void scp_optee_reset_deassert(struct mtk_scp *scp)
{
	scp_optee_invoke_command(scp, TA_CMD_SCP_RESET_DEASSERT);
}
EXPORT_SYMBOL_GPL(scp_optee_reset_deassert);

int scp_optee_before_load(struct mtk_scp *scp)
{
	scp_optee_invoke_command(scp, TA_CMD_SCP_BEFORE_LOAD);

	return 0;
}
EXPORT_SYMBOL_GPL(scp_optee_before_load);

int scp_optee_load_fw(struct mtk_scp *scp)
{
	return scp_optee_invoke_command(scp, TA_CMD_SCP_LOAD_FW);
}
EXPORT_SYMBOL_GPL(scp_optee_load_fw);

void scp_optee_stop(struct mtk_scp *scp)
{
	scp_optee_invoke_command(scp, TA_CMD_SCP_STOP);
}
EXPORT_SYMBOL_GPL(scp_optee_stop);

void scp_optee_wdt_clear(struct mtk_scp *scp)
{
	scp_optee_invoke_command(scp, TA_CMD_SCP_WDT_CLEAR);
}
EXPORT_SYMBOL_GPL(scp_optee_wdt_clear);

static int scp_optee_invoke_command_get(struct mtk_scp *scp, u32 cmd, u32 section, void **addr)
{
	struct device *dev = scp->dev;
	struct tee_ioctl_invoke_arg inv_arg;
	struct tee_param param[4];
	int ret = 0;

	if (IS_ERR(scp->tee_ctx)) {
		dev_err(dev, "INVALID tee ctx\n");
		return -ENODEV;
	}

	memset(&inv_arg, 0, sizeof(inv_arg));
	memset(&param, 0, sizeof(param));

	inv_arg.func = cmd;
	inv_arg.session = scp->tee_session;
	inv_arg.num_params = 4;

	/* Fill invoke cmd params */
	param[0].attr = TEE_IOCTL_PARAM_ATTR_TYPE_VALUE_INOUT;
	param[0].u.value.a = scp->data->tee_soc_id;
	param[0].u.value.b = section;

	dev_err(dev, "ctx %x(%d)\n", scp->tee_ctx, scp->tee_ctx);
	dev_err(dev, "cmd %d input %x\n", cmd, param[0].u.value.a);

	ret = tee_client_invoke_func(scp->tee_ctx, &inv_arg, param);
	if ((ret < 0) || (inv_arg.ret != 0)) {
		dev_err(dev, "invoke err: %x\n", inv_arg.ret);
		return -EINVAL;
	}

	*addr = (void *)param[0].u.value.a;

	return 0;
}

int scp_optee_elf_addr_get(struct mtk_scp *scp, enum scp_elf_section section, void **offset)
{
	return scp_optee_invoke_command_get(scp, TA_CMD_SCP_ELF_ADDR_GET, section, offset);
}
EXPORT_SYMBOL_GPL(scp_optee_elf_addr_get);

static int optee_ctx_match(struct tee_ioctl_version_data *ver, const void *data)
{
	return ver->impl_id == TEE_IMPL_ID_OPTEE;
}

int scp_optee_open(struct mtk_scp *scp)
{
	struct device *dev = scp->dev;
	struct tee_ioctl_open_session_arg sess_arg;
	int ret = 0;

	dev_err(dev, "%s %d\n", __func__, __LINE__);

	/* Open context with TEE driver */
	scp->tee_ctx = tee_client_open_context(NULL, optee_ctx_match, NULL, NULL);

	dev_err(dev, "%s %d %x(%d)\n", __func__, __LINE__, scp->tee_ctx, scp->tee_ctx);
	if (IS_ERR(scp->tee_ctx))
		return -ENODEV;

	/* Open session with SCP TA */
	memset(&sess_arg, 0, sizeof(sess_arg));
	export_uuid(sess_arg.uuid, &scp_ta_uuid);
	sess_arg.clnt_login = TEE_IOCTL_LOGIN_PUBLIC;
	sess_arg.num_params = 0;

	ret = tee_client_open_session(scp->tee_ctx, &sess_arg, NULL);
	if ((ret < 0) || (sess_arg.ret != 0)) {
		dev_err(dev, "tee_client_open_session failed, err: %x\n", sess_arg.ret);
		tee_client_close_context(scp->tee_ctx);
		return -EINVAL;
	}
	scp->tee_session = sess_arg.session;

	dev_err(dev, "%s %d scp->tee_session %u\n", __func__, __LINE__, scp->tee_session);

	return ret;
}
EXPORT_SYMBOL_GPL(scp_optee_open);

void scp_optee_close(struct mtk_scp *scp)
{
	struct device *dev = scp->dev;

	if (scp->enable_optee) {
		tee_client_close_session(scp->tee_ctx, scp->tee_session);
		tee_client_close_context(scp->tee_ctx);

		dev_err(dev, "%s %d\n", __func__, __LINE__);
	}
}
EXPORT_SYMBOL_GPL(scp_optee_close);

MODULE_SOFTDEP("pre: optee");
MODULE_LICENSE("GPL v2");
MODULE_DESCRIPTION("MediaTek scp optee interface");
