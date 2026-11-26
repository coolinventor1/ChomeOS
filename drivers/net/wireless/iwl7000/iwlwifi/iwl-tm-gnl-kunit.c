// SPDX-License-Identifier: GPL-2.0 OR BSD-3-Clause
/*
 * KUnit tests for iwlwifi testmode generic netlink configuration and
 * register operation input validation.
 */

#include <kunit/test.h>

static int iwl_tm_gnl_validate_single_op(u32 op_type, u32 address)
{
	struct {
		struct iwl_tm_regs_request hdr;
		struct iwl_tm_reg_op ops[1];
	} __packed req = {
		.hdr.num = 1,
		.ops = {
			{
				.op_type = op_type,
				.address = address,
			},
		},
	};
	struct iwl_tm_data data_in = {
		.data = &req,
		.len = sizeof(req),
	};

	return iwl_tm_validate_reg_ops(&data_in);
}

static void iwl_tm_gnl_test_ops_flags(struct kunit *test)
{
	size_t i;

	KUNIT_ASSERT_GT(test, ARRAY_SIZE(iwl_tm_gnl_ops), (size_t)0);
	for (i = 0; i < ARRAY_SIZE(iwl_tm_gnl_ops); i++) {
		KUNIT_EXPECT_NE_MSG(test,
				    iwl_tm_gnl_ops[i].flags & GENL_ADMIN_PERM,
				    0, "op %zu missing GENL_ADMIN_PERM", i);
	}

	KUNIT_ASSERT_GT(test, ARRAY_SIZE(iwl_tm_gnl_mcgrps), (size_t)0);
	for (i = 0; i < ARRAY_SIZE(iwl_tm_gnl_mcgrps); i++) {
		KUNIT_EXPECT_NE_MSG(test,
				    iwl_tm_gnl_mcgrps[i].flags &
					    GENL_MCAST_CAP_NET_ADMIN,
				    0, "mcgrp %zu missing CAP_NET_ADMIN", i);
	}
}

static void iwl_tm_gnl_test_validate_reg_ops_valid(struct kunit *test)
{
	KUNIT_EXPECT_EQ(test,
			iwl_tm_gnl_validate_single_op(IWL_TM_REG_OP_READ,
						      CSR_BASE),
			0);
	KUNIT_EXPECT_EQ(test,
			iwl_tm_gnl_validate_single_op(IWL_TM_REG_OP_WRITE,
						      CSR_GP_CNTRL),
			0);
	KUNIT_EXPECT_EQ(test,
			iwl_tm_gnl_validate_single_op(IWL_TM_REG_OP_READ,
						      FH_MEM_UPPER_BOUND -
							      sizeof(u32)),
			0);
}

static void iwl_tm_gnl_test_validate_reg_ops_high_addrs(struct kunit *test)
{
	static const u32 high_addrs[] = {
		0x80000000U, 0x80000024U, 0x80002000U, 0xfffffffcU,
	};
	size_t i;

	for (i = 0; i < ARRAY_SIZE(high_addrs); i++) {
		KUNIT_EXPECT_EQ_MSG(test,
				    iwl_tm_gnl_validate_single_op(IWL_TM_REG_OP_READ,
								  high_addrs[i]),
				    -EINVAL, "addr=0x%x", high_addrs[i]);
	}
}

static void iwl_tm_gnl_test_validate_reg_ops_range_and_align(struct kunit *test)
{
	static const u32 invalid_addrs[] = {
		FH_MEM_UPPER_BOUND,
		FH_MEM_UPPER_BOUND + sizeof(u32),
		0x00100000U,
		0x00000001U,
		0x00000002U,
		FH_MEM_UPPER_BOUND - 1,
	};
	size_t i;

	for (i = 0; i < ARRAY_SIZE(invalid_addrs); i++) {
		KUNIT_EXPECT_EQ_MSG(test,
				    iwl_tm_gnl_validate_single_op(IWL_TM_REG_OP_WRITE,
								  invalid_addrs[i]),
				    -EINVAL, "addr=0x%x", invalid_addrs[i]);
	}
}

