// SPDX-License-Identifier: GPL-2.0-only
/*
 * 練習用：自己寫的 DDP component「mydummy」
 *
 * 硬體是 navi main path 上的 CCORR1（DISPSYS0，0x320a_0000，3x3 顏色矩陣）。
 * 原本由 mtk_disp_ccorr.c 驅動；這裡給它新的身分 MYDUMMY0，從 DTS 一路接進
 * CRTC path。Chrome 的顏色校正（CTM）只寫 CCORR0，所以接手 CCORR1 不影響系統。
 *
 * 效果（debugfs 切換）：
 *   echo relay   > /sys/kernel/debug/mydummy/effect   原樣通過
 *   echo gray    > /sys/kernel/debug/mydummy/effect   灰階
 *   echo rainbow > /sys/kernel/debug/mydummy/effect   色相一直轉
 *   cat /sys/kernel/debug/mydummy/regs                讀暫存器
 */

#include <linux/clk.h>
#include <linux/component.h>
#include <linux/debugfs.h>
#include <linux/fixp-arith.h>
#include <linux/math64.h>
#include <linux/mutex.h>
#include <linux/of.h>
#include <linux/of_device.h>
#include <linux/platform_device.h>
#include <linux/seq_file.h>
#include <linux/soc/mediatek/mtk-cmdq.h>
#include <linux/workqueue.h>

#include "mtk_ddp_comp.h"
#include "mtk_drm_drv.h"
#include "mtk_disp_mydummy.h"

/* =====================  D1：暫存器、driver data、資料結構  ===================== */

/* 暫存器跟 mtk_disp_ccorr.c 一樣，因為是同一顆硬體 */
#define DISP_CCORR_EN			0x0000
#define CCORR_EN				BIT(0)
#define DISP_CCORR_CFG			0x0020
#define CCORR_RELAY_MODE			BIT(0)
#define CCORR_ENGINE_EN				BIT(1)
#define CCORR_GAMMA_OFF				BIT(2)
#define DISP_CCORR_SIZE			0x0030
#define DISP_CCORR_COEF(n)		(0x0080 + 4 * (n))	/* n = 0~4 */

