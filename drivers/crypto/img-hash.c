/*
* Cryptographic API.
*
* Support for Imagination Technologies Hardware Hashing Block
*
* Copyright (c) 2014 Imagination Technologies
* Author:  Will Thomas
*
* This program is free software; you can redistribute it and/or modify
* it under the terms of the GNU General Public License version 2 as published
* by the Free Software Foundation.
*
*	Interface structure taken from omap-sham driver
*
*/

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/clk.h>
#include <linux/platform_device.h>
#include <linux/io.h>
#include <linux/scatterlist.h>
#include <linux/interrupt.h>
#include <linux/of_device.h>
#include <crypto/sha.h>
#include <crypto/md5.h>
#include <crypto/internal/hash.h>

#define MD5_BLOCK_SIZE			64

#define CR_RESET				0
#define CR_RESET_SET			1
#define CR_RESET_UNSET			0

#define CR_MESSAGE_LENGTH_H		0x4
#define CR_MESSAGE_LENGTH_L		0x8

#define	CR_CONTROL				0xc
#define CR_CONTROL_ALGO_MD5		0
#define CR_CONTROL_ALGO_SHA1	1
#define CR_CONTROL_ALGO_SHA224	2
#define CR_CONTROL_ALGO_SHA256	3

#define CR_INTSTAT			0x10
#define CR_INTENAB			0x14
#define CR_INTCLEAR			0x18
#define CR_INT_RESULTS_AVAILABLE	(1<<0)
#define CR_INT_NEW_RESULTS_SET		(1<<1)
#define CR_INT_RESULT_READ_ERR		(1<<2)
#define CR_INT_MESSAGE_WRITE_ERROR	(1<<3)
#define CR_INT_STATUS			(1<<8)

#define CR_RESULT_QUEUE		0x1c
#define CR_RSD0				0x40
#define CR_CORE_REV			0x50
#define CR_CORE_DES1		0x60
#define CR_CORE_DES2		0x70

#define DRIVER_FLAGS_BUSY		(1<<0)
#define DRIVER_FLAGS_FINAL		(1<<1)
#define DRIVER_FLAGS_DMA_ACTIVE		(1<<2)
#define DRIVER_FLAGS_OUTPUT_READY	(1<<3)
#define DRIVER_FLAGS_INIT		(1<<4)
#define DRIVER_FLAGS_CPU		(1<<5)
#define DRIVER_FLAGS_DMA_READY	(1<<6)
#define DRIVER_FLAGS_ERROR		(1<<7)
#define DRIVER_FLAGS_SG			(1<<8)
#define DRIVER_FLAGS_FINUP		(1<<9)
#define DRIVER_FLAGS_SHA1		(1<<18)
#define DRIVER_FLAGS_SHA224		(1<<19)
#define DRIVER_FLAGS_SHA256		(1<<20)
#define DRIVER_FLAGS_MD5		(1<<21)

#define IMG_BYTE_ORDER_3210		0
#define IMG_BYTE_ORDER_0123		1
#define IMG_BYTE_ORDER_2310		2
#define IMG_BYTE_ORDER_1032		3

#define OP_UPDATE			1
#define OP_FINAL			2

#define IMG_HASH_QUEUE_LENGTH		20
#define IMG_HASH_DMA_THRESHOLD		64

#ifdef __LITTLE_ENDIAN
#define IMG_HASH_BYTE_ORDER		(IMG_BYTE_ORDER_3210)
#else
#define IMG_HASH_BYTE_ORDER		(IMG_BYTE_ORDER_0123)
#endif

struct img_hash_dev;

struct img_hash_request_ctx {
	struct img_hash_dev	*dd;
	u8 digest[SHA256_DIGEST_SIZE] __aligned(sizeof(u32));
	unsigned long		flags;
	size_t			digsize;

	dma_addr_t		dma_addr;
	size_t			dma_ct;

	/* sg root*/
	struct scatterlist	*sgfirst;
	/* walk state */
	struct scatterlist	*sg;
	size_t			nents;
	size_t			offset;
	unsigned int		total;
	size_t			sent;

	unsigned long		op;

	size_t			bufcnt;
	u8 buffer[0] __aligned(sizeof(u32));

};

struct img_hash_ctx {
	struct img_hash_dev	*dd;
	unsigned long		flags;
	struct crypto_shash	*fallback;
};

struct img_hash_dev {
	struct list_head	list;
	unsigned long		phys_base;
	struct device		*dev;
	struct clk		*iclk;
	int			irq;
	void __iomem		*io_base;

	unsigned long		bus_addr;
	unsigned long		cpu_addr;

