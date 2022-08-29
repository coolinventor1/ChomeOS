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

int scp_optee_invoke(struct mtk_scp *scp)
{
	int ret = 0;
	struct tee_ioctl_invoke_arg inv_arg;
	struct tee_param param[4];
	struct device *dev = scp->dev;

	memset(&inv_arg, 0, sizeof(inv_arg));
	memset(&param, 0, sizeof(param));

	inv_arg.func = TA_CMD_HELLO;
	inv_arg.session = scp->session;
	inv_arg.num_params = 4;

	/* Fill invoke cmd params */
	param[0].attr = TEE_IOCTL_PARAM_ATTR_TYPE_VALUE_OUTPUT;
	param[0].u.value.a = 8195;

	ret = tee_client_invoke_func(scp->ctx, &inv_arg, param);
	if ((ret < 0) || (inv_arg.ret != 0)) {
		dev_err(dev, "TA_CMD_HELLO invoke err: %x\n",
			inv_arg.ret);
		return -EINVAL;
	}

	dev_err(dev, "TA_CMD_HELLO output %x\n", param[0].u.value.a);

	return 0;
}
EXPORT_SYMBOL_GPL(scp_optee_invoke);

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
	scp->ctx = tee_client_open_context(NULL, optee_ctx_match, NULL,
					       NULL);
	if (IS_ERR(scp->ctx))
		return -ENODEV;

	/* Open session with SCP TA */
	memset(&sess_arg, 0, sizeof(sess_arg));
	export_uuid(sess_arg.uuid, &scp_ta_uuid);
	sess_arg.clnt_login = TEE_IOCTL_LOGIN_PUBLIC;
	sess_arg.num_params = 0;

	ret = tee_client_open_session(scp->ctx, &sess_arg, NULL);
	if ((ret < 0) || (sess_arg.ret != 0)) {
		dev_err(dev, "tee_client_open_session failed, err: %x\n",
			sess_arg.ret);
		ret = -EINVAL;
		goto out_tee_session;
	}
	scp->session = sess_arg.session;

	dev_err(dev, "%s %d scp->session %u\n", __func__, __LINE__, scp->session);

	scp_optee_invoke(scp);

out_tee_session:
	tee_client_close_context(scp->ctx);

	return ret;

}
EXPORT_SYMBOL_GPL(scp_optee_open);

void scp_optee_close(struct mtk_scp *scp)
{
	struct device *dev = scp->dev;

	tee_client_close_session(scp->ctx, scp->session);
	tee_client_close_context(scp->ctx);

	dev_err(dev, "%s %d\n", __func__, __LINE__);
}
EXPORT_SYMBOL_GPL(scp_optee_close);

MODULE_SOFTDEP("pre: tee");
MODULE_LICENSE("GPL v2");
MODULE_DESCRIPTION("MediaTek scp optee interface");
