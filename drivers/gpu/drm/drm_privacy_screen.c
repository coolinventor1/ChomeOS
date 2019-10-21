// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * DRM privacy Screen code
 *
 * Copyright © 2019 Google Inc.
 */

#include <linux/acpi.h>
#include <linux/pci.h>

#include <drm/drm_connector.h>
#include <drm/drm_device.h>
#include <drm/drm_print.h>

#define DRM_CONN_DSM_REVID 1

#define DRM_CONN_DSM_FN_PRIVACY_GET_STATUS	1
#define DRM_CONN_DSM_FN_PRIVACY_ENABLE		2
#define DRM_CONN_DSM_FN_PRIVACY_DISABLE		3

static const guid_t drm_conn_dsm_guid =
	GUID_INIT(0xC7033113, 0x8720, 0x4CEB,
		  0x90, 0x90, 0x9D, 0x52, 0xB3, 0xE5, 0x2D, 0x73);

static int acpi_privacy_screen_call_dsm(acpi_handle conn_handle, u64 func)
{
	union acpi_object *obj;
	int ret = 0;

	obj = acpi_evaluate_dsm(conn_handle, &drm_conn_dsm_guid,
				DRM_CONN_DSM_REVID, func, NULL);
	if (!obj) {
		DRM_DEBUG_DRIVER("failed to evaluate _DSM for fn %llx\n", func);
		/* Can't do much. For get_val, assume privacy_screen disabled */
		goto done;
	}

	if (func == DRM_CONN_DSM_FN_PRIVACY_GET_STATUS &&
	    obj->type == ACPI_TYPE_BUFFER)
		ret = !!obj->buffer.pointer[0];
done:
	ACPI_FREE(obj);
	return ret;
}

void drm_privacy_screen_set_val(struct drm_connector *connector,
				 enum drm_privacy_screen val)
{
	acpi_handle acpi_handle = connector->privacy_screen_handle;
	if (!acpi_handle)
		return;

	if (val == DRM_PRIVACY_SCREEN_DISABLED)
		acpi_privacy_screen_call_dsm(acpi_handle,
					     DRM_CONN_DSM_FN_PRIVACY_DISABLE);
	else if (val == DRM_PRIVACY_SCREEN_ENABLED)
		acpi_privacy_screen_call_dsm(acpi_handle,
					     DRM_CONN_DSM_FN_PRIVACY_ENABLE);
}

enum drm_privacy_screen drm_privacy_screen_get_val(struct drm_connector
						   *connector)
{
	acpi_handle acpi_handle = connector->privacy_screen_handle;

	if (acpi_handle &&
	    acpi_privacy_screen_call_dsm(acpi_handle,
					 DRM_CONN_DSM_FN_PRIVACY_GET_STATUS))
		return DRM_PRIVACY_SCREEN_ENABLED;

	return DRM_PRIVACY_SCREEN_DISABLED;
}

/*
 * See ACPI Spec v6.3, Table B-2, "Display Type" for details.
 * In short, these macros define the base _ADR values for ACPI nodes
 * */
#define ACPI_BASE_ADR_FOR_OTHERS	(0 << 8)
#define ACPI_BASE_ADR_FOR_VGA		(1 << 8)
#define ACPI_BASE_ADR_FOR_TV		(2 << 8)
#define ACPI_BASE_ADR_FOR_EXT_MON	(3 << 8)
#define ACPI_BASE_ADR_FOR_INTEGRATED	(4 << 8)

/* ACPI Spec 6.3, Table B.2, bit 31 "Device ID Scheme" */
#define ACPI_DEVICE_ID_SCHEME		(1 << 31)

/*
 * Ref: ACPI Spec 6.3
 * https://uefi.org/sites/default/files/resources/ACPI_6_3_final_Jan30.pdf
 * Pages 1119 - 1123 describe, what I believe, a standard way of
 * identifying / addressing "display panels" in the ACPI. Thus it provides
 * a way for the ACPI to define devices for the display panels attached
 * to the system. It thus provides a way for the BIOS to export any panel
 * specific properties to the system via ACPI (like device trees).
 *
 * The following function looks up the ACPI node for a connector and links
 * to it. Technically it is independent from the privacy_screen code, and
 * ideally may be called for all connectors. It is generally a good idea to
 * be able to attach an ACPI node to describe anything if needed. (This can
 * help in future for other panel specific features maybe). However, it
 * needs a "port index" which I believe is the index within a particular
 * type of port (Ref to the pages of spec mentioned above). This port index
 * unfortunately is not available in DRM code, so currently its call is
 * originated from i915 driver.
 */
static int drm_connector_attach_acpi_node(struct drm_connector *connector,
					  u8 port_index)
{
	struct acpi_device *conn_dev, *gfx_dev;
	u64 conn_addr;

	/*
	 * Determine what _ADR to look for, depending on device type and
	 * port number. Potentially we only care about the
	 * eDP / integrated displays?
	 */
	switch (connector->connector_type) {
	case DRM_MODE_CONNECTOR_eDP:
		conn_addr = ACPI_BASE_ADR_FOR_INTEGRATED + port_index;
		break;
	case DRM_MODE_CONNECTOR_VGA:
		conn_addr = ACPI_BASE_ADR_FOR_VGA + port_index;
		break;
	case DRM_MODE_CONNECTOR_TV:
		conn_addr = ACPI_BASE_ADR_FOR_TV + port_index;
		break;
	case DRM_MODE_CONNECTOR_DisplayPort:
		conn_addr = ACPI_BASE_ADR_FOR_EXT_MON + port_index;
		break;
	default:
		return -ENOTSUPP;
	}

#if 0
	con_addr |= ACPI_DEVICE_ID_SCHEME;
#endif

	/* Get the ACPI handle for the GFX PCI device */
	gfx_dev = ACPI_COMPANION(&connector->dev->pdev->dev);
	if (!gfx_dev)
		return -ENODEV;

	/* Look up the connector device, under the PCI device */
	conn_dev = acpi_find_child_device(gfx_dev, conn_addr, false);
	if (!conn_dev)
		return -ENODEV;

	connector->privacy_screen_handle = conn_dev->handle;
	return 0;
}

bool drm_privacy_screen_present(struct drm_connector *connector, u8 port_index)
{
	acpi_handle handle;

	if (drm_connector_attach_acpi_node(connector, port_index))
		return false;

	handle = connector->privacy_screen_handle;
	if (!acpi_check_dsm(handle, &drm_conn_dsm_guid,
			    DRM_CONN_DSM_REVID,
			    1 << DRM_CONN_DSM_FN_PRIVACY_GET_STATUS |
			    1 << DRM_CONN_DSM_FN_PRIVACY_ENABLE |
			    1 << DRM_CONN_DSM_FN_PRIVACY_DISABLE)) {
		dev_warn(connector->dev->dev,
			 "This is odd, connector ACPI node but no privacy screen?\n");
		return false;
	}
	dev_err(connector->dev->dev, "supports privacy screen\n");
	return true;
}