	spinlock_t		lock;
	int			err;
	struct tasklet_struct	done_task;
	struct tasklet_struct	dma_task;

	unsigned long		flags;
	struct crypto_queue	queue;
	struct ahash_request	*req;

	struct dma_chan		*dma_lch;
	struct dma_slave_config dma_conf;
};

struct img_hash_drv {
	struct list_head dev_list;
	spinlock_t lock;
};

static struct img_hash_drv img_hash = {
	.dev_list = LIST_HEAD_INIT(img_hash.dev_list),
	.lock = __SPIN_LOCK_UNLOCKED(img_hash.lock),
};

static inline u32 img_hash_read(struct img_hash_dev *dd, u32 offset)
{
	return readl_relaxed(dd->io_base + offset);
}

static inline void img_hash_write(struct img_hash_dev *dd,
						u32 offset, u32 value)
{
	writel_relaxed(value, dd->io_base + offset);
}

static inline u32 img_hash_result_queue(struct img_hash_dev *dd)
{
	return be32_to_cpu(img_hash_read(dd, CR_RESULT_QUEUE));
}

static void img_hash_write_ctrl(struct img_hash_dev *dd, int dma)
{
	struct img_hash_request_ctx *ctx = ahash_request_ctx(dd->req);
	u32 cr = IMG_HASH_BYTE_ORDER << 8;

	if (ctx->flags & DRIVER_FLAGS_MD5)
		cr |= CR_CONTROL_ALGO_MD5;
	else if (ctx->flags & DRIVER_FLAGS_SHA1)
		cr |= CR_CONTROL_ALGO_SHA1;
	else if (ctx->flags & DRIVER_FLAGS_SHA224)
		cr |= CR_CONTROL_ALGO_SHA224;
	else if (ctx->flags & DRIVER_FLAGS_SHA256)
		cr |= CR_CONTROL_ALGO_SHA256;
	dev_dbg(dd->dev, "Starting hash process\n");
	img_hash_write(dd, CR_CONTROL, cr);

	/*
	The hardware block requires two cycles between writing the control
	register and writing the first word of data in non DMA mode, to ensure
	the first data write is not grouped in burst with the control register
	write a read is issued to 'flush' the bus. Note, @param dma has no
	other use in this function.
	*/
	if (!dma)
		img_hash_read(dd, CR_CONTROL);
}

static int img_hash_xmit_cpu(struct img_hash_dev *dd, const u8 *buf,
				size_t length, int final)
{
	int count, len32;
	const u32 *buffer = (const u32 *)buf;

	dev_dbg(dd->dev, "xmit_cpu:  length: %u\n", length);

	if (final)
		dd->flags |= DRIVER_FLAGS_FINAL;

	dd->flags |= DRIVER_FLAGS_CPU;

	len32 = DIV_ROUND_UP(length, sizeof(u32));
	count = 0;
	len32 = len32;
	for (count = 0; count < len32; count++)
		writel_relaxed(buffer[count], (u32 *)dd->cpu_addr);

	return -EINPROGRESS;
}

static int img_hash_update_cpu(struct img_hash_dev *dd)
{
	struct img_hash_request_ctx *ctx = ahash_request_ctx(dd->req);
	int bufcnt;

	ctx->bufcnt = sg_copy_to_buffer(dd->req->src, sg_nents(ctx->sg),
				ctx->buffer, dd->req->nbytes);

	ctx->total = dd->req->nbytes;
	bufcnt = dd->req->nbytes;
	ctx->bufcnt = 0;

	img_hash_write_ctrl(dd, 0);

	return img_hash_xmit_cpu(dd, ctx->buffer, bufcnt, 1);
}

static int img_hash_copy_ready_hash(struct ahash_request *req)
{
	struct img_hash_request_ctx *ctx = ahash_request_ctx(req);

	if (!req->result)
		return -EINVAL;

	memcpy(req->result, ctx->digest, ctx->digsize);

	return 0;
}

static int img_hash_finish(struct ahash_request *req)
{
	return img_hash_copy_ready_hash(req);
}

static void img_hash_copy_hash(struct ahash_request *req)
{
	struct img_hash_request_ctx *ctx = ahash_request_ctx(req);
	u32 *hash = (u32 *) ctx->digest;
	int i;

	for (i = (ctx->digsize / sizeof(u32)) - 1; i >= 0; i--)
		hash[i] = img_hash_result_queue(ctx->dd);
}

