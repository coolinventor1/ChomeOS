/*
 * Copyright (c) 2015, NVIDIA CORPORATION.  All rights reserved.

 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.

 * This program is distributed in the hope it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License for
 * more details.

 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include <linux/err.h>
#include <linux/io.h>
#include <linux/module.h>
#include <linux/regmap.h>
#include <linux/slab.h>
#include <linux/list.h>

static LIST_HEAD(reg_mfi_list);
static DEFINE_MUTEX(reg_mfi_mutex);

#define MFI_MAX_NAME_LENGTH	32
#define MFI_REGCACHE_MAX	128

struct regmap_mfi_reg {
	u32 addr;
	u32 val;
};

struct regmap_mfi_context {
	char name[MFI_MAX_NAME_LENGTH];
	struct regmap *regmap;
	struct regmap_mfi_reg reg[MFI_REGCACHE_MAX];
	u32 num_used;
	struct list_head list;
};

int regmap_mfi_initialize(void)
{
	INIT_LIST_HEAD(&reg_mfi_list);

	return 0;
}
EXPORT_SYMBOL_GPL(regmap_mfi_initialize);

void regmap_mfi_cb(void *stub)
{
	u32 idx = 0;
	struct regmap_mfi_context *itr = NULL;
	int err = 0;

	mutex_lock(&reg_mfi_mutex);
	list_for_each_entry(itr, &reg_mfi_list, list) {
		if (itr->regmap) {
			for (idx = 0; idx < itr->num_used; idx++) {
				err = regmap_write(itr->regmap,
						itr->reg[idx].addr,
						itr->reg[idx].val);
				if (err)
					pr_err("%s: [%s] regmap write failed\n",
						__func__, itr->name);
			}
		} else {
			pr_err("%s [%s] Unknown device mechanism\n",
				__func__, itr->name);
		}
		itr->num_used = 0;
	}
	mutex_unlock(&reg_mfi_mutex);
}
EXPORT_SYMBOL_GPL(regmap_mfi_cb);

static int regmap_mfi_wr_add(
	struct regmap_mfi_context *mfi_ctx,
	u32 offset, u32 val)
{
	int err = -ENODEV;
	struct regmap_mfi_context *itr = NULL;

	if (mfi_ctx->name == NULL || !strcmp(mfi_ctx->name, "")) {
		err = -EINVAL;
		goto cmfi_wr_add_end;
	}

	mutex_lock(&reg_mfi_mutex);
	list_for_each_entry(itr, &reg_mfi_list, list) {
		if (!strcmp(itr->name, mfi_ctx->name)) {
			if (itr->num_used == MFI_REGCACHE_MAX) {
				err = -ENOSPC;
			} else {
				itr->reg[itr->num_used].addr = offset;
				itr->reg[itr->num_used].val = val;
				itr->num_used++;
				err = 0;
			}
		}
	}
	mutex_unlock(&reg_mfi_mutex);

cmfi_wr_add_end:
	return err;
}

static int regmap_mfi_clear(struct regmap_mfi_context *mfi_ctx)
{
	int err = -ENODEV;
	struct regmap_mfi_context *itr = NULL;

	if (mfi_ctx == NULL)
		return-EINVAL;

	if (mfi_ctx->name == NULL || !strcmp(mfi_ctx->name, ""))
		return -EINVAL;

	mutex_lock(&reg_mfi_mutex);
	list_for_each_entry(itr, &reg_mfi_list, list) {
		if (!strcmp(itr->name, mfi_ctx->name)) {
			if (itr->num_used > 0)
				pr_err("%s [%s] force clear Q pending writes\n",
					__func__, itr->name);
			itr->num_used = 0;
			err = 0;
		}
	}
	mutex_unlock(&reg_mfi_mutex);

	return err;
}

static int regmap_mfi_get_ctx(const struct regmap_config *config,
					struct regmap_mfi_context **mfi_ctx)
{
	struct regmap_mfi_context *itr = NULL;
	struct regmap_mfi_context *new_mfi_ctx = NULL;

	mutex_lock(&reg_mfi_mutex);
	list_for_each_entry(itr, &reg_mfi_list, list)
		if (!strcmp(itr->name, config->name)) {
			pr_err("%s regmap_mfi [%s] already exist!\n",
				__func__, config->name);
			mutex_unlock(&reg_mfi_mutex);
			return -EEXIST;
		}

	new_mfi_ctx = kzalloc(sizeof(struct regmap_mfi_context), GFP_KERNEL);
	if (!new_mfi_ctx) {
		pr_err("%s memory low!\n", __func__);
		mutex_unlock(&reg_mfi_mutex);
		return -ENOMEM;
	}
	memset(new_mfi_ctx, 0, sizeof(struct regmap_mfi_context));
	strncpy(new_mfi_ctx->name, config->name, sizeof(new_mfi_ctx->name));

	*mfi_ctx = new_mfi_ctx;

	return 0;
}

static void regmap_mfi_add_ctx(struct regmap_mfi_context *mfi_ctx,
			struct regmap* regmap)
{
	mutex_lock(&reg_mfi_mutex);
	INIT_LIST_HEAD(&mfi_ctx->list);
	mfi_ctx->regmap = regmap;
	mfi_ctx->num_used = 0;
	list_add(&mfi_ctx->list, &reg_mfi_list);
	mutex_unlock(&reg_mfi_mutex);
}

static int regmap_mfi_gather_write(void *context,
				    const void *reg, size_t reg_size,
				    const void *val, size_t val_size)
{
	struct regmap_mfi_context *ctx = (struct regmap_mfi_context *)context;
	unsigned int offset;
	int ret;

	if (reg_size != 4) {
		pr_err("%s Invalid regmap val size!\n", __func__);
		return -EINVAL;
	}

	offset = *(u32 *)reg;

	ret = regmap_mfi_clear(ctx);
	if (ret) {
		pr_err("%s: [%s] regmap_mfi_clear failed!\n", __func__,
			ctx->name);
		return ret;
	}

	while (val_size) {
		regmap_mfi_wr_add(ctx, offset, *(u32 *)val);
		val_size -= reg_size;
		val += reg_size;
		offset += reg_size;
	}

	return 0;
}

static struct regmap_bus regmap_mfi = {
	.gather_write = regmap_mfi_gather_write,
	.reg_format_endian_default = REGMAP_ENDIAN_BIG,
	.val_format_endian_default = REGMAP_ENDIAN_BIG,
};

struct regmap *__regmap_init_mfi(struct device *dev,
				 const struct regmap_config *config,
				 struct lock_class_key *lock_key,
				 const char *lock_name)
{
	struct regmap *regmap;
	int err;
	struct regmap_mfi_context *mfi_ctx;

	err = regmap_mfi_get_ctx(config, &mfi_ctx);
	if (err) {
		pr_err("%s regmap_mfi_get_ctx failed!\n", __func__);
		return ERR_PTR(err);
	}

	regmap = __regmap_init(dev, &regmap_mfi, mfi_ctx,
				config, lock_key, lock_name);
	if (IS_ERR(regmap)) {
		pr_err("%s __regmap_init failed!\n", __func__);
		return ERR_PTR(err);
	}

	regmap_mfi_add_ctx(mfi_ctx, regmap);

	return regmap;
}
EXPORT_SYMBOL_GPL(__regmap_init_mfi);

struct regmap *__devm_regmap_init_mfi(struct device *dev,
				      const struct regmap_config *config,
				      struct lock_class_key *lock_key,
				      const char *lock_name)
{
	struct regmap* regmap;
	int err;
	struct regmap_mfi_context *mfi_ctx;

	err = regmap_mfi_get_ctx(config, &mfi_ctx);
	if (err) {
		pr_err("%s regmap_mfi_get_ctx failed!\n", __func__);
		return ERR_PTR(err);
	}

	regmap =  __devm_regmap_init(dev, &regmap_mfi,
				mfi_ctx, config, lock_key, lock_name);
	if (IS_ERR(regmap)) {
		pr_err("%s __devm_regmap_init failed!\n", __func__);
		return ERR_PTR(err);
	}

	regmap_mfi_add_ctx(mfi_ctx, regmap);

	return regmap;
}
EXPORT_SYMBOL_GPL(__devm_regmap_init_mfi);

MODULE_LICENSE("GPL");