/* 自己新增 trace 的 MACRO*/
#define MYDUMMY_TRACE(dev, fmt, ...) \
	dev_info(dev, "[mydummy] %s " fmt "\n", __func__, ##__VA_ARGS__)


struct mtk_disp_mydummy_data {
    unsigned int matrix_bits;
};

static const struct mtk_disp_mydummy_data mt8196_mydummy_driver_data = {
    .matrix_bits = 11,
};


/* 自己想要新增的效果
 * RELAY: 直接通過，沒有特效
 * gray: 灰階
 * rainbow: 瘋狂世界
 */
enum mydummy_effect {
	EFFECT_RELAY,
	EFFECT_GRAY,
	EFFECT_RAINBOW,
};

static const char * const effect_name[] = {
	[EFFECT_RELAY]		= "relay",
	[EFFECT_GRAY]		= "gray",
	[EFFECT_RAINBOW]	= "rainbow",
};

struct mtk_disp_mydummy {
	struct clk *clk;
	void __iomem *regs;

	struct cmdq_client_reg cmdq_reg;
	const struct mtk_disp_mydummy_data *data;
    
	struct device *dev;         /* 給 MACRO 印 log 用的*/

	struct mutex lock;		    /* 保護下面三個 */
	bool running;	            /* start~stop 之間才能碰 HW */
	enum mydummy_effect	effect;
	int hue;		            /* 彩虹目前的角度 */

	struct delayed_work		rainbow_work;
	struct dentry			*debugfs;
};

// 以下還沒有trace
/* =====================  D2：顏色矩陣  ===================== */

/*
 * 係數格式（照 mtk_ccorr_ctm_set() 換算的結果）：
 * bit (matrix_bits + 1) 是正負號，下面是大小，1.0 = BIT(matrix_bits)。
 */
static u32 mydummy_coef(struct mtk_disp_mydummy *dummy, s32 milli)
{
	unsigned int bits = dummy->data->matrix_bits;
	u32 mag = min_t(u32, abs(milli) * BIT(bits) / 1000, GENMASK(bits, 0));

	return milli < 0 ? BIT(bits + 1) | mag : mag;
}

/* m[] 是 3x3 矩陣（千分之一為單位），列順序是 R、G、B 的輸出 */
static void mydummy_write_matrix(struct mtk_disp_mydummy *dummy, const s32 m[9])
{
	u32 c[9];
	int i;

	for (i = 0; i < 9; i++)
		c[i] = mydummy_coef(dummy, m[i]);

	writel(c[0] << 16 | c[1], dummy->regs + DISP_CCORR_COEF(0));
	writel(c[2] << 16 | c[3], dummy->regs + DISP_CCORR_COEF(1));
	writel(c[4] << 16 | c[5], dummy->regs + DISP_CCORR_COEF(2));
	writel(c[6] << 16 | c[7], dummy->regs + DISP_CCORR_COEF(3));
	writel(c[8] << 16, dummy->regs + DISP_CCORR_COEF(4));
}

/* 灰階：每個輸出都是 Rec.709 的亮度 0.2126 R + 0.7152 G + 0.0722 B */
static const s32 gray_matrix[9] = {
	213, 715, 72,
	213, 715, 72,
	213, 715, 72,
};

/*
 * 色相旋轉 hue 度（保持亮度的標準公式）。
 * 每格 = k0 + kc * cos + ks * sin，k 的單位是千分之一。
 */
static const s16 hue_k[9][3] = {
	{ 213,  787, -213 }, { 715, -715, -715 }, {  72,  -72,  928 },
	{ 213, -213,  143 }, { 715,  285,  140 }, {  72,  -72, -283 },
	{ 213, -213, -787 }, { 715, -715,  715 }, {  72,  928,   72 },
};

static void mydummy_hue_matrix(int hue, s32 m[9])
{
	s32 c = fixp_cos16(hue);	/* Q15：-0x7fff ~ 0x7fff */
	s32 s = fixp_sin16(hue);
	int i;

	for (i = 0; i < 9; i++)
		m[i] = hue_k[i][0] +
		       div_s64((s64)hue_k[i][1] * c + (s64)hue_k[i][2] * s, 0x7fff);
}

/* 把目前的效果寫進硬體。呼叫前要拿著 lock，而且 running 必須是 true */
static void mydummy_apply_locked(struct mtk_disp_mydummy *dummy)
{
	u32 cfg = CCORR_ENGINE_EN | CCORR_GAMMA_OFF;
	s32 m[9];

	switch (dummy->effect) {
	case EFFECT_GRAY:
		mydummy_write_matrix(dummy, gray_matrix);
		break;
	case EFFECT_RAINBOW:
		mydummy_hue_matrix(dummy->hue, m);
		mydummy_write_matrix(dummy, m);
		break;
	default:
		cfg |= CCORR_RELAY_MODE;	/* 不做運算，資料原樣通過 */
		break;
	}
	writel(cfg, dummy->regs + DISP_CCORR_CFG);
}

/* 彩虹：每 33 ms 轉 3 度，大約 4 秒轉一圈 */
static void mydummy_rainbow_work(struct work_struct *work)
{
	struct mtk_disp_mydummy *dummy = container_of(to_delayed_work(work),
					     struct mtk_disp_mydummy, rainbow_work);

	mutex_lock(&dummy->lock);
	if (dummy->running && dummy->effect == EFFECT_RAINBOW) {
		dummy->hue = (dummy->hue + 3) % 360;
		mydummy_apply_locked(dummy);
		schedule_delayed_work(&dummy->rainbow_work, msecs_to_jiffies(33));
	}
	mutex_unlock(&dummy->lock);
}

/* =====================  D3：vtable 的 callback  ===================== */

int mydummy_clk_enable(struct device *dev)
{
	struct mtk_disp_mydummy *dummy = dev_get_drvdata(dev);

	MYDUMMY_TRACE(dev, "");
	return clk_prepare_enable(dummy->clk);
}

void mydummy_clk_disable(struct device *dev)
{
	struct mtk_disp_mydummy *dummy = dev_get_drvdata(dev);

	MYDUMMY_TRACE(dev, "");
	clk_disable_unprepare(dummy->clk);
}

void mydummy_config(struct device *dev, unsigned int w, unsigned int h,
		    unsigned int vrefresh, unsigned int bpc,
		    struct cmdq_pkt *cmdq_pkt)
{
	struct mtk_disp_mydummy *dummy = dev_get_drvdata(dev);

	MYDUMMY_TRACE(dev, "w=%u h=%u cmdq=%s", w, h, cmdq_pkt ? "GCE" : "CPU");

	/* CCORR 的 SIZE 也是 w 在高 16 bit */
	mtk_ddp_write(cmdq_pkt, w << 16 | h, &dummy->cmdq_reg, dummy->regs,
		      DISP_CCORR_SIZE);
	mtk_ddp_write(cmdq_pkt, CCORR_ENGINE_EN | CCORR_RELAY_MODE | CCORR_GAMMA_OFF,
		      &dummy->cmdq_reg, dummy->regs, DISP_CCORR_CFG);
}

void mydummy_start(struct device *dev)
{
	struct mtk_disp_mydummy *dummy = dev_get_drvdata(dev);

	MYDUMMY_TRACE(dev, "effect=%s", effect_name[dummy->effect]);

	mutex_lock(&dummy->lock);
	writel(CCORR_EN, dummy->regs + DISP_CCORR_EN);
	dummy->running = true;
	mydummy_apply_locked(dummy);	/* 關掉再開，效果要接著生效 */
	if (dummy->effect == EFFECT_RAINBOW)
		schedule_delayed_work(&dummy->rainbow_work, 0);
	mutex_unlock(&dummy->lock);
}

void mydummy_stop(struct device *dev)
{
	struct mtk_disp_mydummy *dummy = dev_get_drvdata(dev);

	MYDUMMY_TRACE(dev, "");

	mutex_lock(&dummy->lock);
	dummy->running = false;		/* 之後 debugfs、work 都不能再碰暫存器 */
	writel_relaxed(0x0, dummy->regs + DISP_CCORR_EN);
	mutex_unlock(&dummy->lock);

	/* work 也會拿 lock，所以要在放掉 lock 之後才等它結束 */
	cancel_delayed_work_sync(&dummy->rainbow_work);
}

/* =====================  D4：debugfs  ===================== */

static int mydummy_effect_show(struct seq_file *s, void *unused)
{
	struct mtk_disp_mydummy *dummy = s->private;
	int i;

	for (i = 0; i < ARRAY_SIZE(effect_name); i++)
		seq_printf(s, i == dummy->effect ? "[%s] " : "%s ", effect_name[i]);
	seq_puts(s, "\n");
	return 0;
}

static int mydummy_effect_open(struct inode *inode, struct file *file)
{
	return single_open(file, mydummy_effect_show, inode->i_private);
}

static ssize_t mydummy_effect_write(struct file *file, const char __user *ubuf,
				    size_t len, loff_t *pos)
{
	struct mtk_disp_mydummy *dummy = ((struct seq_file *)file->private_data)->private;
	char buf[16] = {};
	int i;

	if (copy_from_user(buf, ubuf, min(len, sizeof(buf) - 1)))
		return -EFAULT;

	i = sysfs_match_string(effect_name, strim(buf));
	if (i < 0)
		return i;

	MYDUMMY_TRACE(dummy->dev, "%s -> %s (running=%d)", effect_name[dummy->effect],
		      effect_name[i], dummy->running);

	mutex_lock(&dummy->lock);
	dummy->effect = i;
	if (dummy->running) {		/* 螢幕關著時只記下來，等 start 再套用 */
		mydummy_apply_locked(dummy);
		if (i == EFFECT_RAINBOW)
			schedule_delayed_work(&dummy->rainbow_work, 0);
	}
	mutex_unlock(&dummy->lock);

	return len;
}

static const struct file_operations mydummy_effect_fops = {
	.owner		= THIS_MODULE,
	.open		= mydummy_effect_open,
	.read		= seq_read,
	.write		= mydummy_effect_write,
	.llseek		= seq_lseek,
	.release	= single_release,
};

static int mydummy_regs_show(struct seq_file *s, void *unused)
{
	struct mtk_disp_mydummy *dummy = s->private;
	int i;

	mutex_lock(&dummy->lock);
	if (!dummy->running) {		/* 電源 / clock 可能是關的，讀了會卡死 */
		seq_puts(s, "display is off\n");
		goto out;
	}
	seq_printf(s, "EN   0x%08x\n", readl(dummy->regs + DISP_CCORR_EN));
	seq_printf(s, "CFG  0x%08x\n", readl(dummy->regs + DISP_CCORR_CFG));
	seq_printf(s, "SIZE 0x%08x\n", readl(dummy->regs + DISP_CCORR_SIZE));
	for (i = 0; i < 5; i++)
		seq_printf(s, "COEF%d 0x%08x\n", i, readl(dummy->regs + DISP_CCORR_COEF(i)));
out:
	mutex_unlock(&dummy->lock);
	return 0;
}
DEFINE_SHOW_ATTRIBUTE(mydummy_regs);
// 以上還沒有trace








/* =====================  D5：probe 與 component  ===================== */
static int mtk_disp_mydummy_bind(struct device *dev, struct device *master,
			       void *data)
{
    MYDUMMY_TRACE(dev, "master=%s", dev_name(master));
	return 0;
}

static void mtk_disp_mydummy_unbind(struct device *dev, struct device *master,
				  void *data)
{
    MYDUMMY_TRACE(dev, "");
}

static const struct component_ops mtk_disp_mydummy_component_ops = {
	.bind	= mtk_disp_mydummy_bind,
	.unbind	= mtk_disp_mydummy_unbind,
};

static int mtk_disp_mydummy_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
    struct mtk_disp_mydummy *priv;
	int ret;

	priv = devm_kzalloc(dev, sizeof(*priv), GFP_KERNEL);
	if (!priv)
		return -ENOMEM;

    priv->dev = dev;
    // 這邊of_device_get_match_data我不太確定，claude如果你有讀到，每次都可以提一下
	priv->data = of_device_get_match_data(dev);
	MYDUMMY_TRACE(dev, "matrix_bits=%u", priv->data->matrix_bits);

	priv->clk = devm_clk_get(dev, NULL);
    if (IS_ERR(priv->clk))
		return dev_err_probe(dev, PTR_ERR(priv->clk), "failed to get clk\n");

    priv->regs = devm_platform_ioremap_resource(pdev, 0);
    if (IS_ERR(priv->regs))
		return dev_err_probe(dev, PTR_ERR(priv->regs), "failed to ioremap\n");


    /* MT8196 沒有 mediatek,gce-client-reg，這裡會填 pa_base 給 GCE 用 */
    // &priv->reg 這個虛擬address只有CPU看得懂，GCE只看得懂實體address
    // 所以probe時，DTS讀reg實際地址放到priv->cmdq_reg
    // 要把讓GCE知道要寫哪個register在CCORR1硬體上

    // priv->reg 虛擬地址
    // priv->cmdq_reg 實際地址
	ret = cmdq_dev_get_client_reg(dev, &priv->cmdq_reg, 0);
	if (ret)
		return dev_err_probe(dev, ret, "failed to get cmdq client reg\n");

    // 這個mutex就是軟體的mutex鎖
	mutex_init(&priv->lock);
	INIT_DELAYED_WORK(&priv->rainbow_work, mydummy_rainbow_work);

    // 把priv(mtk_disp_mydummy) 存到
    // platform_device -> device 裡的 void *driver_data
	platform_set_drvdata(pdev, priv);
    priv->debugfs = debugfs_create_dir("mydummy", NULL);
	debugfs_create_file("effect", 0644, priv->debugfs, priv, &mydummy_effect_fops);
	debugfs_create_file("regs", 0444, priv->debugfs, priv, &mydummy_regs_fops);

    /* 報到：等 mediatek-drm（DISPSYS0 那份）的 master bind */
	ret = component_add(dev, &mtk_disp_mydummy_component_ops);
	if (ret) {
		debugfs_remove_recursive(priv->debugfs);
		return dev_err_probe(dev, ret, "failed to add component\n");
	}

	return 0;
}

static int mtk_disp_mydummy_remove(struct platform_device *pdev)
{
    struct mtk_disp_mydummy *priv = platform_get_drvdata(pdev);
	component_del(&pdev->dev, &mtk_disp_mydummy_component_ops);
    cancel_delayed_work_sync(&priv->rainbow_work);
	debugfs_remove_recursive(priv->debugfs);
	return 0;
}

static const struct of_device_id mydummy_dt_match[] = {
    { .compatible = "mediatek,mt8196-disp-mydummy", .data = &mt8196_mydummy_driver_data},
    {},
};
MODULE_DEVICE_TABLE(of, mydummy_dt_match);

struct platform_driver mtk_disp_mydummy_driver = {
    .probe  = mtk_disp_mydummy_probe,
    .remove = mtk_disp_mydummy_remove,
    .driver = {
        .name = "mediatek-disp-mydummy",
        .of_match_table = mydummy_dt_match,
    },
};