static void img_hash_finish_req(struct ahash_request *req, int err)
{
	struct img_hash_request_ctx *ctx = ahash_request_ctx(req);
	struct img_hash_dev *dd =  ctx->dd;

	if (!err) {
		img_hash_copy_hash(req);
		if (DRIVER_FLAGS_FINAL & dd->flags)
			err = img_hash_finish(req);
	} else {
		ctx->flags |= DRIVER_FLAGS_ERROR;
	}

	dd->flags &= ~(DRIVER_FLAGS_DMA_READY | DRIVER_FLAGS_OUTPUT_READY |
		DRIVER_FLAGS_CPU | DRIVER_FLAGS_BUSY | DRIVER_FLAGS_FINAL);

	clk_disable_unprepare(dd->iclk);

	if (req->base.complete)
		req->base.complete(&req->base, err);

	tasklet_schedule(&dd->done_task);
}

static void img_hash_dma_callback(void *data)
{
	struct img_hash_dev *dd = (struct img_hash_dev *) data;
	struct img_hash_request_ctx *ctx = ahash_request_ctx(dd->req);

	if (ctx->bufcnt) {
		img_hash_xmit_cpu(dd, ctx->buffer, ctx->bufcnt, 0);
		ctx->bufcnt = 0;
	}
	if (ctx->sg)
		tasklet_schedule(&dd->dma_task);
}

static int img_hash_update_dma(struct img_hash_dev *dd)
{
	struct img_hash_request_ctx *ctx = ahash_request_ctx(dd->req);

	img_hash_write_ctrl(dd, 1);

	pr_debug("xmit dma size: %d\n", ctx->total);

	if (ctx->flags & DRIVER_FLAGS_FINUP && !ctx->total)
		dd->flags |= DRIVER_FLAGS_FINAL;

	dd->flags |= DRIVER_FLAGS_DMA_ACTIVE | DRIVER_FLAGS_FINAL;

	tasklet_schedule(&dd->dma_task);

	return -EINPROGRESS;

}

static int img_hash_update_req(struct img_hash_dev *dd)
{
	struct ahash_request *req = dd->req;
	int err = 0;

	if (req->nbytes < IMG_HASH_DMA_THRESHOLD)
		err = img_hash_update_cpu(dd);
	else
		err = img_hash_update_dma(dd);

	return err;
}

static int img_hash_final_req(struct img_hash_dev *dd)
{
	struct ahash_request *req = dd->req;
	struct img_hash_request_ctx *ctx = ahash_request_ctx(req);
	int err = 0;
	int count = ctx->bufcnt;

	ctx->bufcnt = 0;

	if (req->nbytes  >= IMG_HASH_DMA_THRESHOLD) {
		ctx->bufcnt = 0;
		err = img_hash_update_dma(dd);
	} else {
		err = img_hash_xmit_cpu(dd, ctx->buffer, count, 1);
	}

	return err;
}

static int img_hash_hw_init(struct img_hash_dev *dd)
{
	unsigned long long nbits;
	u32 u, l;

	clk_prepare_enable(dd->iclk);

	img_hash_write(dd, CR_RESET, CR_RESET_SET);
	img_hash_write(dd, CR_RESET, CR_RESET_UNSET);
	img_hash_write(dd, CR_INTENAB, CR_INT_NEW_RESULTS_SET);

	nbits = (dd->req->nbytes << 3);
	u = nbits >> 32;
	l = nbits & 0x0000FFFF;
	img_hash_write(dd, CR_MESSAGE_LENGTH_H, u);
	img_hash_write(dd, CR_MESSAGE_LENGTH_L, l);

	if (!(DRIVER_FLAGS_INIT & dd->flags)) {
		dd->flags |= DRIVER_FLAGS_INIT;
		dd->err = 0;
	}
	pr_debug("hw initialized, nbits: %llx\n", nbits);
	return 0;
}

static int img_hash_init(struct ahash_request *req)
{
	struct crypto_ahash *tfm = crypto_ahash_reqtfm(req);
	struct img_hash_ctx *tctx = crypto_ahash_ctx(tfm);
	struct img_hash_request_ctx *ctx = ahash_request_ctx(req);
	struct img_hash_dev *dd = NULL;
	struct img_hash_dev *tmp;

	spin_lock_bh(&img_hash.lock);
	if (!tctx->dd) {
		list_for_each_entry(tmp, &img_hash.dev_list, list) {
			dd = tmp;
			break;
		}
		tctx->dd = dd;

	} else {
		dd = tctx->dd;
	}

	spin_unlock_bh(&img_hash.lock);
	ctx->dd = dd;
	ctx->flags = 0;
	ctx->digsize = crypto_ahash_digestsize(tfm);

	switch (ctx->digsize) {
	case SHA1_DIGEST_SIZE:
		ctx->flags |= DRIVER_FLAGS_SHA1;
		break;
	case SHA256_DIGEST_SIZE:
		ctx->flags |= DRIVER_FLAGS_SHA256;
		break;
	case SHA224_DIGEST_SIZE:
		ctx->flags |= DRIVER_FLAGS_SHA224;
		break;
	case MD5_DIGEST_SIZE:
		ctx->flags |= DRIVER_FLAGS_MD5;
		break;
	default:
		return -EINVAL;
	}

	ctx->bufcnt = 0;
	ctx->offset = 0;
	ctx->sent = 0;
	return 0;

}

