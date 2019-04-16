/* SPDX-License-Identifier: GPL-2.0 */

#ifndef __LINUX_USB_TYPEC_H
#define __LINUX_USB_TYPEC_H

#include <linux/types.h>

/* USB Type-C Specification releases */
#define USB_TYPEC_REV_1_0	0x100 /* 1.0 */
#define USB_TYPEC_REV_1_1	0x110 /* 1.1 */
#define USB_TYPEC_REV_1_2	0x120 /* 1.2 */

struct typec_partner;
struct typec_cable;
struct typec_plug;
struct typec_port;

struct fwnode_handle;
struct device;

enum typec_port_type {
	TYPEC_PORT_SRC,
	TYPEC_PORT_SNK,
	TYPEC_PORT_DRP,
};

enum typec_port_data {
	TYPEC_PORT_DFP,
	TYPEC_PORT_UFP,
	TYPEC_PORT_DRD,
};

enum typec_plug_type {
	USB_PLUG_NONE,
	USB_PLUG_TYPE_A,
	USB_PLUG_TYPE_B,
	USB_PLUG_TYPE_C,
	USB_PLUG_CAPTIVE,
};

enum typec_cable_latency {
	USB_CABLE_1M_LATENCY = 1,
	USB_CABLE_2M_LATENCY,
	USB_CABLE_3M_LATENCY,
	USB_CABLE_4M_LATENCY,
	USB_CABLE_5M_LATENCY,
	USB_CABLE_6M_LATENCY,
	USB_CABLE_7M_LATENCY,
	USB_CABLE_100M_LATENCY = 8,
	USB_CABLE_200M_LATENCY,
	USB_CABLE_300M_LATENCY,
};

enum typec_cable_term {
	USB_CABLE_VCONN_NOT_REQUIRED,
	USB_CABLE_VCONN_REQUIRED_ONE,
	USB_CABLE_VCONN_REQUIRED_BOTH,
};

enum typec_cable_max_voltage {
	USB_CABLE_20V,
	USB_CABLE_30V,
	USB_CABLE_40V,
	USB_CABLE_50V,
};

enum typec_cable_vbus_rating {
	USB_CABLE_DEFAULT_CURRENT,
	USB_CABLE_3A,
	USB_CABLE_5A,
	USB_CABLE_RESERVED_11,
};

enum typec_cable_usb_speed {
	USB_CABLE_USB2,
	USB_CABLE_GEN1,
	USB_CABLE_GEN2,
};

enum typec_acable_u3_power {
	USB_ACABLE_GT10mW,
	USB_ACABLE_10mW,
	USB_ACABLE_5mW,
	USB_ACABLE_1mW,
	USB_ACABLE_500uW,
	USB_ACABLE_200uW,
	USB_ACABLE_50uW,
	USB_ACABLE_RESERVED_B111,
};

enum typec_acable_ss_sig {
	USB_ACABLE_SS_GEN1,
	USB_ACABLE_SS_GEN2,
};


enum typec_data_role {
	TYPEC_DEVICE,
	TYPEC_HOST,
};

enum typec_role {
	TYPEC_SINK,
	TYPEC_SOURCE,
};

enum typec_pwr_opmode {
	TYPEC_PWR_MODE_USB,
	TYPEC_PWR_MODE_1_5A,
	TYPEC_PWR_MODE_3_0A,
	TYPEC_PWR_MODE_PD,
};

enum typec_accessory {
	TYPEC_ACCESSORY_NONE,
	TYPEC_ACCESSORY_AUDIO,
	TYPEC_ACCESSORY_DEBUG,
};

#define TYPEC_MAX_ACCESSORY	3

enum typec_orientation {
	TYPEC_ORIENTATION_NONE,
	TYPEC_ORIENTATION_NORMAL,
	TYPEC_ORIENTATION_REVERSE,
};

/*
 * struct usb_pd_identity - USB Power Delivery identity data
 * @id_header: ID Header VDO
 * @cert_stat: Cert Stat VDO
 * @product: Product VDO
 *
 * USB power delivery Discover Identity command response data.
 *
 * REVISIT: This is USB Power Delivery specific information, so this structure
 * probable belongs to USB Power Delivery header file once we have them.
 */
