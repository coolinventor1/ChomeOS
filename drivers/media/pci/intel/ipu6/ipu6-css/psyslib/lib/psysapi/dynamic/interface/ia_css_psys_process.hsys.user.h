/*
* Support for Intel Camera Imaging ISP subsystem.
 * Copyright (c) 2010 - 2018, Intel Corporation.
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.
 *
 * This program is distributed in the hope it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License for
 * more details.
*/

#ifndef __IA_CSS_PSYS_PROCESS_HSYS_USER_H
#define __IA_CSS_PSYS_PROCESS_HSYS_USER_H


/**
 *  @file ia_css_psys_process.hsys.user.h
 *
 *  Define the methods on the process object: Hsys user interface
 */

#include <ia_css_program_group_param.h>		/* ia_css_program_param_t */

#include <ia_css_psys_process_types.h>
#include <ia_css_psys_manifest_types.h>

#include <type_support.h>					/* uint8_t */

/*
 * Creation
 */

/*!
 * @brief Compute the size of storage required for allocating the process object.
 *
 * @param [in]	manifest			program manifest
 * @param [in]	param				program parameters
 *
 * @return 0 on error
 * @ingroup group_psysapi_process_host_user
 */
extern size_t ia_css_sizeof_process(
	const ia_css_program_manifest_t			*manifest,
	const ia_css_program_param_t			*param);

/*!
 * @brief Create the process object
 *
 * @param [in]	raw_mem				pre allocated memory
 * @param [in]	manifest			program manifest
 * @param [in]	param				program parameters
 *
 * @return NULL on error
 * @ingroup group_psysapi_process_host_user
 */
extern ia_css_process_t *ia_css_process_create(
	void				*raw_mem,
	const ia_css_program_manifest_t	*manifest,
	const ia_css_program_param_t	*param,
	const uint32_t			program_idx);

/*!
 * @brief Destroy (the storage of) the process object
 *
 * @param [in]	process				process object
 *
 * @return NULL
 * @ingroup group_psysapi_process_host_user
 */
extern ia_css_process_t *ia_css_process_destroy(
	ia_css_process_t	*process);

/*
 * Access functions
 */

/*!
 * @brief Print the process object to file/stream
 *
 * @param [in]	process				process object
 * @param [out]	fid				file/stream handle
 *
 * @return < 0 on error
 * @ingroup group_psysapi_process_host_user
 */
extern int ia_css_process_print(
	const ia_css_process_t	*process,
	void			*fid);

#endif /* __IA_CSS_PSYS_PROCESS_HSYS_USER_H */