static int img_hash_handle_queue(struct img_hash_dev *dd,
				struct ahash_request *req)
{
	struct crypto_async_request *async_req, *backlog;
	struct img_hash_request_ctx *ctx;
	unsigned long flags;
	int err = 0, res = 0;

	spin_lock_irqsave(&dd->lock, flags);

	if (req)
		res = ahash_enqueue_request(&dd->queue, req);

	if (DRIVER_FLAGS_BUSY & dd->flags) {
		spin_unlock_irqrestore(&dd->lock, flags);
		return res;
	}

	backlog = crypto_get_backlog(&dd->queue);
	async_req = crypto_dequeue_request(&dd->queue);
	if (async_req)
		dd->flags |= DRIVER_FLAGS_BUSY;

	spin_unlock_irqrestore(&dd->lock, flags);

	if (!async_req)
		return res;

	if (backlog)
		backlog->complete(backlog, -EINPROGRESS);

	req = ahash_request_cast(async_req);
	dd->req = req;
	ctx = ahash_request_ctx(req);

	dev_info(dd->dev, "handling new req, op: %lu, nbytes: %d\n",
						ctx->op, req->nbytes);

	err = img_hash_hw_init(dd);

	if (err)
		goto err1;

	if (ctx->op == OP_UPDATE) {
		err = img_hash_update_req(dd);
		if (err != -EINPROGRESS && (ctx->flags & DRIVER_FLAGS_FINUP))
			/* update does not call final so must here */
			err = img_hash_final_req(dd);
	} else if (ctx->op == OP_FINAL) {
		err = img_hash_final_req(dd);
	}

err1:
	if (err != -EINPROGRESS)
		/* done_task will not finish so do it here */
		img_hash_finish_req(req, err);

	return res;
}

static int img_hash_enqueue(struct ahash_request *req, unsigned int op)
{
	struct img_hash_request_ctx *ctx = ahash_request_ctx(req);
	struct img_hash_ctx *tctx = crypto_tfm_ctx(req->base.tfm);
	struct img_hash_dev *dd = tctx->dd;

	ctx->op = op;

	return img_hash_handle_queue(dd, req);
}

static int img_hash_update(struct ahash_request *req)
{
	struct img_hash_request_ctx *ctx = ahash_request_ctx(req);

	ctx->total = req->nbytes;
	ctx->sg = req->src;
	ctx->sgfirst = req->src;
	ctx->nents = sg_nents(ctx->sg);

	if (ctx->flags & DRIVER_FLAGS_FINUP) {
		if (ctx->total < IMG_HASH_DMA_THRESHOLD)
			ctx->flags |= DRIVER_FLAGS_CPU;
	}
	return img_hash_enqueue(req, OP_UPDATE);
}

static int img_hash_final(struct ahash_request *req)
{
	struct img_hash_request_ctx *ctx = ahash_request_ctx(req);

	ctx->flags |= DRIVER_FLAGS_FINUP;

	if (ctx->flags & DRIVER_FLAGS_ERROR)
		return 0;

	if (ctx->bufcnt)
		return img_hash_enqueue(req, OP_FINAL);

	return img_hash_finish(req);
}

static int img_hash_finup(struct ahash_request *req)
{
	struct img_hash_request_ctx *ctx = ahash_request_ctx(req);
	int err1, err2;

	ctx->flags |= DRIVER_FLAGS_FINUP;

	err1 = img_hash_update(req);
	if (err1 == -EINPROGRESS || err1 == -EBUSY)
		return err1;
	err2 = img_hash_final(req);
	return err1 ?: err2;
}

static int img_hash_digest(struct ahash_request *req)
{
	return img_hash_init(req) ?: img_hash_finup(req);
}

