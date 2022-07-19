// SPDX-License-Identifier: GPL-2.0
/*
 * Helper functions for USB Type-C connector class.
 *
 */
#include <linux/of.h>
#include <linux/of_graph.h>
#include <linux/usb/typec.h>

/**
 * of_graph_get_next_endpoint() - get next Type-C connected endpoint node
 * @parent: pointer to the parent device node
 * @prev: previous endpoint node, or NULL to get first
 *
 * Return: An 'endpoint' node pointer with refcount incremented. Refcount
 * of the passed @prev node is decremented.
 *
 * Convenience function to search for the next available end-point which is connected to a
 * USB Type-C connector.
 */
struct device_node *of_graph_get_next_typec_endpoint(const struct device_node *parent,
						     struct device_node *prev)
{
	struct device_node *remote_parent;
	struct device_node *child = prev;
	bool is_typec = false;

	while ((child = of_graph_get_next_endpoint(parent, child))) {
		remote_parent = of_graph_get_remote_port_parent(child);
		if (!remote_parent)
			continue;

		is_typec = of_device_is_compatible(remote_parent, "usb-c-connector");
		of_node_put(remote_parent);

		if (is_typec)
			return child;
	}

	return NULL;
}
EXPORT_SYMBOL(of_graph_get_next_typec_endpoint);