static void iwl_tm_gnl_test_validate_reg_ops_length_and_type(struct kunit *test)
{
	struct {
		struct iwl_tm_regs_request hdr;
		struct iwl_tm_reg_op ops[1];
	} __packed req = {
		.hdr.num = 0x15555556U,
		.ops = { { .op_type = IWL_TM_REG_OP_READ, .address = 0 } },
	};
	struct iwl_tm_data data_in = { .data = &req, .len = sizeof(req) };

	KUNIT_EXPECT_EQ(test, iwl_tm_validate_reg_ops(&data_in), -EINVAL);

	req.hdr.num = 2;
	KUNIT_EXPECT_EQ(test, iwl_tm_validate_reg_ops(&data_in), -EINVAL);

	KUNIT_EXPECT_EQ(test,
			iwl_tm_gnl_validate_single_op(IWL_TM_REG_OP_MAX, 0),
			-EINVAL);

	data_in.len = sizeof(struct iwl_tm_regs_request) - 1;
	KUNIT_EXPECT_EQ(test, iwl_tm_validate_reg_ops(&data_in), -EINVAL);
	data_in.data = NULL;
	data_in.len = sizeof(req);
	KUNIT_EXPECT_EQ(test, iwl_tm_validate_reg_ops(&data_in), -EINVAL);
}

static void iwl_tm_gnl_test_execute_reg_ops_validation(struct kunit *test)
{
	static const struct iwl_op_mode_ops dummy_ops = {};
	struct iwl_op_mode dummy_op_mode = { .ops = &dummy_ops };
	struct iwl_trans *dummy_trans;
	struct iwl_testmode testmode = { .op_mode = &dummy_op_mode };
	struct {
		struct iwl_tm_regs_request hdr;
		struct iwl_tm_reg_op ops[1];
	} __packed req = {
		.hdr.num = 1,
		.ops = { { .op_type = IWL_TM_REG_OP_READ, .address = 0x80000000U } },
	};
	struct iwl_tm_data data_in = { .data = &req, .len = sizeof(req) };
	struct iwl_tm_data data_out = {};

	dummy_trans = kunit_kzalloc(test, sizeof(*dummy_trans), GFP_KERNEL);
	KUNIT_ASSERT_NOT_NULL(test, dummy_trans);
	dummy_trans->op_mode = &dummy_op_mode;
	testmode.trans = dummy_trans;

	KUNIT_EXPECT_EQ(test,
			iwl_tm_execute_cmd(&testmode,
					   IWL_TM_USER_CMD_REG_ACCESS,
					   &data_in, &data_out),
			-EINVAL);

	req.ops[0].address = FH_MEM_UPPER_BOUND;
	KUNIT_EXPECT_EQ(test,
			iwl_tm_execute_cmd(&testmode,
					   IWL_TM_USER_CMD_REG_ACCESS,
					   &data_in, &data_out),
			-EINVAL);

	req.ops[0].address = 0x1U;
	KUNIT_EXPECT_EQ(test,
			iwl_tm_execute_cmd(&testmode,
					   IWL_TM_USER_CMD_REG_ACCESS,
					   &data_in, &data_out),
			-EINVAL);

	req.hdr.num = 0x15555556U;
	req.ops[0].address = 0;
	KUNIT_EXPECT_EQ(test,
			iwl_tm_execute_cmd(&testmode,
					   IWL_TM_USER_CMD_REG_ACCESS,
					   &data_in, &data_out),
			-EINVAL);
}

static struct kunit_case iwl_tm_gnl_kunit_cases[] = {
	KUNIT_CASE(iwl_tm_gnl_test_ops_flags),
	KUNIT_CASE(iwl_tm_gnl_test_validate_reg_ops_valid),
	KUNIT_CASE(iwl_tm_gnl_test_validate_reg_ops_high_addrs),
	KUNIT_CASE(iwl_tm_gnl_test_validate_reg_ops_range_and_align),
	KUNIT_CASE(iwl_tm_gnl_test_validate_reg_ops_length_and_type),
	KUNIT_CASE(iwl_tm_gnl_test_execute_reg_ops_validation),
	{}
};

static struct kunit_suite iwl_tm_gnl_kunit_suite = {
	.name = "iwl_tm_gnl_testmode",
	.test_cases = iwl_tm_gnl_kunit_cases,
};

kunit_test_suites(&iwl_tm_gnl_kunit_suite);