static int img_cra_hash_init_alg(struct crypto_tfm *tfm,
					const char *base_alg_name)
{
	struct img_hash_ctx *ctx = crypto_tfm_ctx(tfm);
	const char *alg_name = crypto_tfm_alg_name(tfm);
	int err = -ENOMEM;

	ctx->fallback = crypto_alloc_shash(alg_name, 0,
						CRYPTO_ALG_NEED_FALLBACK);
	if (IS_ERR(ctx->fallback)) {
		pr_err("Could not load fallback driver.\n");
		err = PTR_ERR(ctx->fallback);
		goto err;
	}
	crypto_ahash_set_reqsize(__crypto_ahash_cast(tfm),
					sizeof(struct img_hash_request_ctx) +
					IMG_HASH_DMA_THRESHOLD);

	return 0;

err:
	return err;
}

static int img_cra_sha1_init(struct crypto_tfm *tfm)
{
	return img_cra_hash_init_alg(tfm, "sha1");
}

static int img_cra_sha224_init(struct crypto_tfm *tfm)
{
	return img_cra_hash_init_alg(tfm, "sha224");
}

static int img_cra_sha256_init(struct crypto_tfm *tfm)
{
	return img_cra_hash_init_alg(tfm, "sha256");
}

static int img_cra_md5_init(struct crypto_tfm *tfm)
{
	return img_cra_hash_init_alg(tfm, "md5");
}

static void img_hash_cra_exit(struct crypto_tfm *tfm)
{
	struct img_hash_ctx *tctx = crypto_tfm_ctx(tfm);

	crypto_free_shash(tctx->fallback);
}

static irqreturn_t img_irq_handler(int irq, void *dev_id)
{
	struct img_hash_dev *dd = dev_id;
	u32 reg;

	reg = img_hash_read(dd, CR_INTSTAT);
	if (reg & CR_INT_NEW_RESULTS_SET) {
		img_hash_write(dd, CR_INTCLEAR, 0xF);
		dev_dbg(dd->dev, "IRQ CR_INT_NEW_RESULTS_SET\n");
		if (DRIVER_FLAGS_BUSY & dd->flags) {
			dd->flags |= DRIVER_FLAGS_OUTPUT_READY;
			if (!(DRIVER_FLAGS_CPU & dd->flags))
				dd->flags |= DRIVER_FLAGS_DMA_READY;
			tasklet_schedule(&dd->done_task);
		} else {
			dev_warn(dd->dev,
				"HASH interrupt when no active requests.\n");
		}

	} else if (reg & CR_INT_RESULTS_AVAILABLE) {
		dev_warn(dd->dev, "IRQ CR_INT_RESULTS_AVAILABLE\n");
		img_hash_write(dd, CR_INTCLEAR, 0xF);
	}  else if (reg & CR_INT_RESULT_READ_ERR) {
		dev_warn(dd->dev, "IRQ CR_INT_RESULT_READ_ERR\n");
		img_hash_write(dd, CR_INTCLEAR, 0xF);
	}  else if (reg & CR_INT_MESSAGE_WRITE_ERROR) {
		dev_warn(dd->dev, "IRQ CR_INT_MESSAGE_WRITE_ERROR\n");
		img_hash_write(dd, CR_INTCLEAR, 0xF);
	}
	return IRQ_HANDLED;
}

