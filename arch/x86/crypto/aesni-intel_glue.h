/* SPDX-License-Identifier: GPL-2.0 */

/*
 * Support for Intel AES-NI instructions. This file contains function
 * prototypes to be referenced for other AES implementations
 */

asmlinkage int aesni_set_key(struct crypto_aes_ctx *ctx, const u8 *in_key,
			     unsigned int key_len);
asmlinkage void _aesni_enc(const void *ctx, u8 *out, const u8 *in);
asmlinkage void _aesni_dec(const void *ctx, u8 *out, const u8 *in);
asmlinkage void _aesni_ecb_enc(struct crypto_aes_ctx *ctx, u8 *out, const u8 *in, unsigned int len);
asmlinkage void _aesni_ecb_dec(struct crypto_aes_ctx *ctx, u8 *out, const u8 *in, unsigned int len);
asmlinkage void _aesni_cbc_enc(struct crypto_aes_ctx *ctx, u8 *out, const u8 *in, unsigned int len,
			       u8 *iv);
asmlinkage void _aesni_cbc_dec(struct crypto_aes_ctx *ctx, u8 *out, const u8 *in, unsigned int len,
			       u8 *iv);
asmlinkage void _aesni_xts_encrypt(const struct crypto_aes_ctx *ctx, u8 *out, const u8 *in,
				   unsigned int len, u8 *iv);
asmlinkage void _aesni_xts_decrypt(const struct crypto_aes_ctx *ctx, u8 *out, const u8 *in,
				   unsigned int len, u8 *iv);

static inline int aesni_enc(const void *ctx, u8 *out, const u8 *in)
{
	_aesni_enc(ctx, out, in);
	return 0;
}

static inline int aesni_dec(const void *ctx, u8 *out, const u8 *in)
{
	_aesni_dec(ctx, out, in);
	return 0;
}

static inline int aesni_ecb_enc(struct crypto_aes_ctx *ctx, u8 *out, const u8 *in, unsigned int len)
{
	_aesni_ecb_enc(ctx, out, in, len);
	return 0;
}

static inline int aesni_ecb_dec(struct crypto_aes_ctx *ctx, u8 *out, const u8 *in, unsigned int len)
{
	_aesni_ecb_dec(ctx, out, in, len);
	return 0;
}

static inline int aesni_cbc_enc(struct crypto_aes_ctx *ctx, u8 *out, const u8 *in, unsigned int len,
				u8 *iv)
{
	_aesni_cbc_enc(ctx, out, in, len, iv);
	return 0;
}

static inline int aesni_cbc_dec(struct crypto_aes_ctx *ctx, u8 *out, const u8 *in, unsigned int len,
				u8 *iv)
{
	_aesni_cbc_dec(ctx, out, in, len, iv);
	return 0;
}

static inline int aesni_xts_encrypt(const struct crypto_aes_ctx *ctx, u8 *out, const u8 *in,
				    unsigned int len, u8 *iv)
{
	_aesni_xts_encrypt(ctx, out, in, len, iv);
	return 0;
}

static inline int aesni_xts_decrypt(const struct crypto_aes_ctx *ctx, u8 *out, const u8 *in,
				    unsigned int len, u8 *iv)
{
	_aesni_xts_decrypt(ctx, out, in, len, iv);
	return 0;
}

#ifdef CONFIG_X86_64

asmlinkage void _aesni_ctr_enc(struct crypto_aes_ctx *ctx, u8 *out, const u8 *in, unsigned int len,
			       u8 *iv);

static inline int aesni_ctr_enc(struct crypto_aes_ctx *ctx, u8 *out, const u8 *in, unsigned int len,
				u8 *iv)
{
	_aesni_ctr_enc(ctx, out, in, len, iv);
	return 0;
}

#endif /* CONFIG_X86_64 */

