#include <linux/of_platform.h>
#include <linux/of_address.h>
#include "mtk-mdp3-ut.h"
#include "mtk-mdp3-core.h"
#include "mtk-mdp3-m2m.h"
#include "mtk-mdp3-vpu.h"
#include "mtk-mdp3-regs.h"
#include "mtk-mdp3-comp.h"
#include "mtk-mdp3-cmdq.h"
#include "mdp-platform.h"

#include "mmsys_config.h"
#include "mdp_reg_rdma.h"
#include "mdp_reg_rsz.h"
#include "mdp_reg_wrot.h"
#include "mdp_reg_wdma.h"
#include "isp_reg.h"

#define SRCCOLR	MDP_COLOR_RGBA8888
#define DSTCOLR	MDP_COLOR_ABGR8888
#define FRAMEWIDTH	64
#define FRAMEHEIGHT	48
#define IOVABASE	0x50000000
#define PLANESIZE	0x00010000
#define PLANEOFFSET	0x00000100
#define SRCBASE	(IOVABASE + 0x0)
#define SRCOFFSET	0x00001000
#define DSTBASE	(IOVABASE + 0x00100000)
#define DSTOFFSET	0X00002000
#define CROP { \
	.width = FRAMEWIDTH, \
	.height = FRAMEHEIGHT, \
}
#define REGION { \
	.right = FRAMEWIDTH - 1, \
	.bottom = FRAMEHEIGHT - 1, \
}
#define FRAME_STRUCT { \
	.output_disable = false, \
	.bypass = false, \
	.in_width = FRAMEWIDTH, \
	.in_height = FRAMEHEIGHT, \
	.out_width = FRAMEWIDTH, \
	.out_height = FRAMEHEIGHT, \
	.crop = CROP, \
	.in_total_width = FRAMEWIDTH, \
	.out_total_width = FRAMEWIDTH, \
}
#define SUBFRM_STRUCT { \
	.tile_disable = false, \
	.in = REGION, \
	.out = REGION, \
}
#define COMP_STRUCT { \
	.input = 0, \
	.outputs[0] = 0, \
	.num_outputs = 1, \
	.frame = FRAME_STRUCT, \
	.subfrms = { SUBFRM_STRUCT }, \
	.num_subfrms = 1, \
}
#define PIX_FORMAT { \
	.width = FRAMEWIDTH, \
	.height = FRAMEHEIGHT, \
	.plane_fmt = { { \
		.size = FRAMEWIDTH * FRAMEHEIGHT * 4, \
		.stride = FRAMEWIDTH * 4, \
	}, }, \
}
#define SRCIOVA { SRCBASE, SRCBASE + PLANESIZE, SRCBASE + PLANESIZE * 2 }
#define SRCIOVAEND { \
	SRCBASE + PLANESIZE - 1, \
	SRCBASE + PLANESIZE * 2 - 1, \
	SRCBASE + PLANESIZE * 3 - 1 }
#define SRCSUBOFFSET { \
	SRCOFFSET, \
	SRCOFFSET + PLANEOFFSET, \
	SRCOFFSET + PLANEOFFSET * 2 }
#define DSTIOVA { DSTBASE, DSTBASE + PLANESIZE, DSTBASE + PLANESIZE * 2 }
#define DSTSUBOFFSET { \
	DSTOFFSET, \
	DSTOFFSET + PLANEOFFSET, \
	DSTOFFSET + PLANEOFFSET * 2 }