static struct ahash_alg img_algs[] = {
{
	.init = (void *)img_hash_init,
	.update = (void *)img_hash_update,
	.final = (void *)img_hash_final,
	.finup = (void *)img_hash_finup,
	.digest = (void *)img_hash_digest,
	.halg = {
		.digestsize = MD5_DIGEST_SIZE,
		.base = {
			.cra_name = "md5",
			.cra_driver_name = "img-md5",
			.cra_priority = 301,
			.cra_flags =
			CRYPTO_ALG_ASYNC |
			CRYPTO_ALG_NEED_FALLBACK,
			.cra_blocksize = MD5_BLOCK_SIZE,
			.cra_ctxsize = sizeof(struct img_hash_ctx),
			.cra_init = img_cra_md5_init,
			.cra_exit = img_hash_cra_exit,
			.cra_module = THIS_MODULE,
			}
		}
},
{
	.init = (void *)img_hash_init,
	.update = (void *)img_hash_update,
	.final = (void *)img_hash_final,
	.finup = (void *)img_hash_finup,
	.digest = (void *)img_hash_digest,
	.halg = {
		.digestsize = SHA1_DIGEST_SIZE,
		.base = {
			.cra_name = "sha1",
			.cra_driver_name = "img-sha1",
			.cra_priority = 3000,
			.cra_flags =
			CRYPTO_ALG_ASYNC |
			CRYPTO_ALG_NEED_FALLBACK,
			.cra_blocksize = SHA1_BLOCK_SIZE,
			.cra_ctxsize = sizeof(struct img_hash_ctx),
			.cra_init = img_cra_sha1_init,
			.cra_exit = img_hash_cra_exit,
			.cra_module = THIS_MODULE,
			}
		}
},
{
	.init = (void *)img_hash_init,
	.update = (void *)img_hash_update,
	.final = (void *)img_hash_final,
	.finup = (void *)img_hash_finup,
	.digest = (void *)img_hash_digest,
	.halg = {
		.digestsize = SHA224_DIGEST_SIZE,
		.base = {
			.cra_name = "sha224",
			.cra_driver_name = "img-sha224",
			.cra_priority = 3000,
			.cra_flags =
			CRYPTO_ALG_ASYNC |
			CRYPTO_ALG_NEED_FALLBACK,
			.cra_blocksize = SHA224_BLOCK_SIZE,
			.cra_ctxsize = sizeof(struct img_hash_ctx),
			.cra_init = img_cra_sha224_init,
			.cra_exit = img_hash_cra_exit,
			.cra_module = THIS_MODULE,
			}
		}
},
{
	.init = (void *)img_hash_init,
	.update = (void *)img_hash_update,
	.final = (void *)img_hash_final,
	.finup = (void *)img_hash_finup,
	.digest = (void *)img_hash_digest,
	.halg = {
		.digestsize = SHA256_DIGEST_SIZE,
		.base = {
			.cra_name = "sha256",
			.cra_driver_name = "img-sha256",
			.cra_priority = 301,
			.cra_flags =
			CRYPTO_ALG_ASYNC |
			CRYPTO_ALG_NEED_FALLBACK,
			.cra_blocksize = SHA256_BLOCK_SIZE,
			.cra_ctxsize = sizeof(struct img_hash_ctx),
			.cra_init = img_cra_sha256_init,
			.cra_exit = img_hash_cra_exit,
			.cra_module = THIS_MODULE,
			}
		}
}
};

static int img_register_algs(struct img_hash_dev *dd)
{
	int i, err;

	for (i = 0; i < ARRAY_SIZE(img_algs); i++) {
		err = crypto_register_ahash(&img_algs[i]);
		if (err)
			goto err_reg;
	}
	return 0;

err_reg:
	for (; i--; )
		crypto_unregister_ahash(&img_algs[i]);

	return err;
}

static int img_unregister_algs(struct img_hash_dev *dd)
{
	int i;

	for (i = 0; i < ARRAY_SIZE(img_algs); i++)
		crypto_unregister_ahash(&img_algs[i]);
	return 0;
}

static int img_hash_update_dma_stop(struct img_hash_dev *dd)
{
	struct img_hash_request_ctx *ctx = ahash_request_ctx(dd->req);

	if (ctx->flags & DRIVER_FLAGS_SG)
		dma_unmap_sg(dd->dev, ctx->sg, ctx->dma_ct, DMA_TO_DEVICE);

	return 0;
}

static void img_hash_done_task(unsigned long data)
{
	struct img_hash_dev *dd = (struct img_hash_dev *) data;
	int err = 0;

	if (!(DRIVER_FLAGS_BUSY & dd->flags)) {
		img_hash_handle_queue(dd, NULL);
		return;
	}

	if (DRIVER_FLAGS_CPU & dd->flags) {
		if (DRIVER_FLAGS_OUTPUT_READY & dd->flags) {
			dd->flags &= ~DRIVER_FLAGS_OUTPUT_READY;
			goto finish;
		}
	} else if (DRIVER_FLAGS_DMA_READY & dd->flags) {
		if (DRIVER_FLAGS_DMA_ACTIVE & dd->flags) {
			dd->flags &= ~DRIVER_FLAGS_DMA_ACTIVE;
			img_hash_update_dma_stop(dd);
			if (dd->err) {
				err = dd->err;
				goto finish;
			}
		}
		if (DRIVER_FLAGS_OUTPUT_READY & dd->flags) {
			dd->flags &= ~(DRIVER_FLAGS_DMA_READY |
					DRIVER_FLAGS_OUTPUT_READY);
			goto finish;
		}
	}
	return;

finish:
	img_hash_finish_req(dd->req, err);
}

