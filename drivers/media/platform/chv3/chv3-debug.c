#include <linux/kernel.h>
#include <linux/slab.h>

#include "chv3-dp.h"

struct aux_msg_list {
	struct aux_msg_list *next;
	int type;
	struct aux_msg msg;
};

static struct aux_msg_list *aux_msg_head = NULL;
static struct aux_msg_list *aux_msg_tail = NULL;

void chv3_debug_push(struct aux_msg *msg, int type)
{
	struct aux_msg_list *list;

	list = kzalloc(sizeof(*list), GFP_KERNEL);
	if (!list)
		return;
	list->type = type;
	list->msg = *msg;

	if (aux_msg_tail) {
		aux_msg_tail->next = list;
		aux_msg_tail = list;
	} else {
		aux_msg_head = aux_msg_tail = list;
	}
}

static struct aux_msg_list *pop_aux_msgs(void)
{
	struct aux_msg_list *head;

	head = aux_msg_head;
	aux_msg_head = aux_msg_tail = NULL;

	return head;
}

static const char *req_cmd_name[] = {
	"I2C_WR",
	"I2C_RD",
	"I2C_WRITE_STATUS_UPDATE_REQUEST",
	"? (3)",
	"I2C_WR*",
	"I2C_RD*",
	"I2C_WRITE_STATUS_UPDATE_REQUEST*",
	"? (7)",
	"WR",
	"RD",
	"? (a)",
	"? (b)",
	"? (c)",
	"? (d)",
	"? (e)",
	"? (f)",
};

static const char *res_cmd_name[] = {
	"ACK",
	"AUX_NACK",
	"AUX_DEFER",
	"? (3)",
	"I2C_NACK",
	"? (5)",
	"? (6)",
	"? (7)",
	"I2C_DEFER",
	"? (9)",
	"? (a)",
	"? (b)",
	"? (c)",
	"? (d)",
	"? (e)",
	"? (f)",
};

static void print_aux_msg(struct aux_msg *msg, int type)
{
	char buf[128];
	char *ptr = buf;
	int i;

	if (type == AUX_MSG_REQUEST)
		ptr += sprintf(ptr, "%s %05x ", req_cmd_name[msg->cmd], msg->addr);
	else
		ptr += sprintf(ptr, "%s ", res_cmd_name[msg->cmd]);

	if (type == AUX_MSG_REQUEST && (msg->cmd & 1)) {
		ptr += sprintf(ptr, "%d", msg->len);
	} else {
		for (i = 0; i < msg->len; i++)
			ptr += sprintf(ptr, "%02x ", msg->data[i]);
	}

	printk(KERN_INFO "%s\n", buf);
}

void chv3_debug_print(void)
{
	struct aux_msg_list *list;
	struct aux_msg_list *next;

	printk(KERN_INFO "debug_print\n");

	list = pop_aux_msgs();
	while (list) {
		print_aux_msg(&list->msg, list->type);
		next = list->next;
		kfree(list);
		list = next;
	}
}