#define RDMADATA { \
	.src_ctrl = (MDP_COLOR_GET_HW_FORMAT(SRCCOLR) <<  0) + \
		(3 <<  9) + \
		(0 << 11) + \
		(0 << 12) + \
		(MDP_COLOR_IS_SWAPPED(SRCCOLR) << 14) + \
		(MDP_COLOR_IS_BLOCK_MODE(SRCCOLR) << 15) + \
		(1 << 19) + \
		(MDP_COLOR_IS_10BIT_PACKED(SRCCOLR) << 22) + \
		(MDP_COLOR_IS_10BIT_TILE(SRCCOLR) << 23) + \
		(0 << 24) + \
		(0 << 25), /* alpha rotation */ \
	.control = ((!MDP_COLOR_IS_BLOCK_MODE(SRCCOLR)) << 12) + \
		(0 <<  8) + \
		(1 <<  4), \
	.iova = SRCIOVA, \
	.iova_end = SRCIOVAEND, \
	.mf_bkgd = FRAMEWIDTH * 4, \
	.sf_bkgd = 0, \
	.transform = (0 << 24) + \
		(0 << 20) + \
		(0 << 16), \
	.subfrms = { { \
		.offset = SRCSUBOFFSET, \
		.src = (FRAMEHEIGHT << 16) + (FRAMEWIDTH <<  0), \
		.clip = (FRAMEHEIGHT << 16) + (FRAMEWIDTH <<  0), \
		.clip_ofst = 0, \
	}, }, \
}
#define WROTDATA { \
	.iova = DSTIOVA, \
	.control = (0 << 30) + \
		(0 << 28) + \
		(1 << 24) + \
		(0 << 20) + \
		(0 << 16) + /* alpha rotation */ \
		(1 << 14) + \
		(1 << 12) + \
		(MDP_COLOR_IS_SWAPPED(DSTCOLR) <<  8) + \
		(MDP_COLOR_GET_HW_FORMAT(DSTCOLR) <<  0), \
	.stride = { FRAMEWIDTH * 4, 0, 0 }, \
	.mat_ctrl = (0 << 4) + \
		(0 << 1) + \
		(0 << 0), \
	.fifo_test = 128, \
	.filter = (0 << 4) + \
		(0 << 0), \
	.subfrms = { { \
		.offset = DSTSUBOFFSET, \
		.src = (FRAMEHEIGHT << 16) + (FRAMEWIDTH <<  0), \
		.clip = (FRAMEHEIGHT << 16) + (FRAMEWIDTH <<  0), \
		.clip_ofst = 0, \
		.main_buf = 0x80, /* TBD */ \
	}, }, \
}
#define MDPINPUT { \
	.buffer = { \
		.format = PIX_FORMAT, \
		.iova = SRCIOVA, \
		.usage = MDP_BUFFER_USAGE_HW_READ, \
	}, \
	.flags = 0, \
}
#define MDPOUTPUT { \
	.buffer = { \
		.format = PIX_FORMAT, \
		.iova = DSTIOVA, \
		.usage = MDP_BUFFER_USAGE_MDP, \
	}, \
	.crop = CROP, \
	.flags = IMG_CTRL_FLAG_HFLIP, \
}


static int mdp_cmdq_alpharot_ut(struct mdp_dev *mdp)
{
	static const struct mdp_rdma_data initrdma = RDMADATA;
	static const struct mdp_wrot_data initwrot = WROTDATA;
	static const struct img_config initcfg = {
		.components = { COMP_STRUCT, COMP_STRUCT, COMP_STRUCT },
		.num_components = 3,
		.ctrls = { {
			.sets = { {
				.reg = MDP_RDMA0_MOUT_EN,
				.value = 4,
			}, {
				.reg = MDP_PATH0_SEL_IN,
				.value = 3,
			}, {
				.reg = MDP_WROT0_SEL_IN,
				.value = 0,
			}, {
				.reg = MDP_PATH0_SOUT_SEL,
				.value = 0,
			}, },
			.num_sets = 4,
		}, },
		.num_subfrms = 1,
	};

	struct img_config *config = kzalloc(sizeof(*config), GFP_KERNEL);
	struct img_ipi_frameparam param = {
		.num_inputs = 1,
		.num_outputs = 1,
		.inputs = { MDPINPUT },
		.outputs = { MDPOUTPUT },
	};
	struct v4l2_rect compose;
	struct mdp_cmdq_param task = {
		.config = config,
		.param = &param,
		.composes = { &compose, },
		.wait = 1,
	};
	int ret;

	*config = initcfg;
	config->components[0].type = tRDMA0;
	config->components[0].id = 0;
	config->components[0].rdma = initrdma;
	config->components[0].rdma.src_ctrl |= (1 << 25); /* alpha rotation */
	config->components[1].type = tPATH0_SOUT;
	config->components[1].id = 0;
	config->components[2].type = tWROT0;
	config->components[2].id = 0;
	config->components[2].wrot = initwrot;
	config->components[2].wrot.control &= ~((1 << 16) | (1 << 8));
	config->components[2].wrot.control |= (1 << 16) + /* alpha rotation */
		/* workaround for alpha rotation */
		((MDP_COLOR_IS_SWAPPED(DSTCOLR) ? 0 : 1) <<  8);

	compose.left = param.outputs[0].crop.left;
	compose.top = param.outputs[0].crop.top;
	compose.width = param.outputs[0].crop.width;
	compose.height = param.outputs[0].crop.height;

	ret = mdp_cmdq_send(mdp, &task);
	if (ret) {
		dev_err(&mdp->pdev->dev, "%s failed: %d\n", __func__, ret);
		return ret;
	}

	/* print cmdq result */
	return 0;
}