static void img_hash_xmit_dma(struct img_hash_dev *dd, struct scatterlist *sg)
{
	struct dma_async_tx_descriptor *desc;
	struct img_hash_request_ctx *ctx = ahash_request_ctx(dd->req);

	ctx->dma_ct = dma_map_sg(dd->dev, sg, 1, DMA_MEM_TO_DEV);
	if (ctx->dma_ct == 0) {
		dev_err(dd->dev, "Invalid DMA sg\n");
		dd->err = -EINVAL;
		return;
	}

	desc = dmaengine_prep_slave_sg(dd->dma_lch,
					sg,
					ctx->dma_ct,
					DMA_MEM_TO_DEV,
					DMA_PREP_INTERRUPT | DMA_CTRL_ACK);
	if (!desc) {
		dev_err(dd->dev, "Null DMA descriptor\n");
		dd->err = -EINVAL;
		return;
	}
	desc->callback = img_hash_dma_callback;
	desc->callback_param = dd;
	dmaengine_submit(desc);
	dma_async_issue_pending(dd->dma_lch);
}

static void img_hash_dma_task(unsigned long d)
{
	struct img_hash_dev *dd = (struct img_hash_dev *) d;
	struct img_hash_request_ctx *ctx = ahash_request_ctx(dd->req);
	char *addr;
	size_t nbytes, bleft, bsend, len, tbc;
	struct scatterlist tsg;

	if (!ctx->sg)
		return;
	if (!dd)
		pr_err("invalid ptr for dd");

	addr = sg_virt(ctx->sg);
	nbytes = ctx->sg->length - ctx->offset;
	bleft = nbytes % 4;
	bsend = (nbytes / 4);


	if (bsend) {
		sg_init_one(&tsg, addr + ctx->offset , bsend * 4);
		img_hash_xmit_dma(dd, &tsg);
		ctx->sent += bsend * 4;
	}

	if (bleft) {
		ctx->bufcnt = sg_pcopy_to_buffer(ctx->sgfirst, ctx->nents,
					ctx->buffer, bleft, ctx->sent);
		tbc = 0;
		ctx->sg = sg_next(ctx->sg);
		while (ctx->sg && (ctx->bufcnt < 4)) {
			len = ctx->sg->length;
			if (likely(len > (4 - ctx->bufcnt)))
				len = 4 - ctx->bufcnt;
			tbc = sg_pcopy_to_buffer(ctx->sgfirst, ctx->nents,
					ctx->buffer + ctx->bufcnt, len,
					ctx->sent + ctx->bufcnt);
			ctx->bufcnt += tbc;
			if (tbc >= ctx->sg->length) {
				ctx->sg = sg_next(ctx->sg);
				tbc = 0;
			}
		}

		ctx->sent += ctx->bufcnt;
		ctx->offset = tbc;

		if (!bsend)
			img_hash_dma_callback(dd);
	} else {
		ctx->offset = 0;
		ctx->sg = sg_next(ctx->sg);

	}
}

static int img_hash_dma_init(struct img_hash_dev *dd)
{
	int err = -EINVAL;
	dma_cap_mask_t mask;

	dma_cap_zero(mask);
	dma_cap_set(DMA_SLAVE, mask);

	dd->dma_lch = dma_request_slave_channel(dd->dev, "tx");
	dd->dma_conf.direction = DMA_MEM_TO_DEV;
	dd->dma_conf.dst_addr = dd->bus_addr;
	dd->dma_conf.src_addr = dd->bus_addr;
	dd->dma_conf.dst_addr_width = DMA_SLAVE_BUSWIDTH_4_BYTES;
	dd->dma_conf.src_addr_width = DMA_SLAVE_BUSWIDTH_4_BYTES;
	dd->dma_conf.src_maxburst = 16;
	dd->dma_conf.dst_maxburst = 16;
	dd->dma_conf.device_fc = false;

	err = dmaengine_slave_config(dd->dma_lch,  &dd->dma_conf);
	if (err) {
		dev_err(dd->dev, "Couldn't configure DMA slave.\n");
		return err;
	}
	return 0;
}

static const struct of_device_id img_hash_match[] = {
	{ .compatible = "img,img-hash" },
	{}
};