struct usb_pd_identity {
	u32			id_header;
	u32			cert_stat;
	u32			product;
};

int typec_partner_set_identity(struct typec_partner *partner);
int typec_cable_set_identity(struct typec_cable *cable);

/*
 * struct typec_altmode_desc - USB Type-C Alternate Mode Descriptor
 * @svid: Standard or Vendor ID
 * @mode: Index of the Mode
 * @vdo: VDO returned by Discover Modes USB PD command
 * @roles: Only for ports. DRP if the mode is available in both roles
 *
 * Description of an Alternate Mode which a connector, cable plug or partner
 * supports.
 */
struct typec_altmode_desc {
	u16			svid;
	u8			mode;
	u32			vdo;
	/* Only used with ports */
	enum typec_port_data	roles;
};

struct typec_altmode
*typec_partner_register_altmode(struct typec_partner *partner,
				const struct typec_altmode_desc *desc);
struct typec_altmode
*typec_plug_register_altmode(struct typec_plug *plug,
			     const struct typec_altmode_desc *desc);
struct typec_altmode
*typec_port_register_altmode(struct typec_port *port,
			     const struct typec_altmode_desc *desc);
void typec_unregister_altmode(struct typec_altmode *altmode);

struct typec_port *typec_altmode2port(struct typec_altmode *alt);

void typec_altmode_update_active(struct typec_altmode *alt, bool active);

enum typec_plug_index {
	TYPEC_PLUG_SOP_P,
	TYPEC_PLUG_SOP_PP,
};

/*
 * struct typec_plug_desc - USB Type-C Cable Plug Descriptor
 * @index: SOP Prime for the plug connected to DFP and SOP Double Prime for the
 *         plug connected to UFP
 *
 * Represents USB Type-C Cable Plug.
 */
struct typec_plug_desc {
	enum typec_plug_index	index;
};

/*
 * struct typec_cable_desc - USB Type-C Cable Descriptor
 * @hw_version: HW Version assigned by the VID owner.
 * @fw_version: FW Version assigned by the VID owner.
 * @type: The plug type from USB PD Cable VDO
 * @latency: The cable latency (approximately correlated with length)
 * @termination: Whether the cable requires VCONN (one end or both) or not.
 * @max_voltage: Maximum voltage supported by cable (20, 30, 40, or 50V)
 * @sbu_support: (Active) Whether the cable supports SBUs.
 * @sbu_type: (Active) Whether the cable's SBUs are passive or active
 * @current: The cable's VBUS current capability (3A or 5A).
 * @speed: The cable's data signaling capability (USB2 only, SS Gen1, SS Gen2)
 * @vbus_through: (Active) Whether the cable contains an end to end VBUS wire.
 * @sop_dbl_pr_present: (Active) Whether one of the cable plugs is capable of
 *			SOP" communication in addition to SOP'.
 * @active: Is the cable active or passive
 * @max_operating_temp: (Active) Maximum internal operating temperature.
 * @shutdown_temp: (Active) Shutdown temperature.
 * @u3_power: (Active) Indicates the power the cable consumes while in U3.
 * @u3_to_u0_transition: (Active) Indicates which U3 to U0 mode cable supports.
 * @usb2_hub_hops: (Active) Number of USB 2.0 'hub hops' lost due to
 *		   transmission time of the cable.
 * @usb2_supported: (Active) Whether the cable supports USB 2.0 only signaling
 * @superspeed_supported: (Active) Whether the cable supports USB 3.x signaling
 * @num_superspeed_lanes: (Active) Whether the cable supports 1 or 2 lanes of SS
 * @superspeed_signaling: (Active) Whether the cable supports SS Gen 1 or Gen 2
 * @identity: Result of Discover Identity command
 *
 * Represents USB Type-C Cable attached to USB Type-C port.
 */
