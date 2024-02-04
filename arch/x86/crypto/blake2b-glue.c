// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * BLAKE2b digest algorithm, SIMD accelerated
 *
 * Copyright 2024 Google LLC
 */

#include <crypto/internal/blake2b.h>
#include <crypto/internal/hash.h>

#include <asm/cpu_device_id.h>
#include <linux/module.h>
#include <linux/sizes.h>

#define BLAKE2B_UPDATE_ARCH(arch, arch_func) \
static int crypto_blake2b_update_##arch(struct shash_desc *desc, \
				      const u8 *in, unsigned int inlen) \
{ \
	return crypto_blake2b_update(desc, in, inlen, arch_func); \
}

#define BLAKE2B_FINAL_ARCH(arch, arch_func) \
static int crypto_blake2b_final_##arch(struct shash_desc *desc, u8 *out) \
{ \
	return crypto_blake2b_final(desc, out, arch_func); \
}

#define BLAKE2B_ALG(name, arch, digest_size, priority)			\
	{								\
		.base.cra_name		= name,				\
		.base.cra_driver_name	= name "-" #arch,		\
		.base.cra_priority	= priority,			\
		.base.cra_flags		= CRYPTO_ALG_OPTIONAL_KEY,	\
		.base.cra_blocksize	= BLAKE2B_BLOCK_SIZE,		\
		.base.cra_ctxsize	= sizeof(struct blake2b_tfm_ctx), \
		.base.cra_module	= THIS_MODULE,			\
		.digestsize		= digest_size,			\
		.setkey			= crypto_blake2b_setkey,	\
		.init			= crypto_blake2b_init,		\
		.update			= crypto_blake2b_update_##arch,	\
		.final			= crypto_blake2b_final_##arch,	\
		.descsize		= sizeof(struct blake2b_state),	\
	}

#define BLAKE2B_ALG_FAMILY(arch, arch_func, priority) \
	asmlinkage void arch_func(struct blake2b_state *state, const u8 *block, \
			size_t nblocks, u32 inc); \
	BLAKE2B_UPDATE_ARCH(arch, arch_func) \
	BLAKE2B_FINAL_ARCH(arch, arch_func) \
	static struct shash_alg blake2b_algs_##arch[] = { \
		BLAKE2B_ALG("blake2b-160", arch, BLAKE2B_160_HASH_SIZE, priority), \
		BLAKE2B_ALG("blake2b-256", arch, BLAKE2B_256_HASH_SIZE, priority), \
		BLAKE2B_ALG("blake2b-384", arch, BLAKE2B_384_HASH_SIZE, priority), \
		BLAKE2B_ALG("blake2b-512", arch, BLAKE2B_512_HASH_SIZE, priority), \
	}

#define BLAKE2B_MODULE_ALIAS_FAMILY(arch) \
	MODULE_ALIAS_CRYPTO("blake2b-160" arch); \
	MODULE_ALIAS_CRYPTO("blake2b-256" arch); \
	MODULE_ALIAS_CRYPTO("blake2b-384" arch); \
	MODULE_ALIAS_CRYPTO("blake2b-512" arch)

BLAKE2B_ALG_FAMILY(avx2, blake2b_compress_avx2, 200);

static int __init blake2b_mod_init(void)
{
	if (boot_cpu_has(X86_FEATURE_AVX2))
		return crypto_register_shashes(blake2b_algs_avx2,
					       ARRAY_SIZE(blake2b_algs_avx2));
	return 0;
}

static void __exit blake2b_mod_exit(void)
{
	if (boot_cpu_has(X86_FEATURE_AVX2))
		crypto_unregister_shashes(blake2b_algs_avx2,
					  ARRAY_SIZE(blake2b_algs_avx2));
}

static const struct x86_cpu_id module_cpu_ids[] = {
	X86_MATCH_FEATURE(X86_FEATURE_AVX2, NULL),
	{}
};

MODULE_DEVICE_TABLE(x86cpu, module_cpu_ids);

module_init(blake2b_mod_init);
module_exit(blake2b_mod_exit);

MODULE_DESCRIPTION("BLAKE2b digest algorithm, SIMD accelerated");
MODULE_LICENSE("GPL");
MODULE_AUTHOR("Daniil Lunev <dlunev@google.com>");

BLAKE2B_MODULE_ALIAS_FAMILY("");
BLAKE2B_MODULE_ALIAS_FAMILY("-avx2");