static int img_hash_probe(struct platform_device *pdev)
{
	struct img_hash_dev *dd;
	struct device *d = &pdev->dev;
	struct resource *hash_res;
	unsigned long hash_phys_size;
	int err; u32 *p;
	struct dma_chan	*dma_ch;
	struct device_node *np = pdev->dev.of_node;

	dd = devm_kzalloc(d, sizeof(struct img_hash_dev), GFP_KERNEL);
	if (dd == NULL) {
		err = -ENOMEM;
		goto sha_dev_err;
	}

	dma_ch = devm_kzalloc(d, sizeof(struct dma_chan), GFP_KERNEL);
	if (dma_ch == NULL) {
		err = -ENOMEM;
		goto dma_ch_err;
	}

	dd->dma_lch = dma_ch;
	dd->dev = d;

	platform_set_drvdata(pdev, dd);

	INIT_LIST_HEAD(&dd->list);

	tasklet_init(&dd->done_task, img_hash_done_task, (unsigned long) dd);
	tasklet_init(&dd->dma_task, img_hash_dma_task, (unsigned long) dd);

	crypto_init_queue(&dd->queue, IMG_HASH_QUEUE_LENGTH);

	hash_res = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	if (!hash_res) {
		dev_err(d, "no MEM resource info\n");
		err = -ENODEV;
		goto res_err;
	}

	dd->phys_base = hash_res->start;
	hash_phys_size = resource_size(hash_res);

	dd->irq = platform_get_irq(pdev, 0);
	if (dd->irq < 0) {
		dev_err(d, "no IRQ resource info\n");
		err = dd->irq;
		goto res_err;
	}

	err = devm_request_irq(d, dd->irq, img_irq_handler, IRQF_SHARED,
			"img-hash", dd);
	if (err) {
		dev_err(d, "unable to request img-hash irq\n");
		goto res_err;
	}

	dev_info(d, "using IRQ channel %d\n", dd->irq);

	dd->bus_addr = (int)of_get_property(np, "bus-addr", NULL);
	if (!dd->bus_addr) {
		dev_err(d, "no input bus address info\n");
		goto res_err;
	}
	p = (int *) dd->bus_addr;
	dd->bus_addr = be32_to_cpu(*p);
	dd->cpu_addr = (int)ioremap(dd->bus_addr, 0x4);

	dd->iclk = clk_get(&pdev->dev, "hash_clk");
	if (IS_ERR(dd->iclk)) {
		dev_err(d, "clock initialization failed.\n");
		err = PTR_ERR(dd->iclk);
		goto clk_err;
	}

	dd->io_base = devm_ioremap(d, dd->phys_base, hash_phys_size);
	if (!dd->io_base) {
		dev_err(d, "can't ioremap\n");
		err = -ENOMEM;
		goto hash_io_err;
	}

	err = img_hash_dma_init(dd);
	if (err)
		goto err_dma;

	dev_info(d, "using %s for DMA transfers\n",
			dma_chan_name(dd->dma_lch));

	spin_lock(&img_hash.lock);
	list_add_tail(&dd->list, &img_hash.dev_list);
	spin_unlock(&img_hash.lock);

	err = img_register_algs(dd);
	if (err)
		goto err_algs;
	dev_info(d, "data bus: 0x%lx;\tsize:0x%x\n", dd->bus_addr, 0x4);
	dev_info(d, "base: 0x%lx;\tsize:0x%lx\n", dd->phys_base,
							hash_phys_size);
	dev_info(d,
	"Img MD5/SHA1/SHA224/SHA256 Hardware accelerator initialized\n");

	return 0;

err_algs:
	spin_lock(&img_hash.lock);
	list_del(&dd->list);
	spin_unlock(&img_hash.lock);
	dma_release_channel(dd->dma_lch);
err_dma:
	iounmap(dd->io_base);
hash_io_err:
	clk_put(dd->iclk);
clk_err:
res_err:
	tasklet_kill(&dd->done_task);
dma_ch_err:
sha_dev_err:
	dev_err(d, "initialization failed.\n");
	return err;
}

static void img_hash_dma_cleanup(struct img_hash_dev *dd)
{
	dma_release_channel(dd->dma_lch);
}

static int img_hash_remove(struct platform_device *pdev)
{
	static struct img_hash_dev *dd;

	dd = platform_get_drvdata(pdev);
	if (!dd)
		return -ENODEV;
	spin_lock(&img_hash.lock);
	list_del(&dd->list);
	spin_unlock(&img_hash.lock);

	img_unregister_algs(dd);

	tasklet_kill(&dd->done_task);
	tasklet_kill(&dd->dma_task);
	img_hash_dma_cleanup(dd);

	iounmap(dd->io_base);

	pr_info("Unloaded IMG Hash accelerator driver from the system\n");
	return 0;
}

static struct platform_driver img_hash_driver = {
	.probe		= img_hash_probe,
	.remove		= img_hash_remove,
	.driver		= {
		.owner	= THIS_MODULE,
		.name	= "img-hash",
		.of_match_table	= of_match_ptr(img_hash_match),
	}
};

module_platform_driver(img_hash_driver);

MODULE_LICENSE("GPL v2");
MODULE_DESCRIPTION("Imgtec SHA1/224/256 & MD5 hw accelerator driver");
MODULE_AUTHOR("Will Thomas.");
MODULE_ALIAS("img-hash");