struct typec_cable_desc {
	u8				hw_version;
	u8				fw_version;
	enum typec_plug_type		type;
	enum typec_cable_latency	latency;
	enum typec_cable_term		termination;
	enum typec_cable_max_voltage	max_voltage;
	unsigned int			sbu_support:1;
	unsigned int			sbu_type:1;
	enum typec_cable_vbus_rating	current;
	enum typec_cable_usb_speed	speed;
	unsigned int			vbus_through:1;
	unsigned int			sop_dbl_pr_present:1;
	unsigned int			active:1;
	u8				max_operating_temp;
	u8				shutdown_temp;
	enum typec_acable_u3_power	u3_power;
	unsigned int			u3_to_u0_transition:1;
	u8				usb2_hub_hops;
	unsigned int			usb2_supported:1;
	unsigned int			superspeed_supported:1;
	unsigned int			num_superspeed_lanes:1;
	enum typec_acable_ss_sig	superspeed_signaling;
	struct usb_pd_identity		*identity;
};

/*
 * struct typec_partner_desc - USB Type-C Partner Descriptor
 * @usb_pd: USB Power Delivery support
 * @accessory: Audio, Debug or none.
 * @identity: Discover Identity command data
 *
 * Details about a partner that is attached to USB Type-C port. If @identity
 * member exists when partner is registered, a directory named "identity" is
 * created to sysfs for the partner device.
 */
struct typec_partner_desc {
	unsigned int		usb_pd:1;
	enum typec_accessory	accessory;
	struct usb_pd_identity	*identity;
};

/*
 * struct typec_capability - USB Type-C Port Capabilities
 * @type: Supported power role of the port
 * @data: Supported data role of the port
 * @revision: USB Type-C Specification release. Binary coded decimal
 * @pd_revision: USB Power Delivery Specification revision if supported
 * @prefer_role: Initial role preference (DRP ports).
 * @accessory: Supported Accessory Modes
 * @sw: Cable plug orientation switch
 * @mux: Multiplexer switch for Alternate/Accessory Modes
 * @fwnode: Optional fwnode of the port
 * @try_role: Set data role preference for DRP port
 * @dr_set: Set Data Role
 * @pr_set: Set Power Role
 * @vconn_set: Set VCONN Role
 * @port_type_set: Set port type
 *
 * Static capabilities of a single USB Type-C port.
 */
struct typec_capability {
	enum typec_port_type	type;
	enum typec_port_data	data;
	u16			revision; /* 0120H = "1.2" */
	u16			pd_revision; /* 0300H = "3.0" */
	int			prefer_role;
	enum typec_accessory	accessory[TYPEC_MAX_ACCESSORY];

	struct typec_switch	*sw;
	struct typec_mux	*mux;
	struct fwnode_handle	*fwnode;

	int		(*try_role)(const struct typec_capability *,
				    int role);

	int		(*dr_set)(const struct typec_capability *,
				  enum typec_data_role);
	int		(*pr_set)(const struct typec_capability *,
				  enum typec_role);
	int		(*vconn_set)(const struct typec_capability *,
				     enum typec_role);
	int		(*port_type_set)(const struct typec_capability *,
					 enum typec_port_type);
};

/* Specific to try_role(). Indicates the user want's to clear the preference. */
#define TYPEC_NO_PREFERRED_ROLE	(-1)

struct typec_port *typec_register_port(struct device *parent,
				       const struct typec_capability *cap);
void typec_unregister_port(struct typec_port *port);

struct typec_partner *typec_register_partner(struct typec_port *port,
					     struct typec_partner_desc *desc);
void typec_unregister_partner(struct typec_partner *partner);

struct typec_cable *typec_register_cable(struct typec_port *port,
					 struct typec_cable_desc *desc);
void typec_unregister_cable(struct typec_cable *cable);

struct typec_plug *typec_register_plug(struct typec_cable *cable,
				       struct typec_plug_desc *desc);
void typec_unregister_plug(struct typec_plug *plug);

void typec_set_data_role(struct typec_port *port, enum typec_data_role role);
void typec_set_pwr_role(struct typec_port *port, enum typec_role role);
void typec_set_vconn_role(struct typec_port *port, enum typec_role role);
void typec_set_pwr_opmode(struct typec_port *port, enum typec_pwr_opmode mode);

int typec_set_orientation(struct typec_port *port,
			  enum typec_orientation orientation);
enum typec_orientation typec_get_orientation(struct typec_port *port);
int typec_set_mode(struct typec_port *port, int mode);

int typec_find_port_power_role(const char *name);
int typec_find_power_role(const char *name);
int typec_find_port_data_role(const char *name);
#endif /* __LINUX_USB_TYPEC_H */
