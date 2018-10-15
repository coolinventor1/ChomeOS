/* SPDX-License-Identifier: GPL-2.0 */
#ifndef __LINUX__FCMGR_H
#define __LINUX__FCMGR_H

#include <linux/kernel.h>

#define FREQ_CONSTRAINT_NO_MIN	0
#define FREQ_CONSTRAINT_NO_MAX	ULONG_MAX

enum FreqConstraintType {
	FREQ_CONSTRAINT_THERMAL = 0,
	FREQ_CONSTRAINT_POWER,
	FREQ_CONSTRAINT_USER,
	FREQ_CONSTRAINT_MAX_TYPE = FREQ_CONSTRAINT_USER,
	FREQ_CONSTRAINT_NUM_TYPES,
};

struct freq_constraint_set;

struct compound_freq_constraint {
	unsigned long min;
	unsigned long max;
};

/**
 * fcmgr_create_constraint_set() - Create a set of frequency constraints.
 *
 * Return: The new (empty) set of frequency constraints.
 */
struct freq_constraint_set *fcmgr_create_constraint_set(void);

/**
 * fcmgr_free_constraint_set() - Free the memory of a frequency constraint set.
 * @fcs: The frequency constraint set.
 *
 * Also frees the memory of all constraints in the set.
 */
void fcmgr_free_constraint_set(struct freq_constraint_set *fcs);

/**
 * fcmgr_add_constraint() - Add a new constraint to a frequency constraint set.
 * @fcs:	the constraint set
 * @type:	type of the new constraint
 * @min_freq:	the minimum frequency of the new constraint
 * @max_freq:	the maximum frequency of the new constraint
 *
 * Return:	the id of the new constraint
 */
int fcmgr_add_constraint(struct freq_constraint_set *fcs,
			 enum FreqConstraintType type,
			 unsigned long min_freq, unsigned long max_freq);

/** fcmgr_update_constraint() - Update an existing constraint in a frequency
 *				constraint set.
 * @fcs:		the constraint set
 * @constraint_id:	id of the constraint to update
 * @min_freq:		the new minimum frequency of the constraint
 * @max_freq:		the new maximum frequency of the constraint
 *
 * Return:		0 on success, an error code otherwise
 */
int fcmgr_update_constraint(struct freq_constraint_set *fcs, int constraint_id,
			    unsigned long min_freq, unsigned long max_freq);

/** fcmgr_remove_constraint() - Remove a constraint from a frequency constraint
 *				set.
 * @fcs:		the constraint set
 * @constraint_id:	id of the constraint to remove
 *
 * Return:		0 on success, an error code otherwise
 */
int fcmgr_remove_constraint(struct freq_constraint_set *fcs, int constraint_id);

/** fcmgr_get_compound_constraint() - Get the compound constraint from a
 *				      frequency constraint set.
 *
 * The function evaluates all constrainst in the set, resolves possible
 * conflicts and calulcates a compound constraint.
 *
 * @fcs:	the constraint set
 * @constraint:	structure that receives the compound constraint values
 *		(min/max freq)
 */
void fcmgr_get_compound_constraint(struct freq_constraint_set *fcs,
				   struct compound_freq_constraint *constraint);

#endif /* __LINUX__FCMGR_H */