static int mdp_cmdq_resizer_ut(struct mdp_dev *mdp)
{
	static const struct mdp_rdma_data initrdma = RDMADATA;
	static const struct mdp_wrot_data initwrot = WROTDATA;
	static const struct img_config initcfg = {
		.components = {
			COMP_STRUCT, COMP_STRUCT, COMP_STRUCT,
			COMP_STRUCT, COMP_STRUCT
		},
		.num_components = 5,
		.ctrls = { {
			.sets = { {
				.reg = MDP_RDMA0_MOUT_EN,
				.value = 1,
			}, {
				.reg = MDP_PRZ0_MOUT_EN,
				.value = 1,
			}, {
				.reg = MDP_CCORR_SEL_IN,
				.value = 1,
			}, {
				.reg = MDP_PRZ0_SEL_IN,
				.value = 1,
			}, {
				.reg = MDP_PATH0_SEL_IN,
				.value = 0,
			}, {
				.reg = MDP_WROT0_SEL_IN,
				.value = 0,
			}, {
				.reg = MDP_CCORR_SOUT_SEL,
				.value = 1,
			}, {
				.reg = MDP_PATH0_SOUT_SEL,
				.value = 0,
			}, },
			.num_sets = 8,
		}, },
		.num_subfrms = 1,
	};

	struct img_config *config = kzalloc(sizeof(*config), GFP_KERNEL);
	struct img_ipi_frameparam param = {
		.num_inputs = 1,
		.num_outputs = 1,
		.inputs = { MDPINPUT },
		.outputs = { MDPOUTPUT },
	};
	struct v4l2_rect compose;
	struct mdp_cmdq_param task = {
		.config = config,
		.param = &param,
		.composes = { &compose, },
		.wait = 1,
	};
	int ret;

	*config = initcfg;
	config->components[0].type = tRDMA0;
	config->components[0].id = 0;
	config->components[0].rdma = initrdma;
	config->components[1].type = tCCORR0;
	config->components[1].id = 0;
	config->components[2].type = tSCL0;
	config->components[2].id = 0;
	config->components[2].frame.bypass = true;
	config->components[3].type = tPATH0_SOUT;
	config->components[3].id = 0;
	config->components[4].type = tWROT0;
	config->components[4].id = 0;
	config->components[4].wrot = initwrot;

	compose.left = param.outputs[0].crop.left;
	compose.top = param.outputs[0].crop.top;
	compose.width = param.outputs[0].crop.width;
	compose.height = param.outputs[0].crop.height;

	ret = mdp_cmdq_send(mdp, &task);
	if (ret) {
		dev_err(&mdp->pdev->dev, "%s failed: %d\n", __func__, ret);
		return ret;
	}

	/* print cmdq result */
	return 0;
}

/* define SMI register settings */
#define REG_SMI_LARBx_NONSEC_CON(base, port)	((base) + 0x380 + ((port) << 2))

static int mdp_cmdq_ut(struct mdp_dev *mdp)
{
	struct device_node *node;
	unsigned long va;
	int ret;

	/* Set SMI LARB to disable MMU (VA) */
	node = of_parse_phandle(mdp->pdev->dev.of_node, "mediatek,larb", 0);
	if (!node) {
		dev_err(&mdp->pdev->dev, "Cannot get SMI larb node\n");
		return -EINVAL;
	}

	va = (unsigned long)of_iomap(node, 0);
	of_node_put(node);
	/* larb0 port6 rdma0 */
	*((volatile unsigned int *)REG_SMI_LARBx_NONSEC_CON(va, 6)) = 0;
	/* larb0 port7 wrot0 */
	*((volatile unsigned int *)REG_SMI_LARBx_NONSEC_CON(va, 7)) = 0;
	/* larb1 port8 wdma */
	*((volatile unsigned int *)REG_SMI_LARBx_NONSEC_CON(va, 8)) = 0;

	ret = mdp_cmdq_alpharot_ut(mdp);
	ret = mdp_cmdq_resizer_ut(mdp);
	return ret;
}

int mdp_ut(struct mdp_dev *mdp)
{
	int ret;

	ret = mdp_cmdq_ut(mdp);
	return ret;
}

