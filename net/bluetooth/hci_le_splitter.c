#include <net/bluetooth/bluetooth.h>
#include <net/bluetooth/hci.h>
#include <net/bluetooth/hci_le_splitter.h>
#include <linux/semaphore.h>


struct hci_le_splitter_le_conn {
	uint16_t conn_id;
	size_t tx_in_flight;
};

static DEFINE_SPINLOCK(lock);
static struct hci_dev *cur_dev = NULL;
static uint16_t le_waiting_on_opcode;
static int local_lmp_ver, le_bufs;
static struct hci_le_splitter_le_conn hci_le_splitter_tracked_le_conns[HCI_LE_SPLITTER_MAX_LE_CONNS];
static uint32_t hci_le_splitter_max_tx_in_flight;
static uint32_t hci_le_splitter_cur_tx_in_flight;
DEFINE_SEMAPHORE(cmd_sem); 


/* event masks for things we need */
  /* disconnect, encr_change, encr_refresh */
static const uint64_t evtsNeeded = 0x0000800000000090ULL;
  /* LE meta event*/
static const uint64_t evtsLE = 0x2000000000000000ULL;

#define INVALID_CONN_ID			0xffff

//missing hci defs
#define HCI_OGF_LE			8
#define BT_HCI_VERSION_3		5
#define BT_LMP_VERSION_3		5
#define HCI_OP_READ_LE_HOST_SUPPORTED	0x0c6c
struct hci_rp_read_le_host_supported {
	__u8	status;
	__u8	le;
	__u8	simul;
} __packed;

static inline void reset_tracked_le_conns(void)
{
	size_t i;

	for (i = 0; i < ARRAY_SIZE(hci_le_splitter_tracked_le_conns); ++i) {
		hci_le_splitter_tracked_le_conns[i].conn_id = INVALID_CONN_ID;
		hci_le_splitter_tracked_le_conns[i].tx_in_flight = 0;
	}
	hci_le_splitter_cur_tx_in_flight = 0;
}

int hci_le_splitter_init_done(struct hci_dev *hdev)
{
	spin_lock(&lock);
	smp_rmb();

	if (!cur_dev) {
		cur_dev = hdev;
		printk("HCI splitter registered on dev %p\n", hdev);

		local_lmp_ver = -1;
		le_bufs = -1;
		le_waiting_on_opcode = 0;

	} else {
		printk("HCI splitter ignoring dev %p\n", hdev);
	}

	smp_wmb();
	reset_tracked_le_conns();
	spin_unlock(&lock);
	return 0;
}

int hci_le_splitter_deinit(struct hci_dev *hdev)
{
	spin_lock(&lock);
	smp_rmb();
	if (cur_dev && cur_dev == hdev) {
		cur_dev = NULL;
		printk("HCI splitter unregistered on dev %p\n", hdev);
	}
	smp_wmb();

	spin_unlock(&lock);
	return 0;
}

int hci_le_splitter_init_fail(struct hci_dev *hdev)
{
	return hci_le_splitter_deinit(hdev);
}

static void hci_le_splitter_stack_shutdown(void)
{
	//TODO
	printk("shutdown");
}

static void hci_le_splitter_stack_prepare(void)
{
	//TODO
	printk("prepare");
}

static void hci_le_splitter_reset(void)
{
	hci_le_splitter_stack_shutdown();
	reset_tracked_le_conns();
}

bool hci_le_splitter_tx(struct hci_dev *hdev, struct sk_buff *skb)
{
	bool ret = true, skipsem = false;

	smp_rmb();
	if (hdev != cur_dev)
		return true;

	if (bt_cb(skb)->pkt_type == HCI_COMMAND_PKT) {

		uint16_t opcode = hci_skb_opcode(skb);

		if (opcode == HCI_OP_RESET) {

			static bool first = true;
			if (!first)
				printk("unexpected chip reset\n");
			first = false;
			hci_le_splitter_reset();
			skipsem = true;

		} else if (opcode == HCI_OP_WRITE_LE_HOST_SUPPORTED) {

			struct hci_cp_write_le_host_supported *params = (struct hci_cp_write_le_host_supported*)skb->data;

			if (params->le)
				printk("EDR stack enabling LE  -> bad\n");
			if (params->simul)
				printk("EDR stack enabling simul -> bad\n");

			params->le = 1;
			params->simul = 1;

		} else if (opcode == HCI_OP_SET_EVENT_MASK) {

			struct hci_cp_le_set_event_mask *params = (struct hci_cp_le_set_event_mask*)skb->data;
			uint64_t *mask_loc, mask, oldmask;

			mask_loc = (uint64_t*)params->mask;
			oldmask = mask = __le64_to_cpu(*mask_loc);

			if ((mask & evtsNeeded) != evtsNeeded) {
				printk("EDR stack blocked some vital events - BAD - fixing\n");
				mask |= evtsNeeded;
			}
			if (mask & evtsLE) {
				printk("EDR stack unmasked some events unexpectedly - OK, just weird\n");
			}
			mask |= evtsLE;
			*mask_loc = __cpu_to_le64(mask);
			printk("modified event mask 0x%08X%08X -> 0x%08X%08X\n",
				(uint32_t)(oldmask >> 32), (uint32_t)oldmask,
				(uint32_t)(mask >> 32), (uint32_t)mask);
			/* it is now safe to prepare our stack */
			hci_le_splitter_stack_prepare();

		} else if (hci_opcode_ogf(opcode) == HCI_OGF_LE) {

			printk("LE command (0x%x) from EDR stack!\n", hci_opcode_ocf(opcode));
			ret = false;
		}
	}
	if (ret && !skipsem && bt_cb(skb)->pkt_type == HCI_COMMAND_PKT)
		down(&cmd_sem);

	return ret;
}

static struct hci_le_splitter_le_conn *cid_find_le_conn(uint16_t cid)
{
	size_t i;
	for (i = 0; i < ARRAY_SIZE(hci_le_splitter_tracked_le_conns); i++)
		if (cid == hci_le_splitter_tracked_le_conns[i].conn_id)
			return hci_le_splitter_tracked_le_conns + i;
	return NULL;
}

static bool cid_is_le_conn(uint16_t cid)
{
	return !!cid_find_le_conn(cid);
}

static void hci_le_splitter_enq_packet(struct sk_buff *skb)
{

	//todo
	printk("enqueueing thing\n");
	kfree_skb(skb);
}

static bool hci_le_splitter_filter_le_meta(const struct hci_ev_le_meta *meta)
{
	const struct hci_ev_le_conn_complete *evt;
	/* We always pass LE meta events to the LE half of things.  This
	 * filter's main job is to look for successful LE connection completed
	 * events and record the connection ID in the hci_le_splitter_tracked_le_conns
	 * array used for filtering subsequent messages.
	 */
	if (HCI_EV_LE_CONN_COMPLETE != meta->subevent)
		return true;
	evt = (struct hci_ev_le_conn_complete *)(meta + 1);
	if (!evt->status) {
		uint16_t cid = __le16_to_cpu(evt->handle);
		size_t i;

		for (i = 0; i < ARRAY_SIZE(hci_le_splitter_tracked_le_conns); i++) {
			struct hci_le_splitter_le_conn *c = hci_le_splitter_tracked_le_conns + i;

			if (c->conn_id == INVALID_CONN_ID) {
				c->conn_id = cid;
				BUG_ON(c->tx_in_flight);
				break;
			}
		}

		/* At the point where we are receiving a connection completed
		 * event, we should always have room in our tracked array.  If
		 * we don't it can only be because of a bookkeeping bug.
		 */
		BUG_ON(i >= ARRAY_SIZE(hci_le_splitter_tracked_le_conns));
	}
	return true;
}

static bool hci_le_splitter_filter_disconn(struct hci_ev_disconn_complete *evt)
{
	uint16_t cid = __le16_to_cpu(evt->handle);
	struct hci_le_splitter_le_conn *c = cid_find_le_conn(cid);

	if (!c)
		return false;

	BUG_ON(hci_le_splitter_cur_tx_in_flight < c->tx_in_flight);
	c->conn_id = INVALID_CONN_ID;
	c->tx_in_flight = 0;
	hci_le_splitter_cur_tx_in_flight -= c->tx_in_flight;

	return true;
}

static bool hci_le_splitter_is_our_reply(uint16_t opcode)
{
	if (!le_waiting_on_opcode || le_waiting_on_opcode != opcode)
		return false;

	le_waiting_on_opcode = 0;
	return true;
}

static void hci_le_splitter_filter_ftr_page_0(uint8_t *features)
{
	if (features[4] & 0x40) {
		printk("features[0]: clearing 4,6 - LE supported\n");
		features[4] &= ~0x40;
	}
	if (features[6] & 0x02) {
		printk("features[0]: clearing 6,1 - EDR/LE simult\n");
		features[4] &= ~0x02;
	}
}

static bool hci_le_splitter_filter_cmd_complete(struct hci_ev_cmd_complete *evt)
{
	uint16_t opcode = __le16_to_cpu(evt->opcode);
	bool ours = hci_le_splitter_is_our_reply(opcode);
	int i;

	if (opcode == HCI_OP_LE_READ_BUFFER_SIZE) {

		struct hci_rp_le_read_buffer_size *lebufs = (struct hci_rp_le_read_buffer_size*)(evt + 1);

		le_bufs = lebufs->le_max_pkt;
	}

	if (opcode == HCI_OP_RESET) {
		/*
		 *	any and all command credits we have/had go out the
		 *	window after a reset, and we instead have one. This
		 *	code assures our semaphore acts that way too.
		 */
		while(!down_trylock(&cmd_sem));
		up(&cmd_sem);
	 } else if (opcode == HCI_OP_READ_LE_HOST_SUPPORTED && !ours) {
		struct hci_rp_read_le_host_supported *repl = (struct hci_rp_read_le_host_supported*)(evt + 1);

		if (repl->le)
			printk("host_support: clearing le\n");
		if (repl->simul)
			printk("host_support: clearing simul\n");
		repl->le = 0;
		repl->simul = 0;
	} else if (opcode == HCI_OP_READ_LOCAL_VERSION && !ours) {
		struct hci_rp_read_local_version *repl = (struct hci_rp_read_local_version*)(evt + 1);

		if (!repl->status) {

			local_lmp_ver = repl->lmp_ver;

			if (repl->hci_ver > BT_HCI_VERSION_3) {
				printk("Down BT HCI version from %d\n", repl->hci_ver);
				repl->hci_ver = BT_HCI_VERSION_3;
			}
			if (repl->lmp_ver > BT_LMP_VERSION_3) {
				printk("Down bt LMP version from %d\n", repl->lmp_ver);
				repl->lmp_ver = BT_LMP_VERSION_3;
			}
		}
	} else if (opcode == HCI_OP_READ_LOCAL_COMMANDS && !ours) {
		struct hci_rp_read_local_commands *repl = (struct hci_rp_read_local_commands*)(evt + 1);

		if (repl->commands[24] & 0x60)
			printk("supported commands: ~LE in byte 24\n");
		repl->commands[24] &= ~0x60;
		/* these are LE commands */
		for (i = 25; i <= 28; i++) {
			if (repl->commands[i])
				printk("supported commands: clearing byte %d\n", i);
			repl->commands[i] = 0;
		}
	} else if (opcode == HCI_OP_READ_LOCAL_FEATURES && !ours) {
		struct hci_rp_read_local_features *repl = (struct hci_rp_read_local_features*)(evt + 1);

		hci_le_splitter_filter_ftr_page_0(repl->features);
	} else if (opcode == HCI_OP_READ_LOCAL_EXT_FEATURES && !ours) {
		struct hci_rp_read_local_ext_features *repl = (struct hci_rp_read_local_ext_features*)(evt + 1);

		if (repl->page == 0) {
			hci_le_splitter_filter_ftr_page_0(repl->features);
		} else if (repl->page == 1) {
			if (repl->features[0] & 0x02) {
				printk("features[1]: clearing 0,1 - LE supported\n");
				repl->features[4] &= ~0x02;
			}
			if (repl->features[0] & 0x04) {
				printk("features[1]: clearing 0,2 - EDR/LE simult\n");
				repl->features[4] &= ~0x04;
			}
		}
	} else if (opcode == HCI_OP_READ_BUFFER_SIZE) {
		struct hci_rp_read_buffer_size *repl = (struct hci_rp_read_buffer_size*)(evt + 1);
		uint16_t pkts, edr_pkts, le_pkts, reported_pkts;

		pkts = __le16_to_cpu(repl->acl_max_pkt);
		/* If we cannot hit our target number of payloads and
		 * leave at least that many payloads for the EDR
		 * stack, then give 1/2 rounded up to the normal stack,
		 * and 1/2 rounded down to LE.
		 */
		if (pkts < (2 * HCI_LE_SPLITTER_BUFFER_TARGET))
			le_pkts = pkts >> 1;
		else
			le_pkts = HCI_LE_SPLITTER_BUFFER_TARGET;
		edr_pkts = pkts - le_pkts;
		reported_pkts = ours ? le_pkts : edr_pkts;
		printk("Chip has %hu buffers, telling %s that it may have %hu buffers.\n", pkts, ours ? "LE" : "EDR", reported_pkts);
		repl->acl_max_pkt = __cpu_to_le64(reported_pkts);

	      	hci_le_splitter_max_tx_in_flight = le_pkts;
	} else if (hci_opcode_ogf(opcode) == HCI_OGF_LE && !ours) {

		printk("unexpected LE cmd complete");
	}

	return ours;
}

static bool hci_le_splitter_filter_cmd_status(struct hci_ev_cmd_status *evt)
{
	uint16_t opcode = __le16_to_cpu(evt->opcode);
	bool ours = hci_le_splitter_is_our_reply(opcode);
	
	if (hci_opcode_ogf(opcode) == HCI_OGF_LE && !ours)
		printk("unexpected LE status");

	return ours;
}

static bool hci_le_splitter_filter_num_comp_pkt(struct hci_ev_num_comp_pkts *evt,  int *len_chng)
{
	int le_pkts = 0, edr_pkts = 0, le_conns = 0, edr_conns = 0, le_nonzero_conns = 0, edr_nonzero_conns = 0, pkts, i, j;

	//first see how many of each packets there are (ours and bluez's)
	for (i = 0; i < evt->num_hndl; i++) {

		pkts = __le16_to_cpu(evt->handles[i].count);

		if (cid_is_le_conn(__le16_to_cpu(evt->handles[i].handle))) {
			le_conns++;
			le_pkts += pkts;
			if (pkts)
				le_nonzero_conns++;
		} else {
			edr_conns++;
			edr_pkts += pkts;
			if (pkts)
				edr_nonzero_conns++;
		}
	}

	//if we have le packets, send an event to LE stack
	if (le_nonzero_conns) {

		struct sk_buff *le_evt = bt_skb_alloc(HCI_EVENT_HDR_SIZE + sizeof(struct hci_ev_num_comp_pkts) + sizeof(struct hci_comp_pkts_info) * le_nonzero_conns, GFP_ATOMIC);
		if (le_evt) {	//if this fails, you have biger problems...

			struct hci_event_hdr *new_hdr = (void *) le_evt->data;
			struct hci_ev_num_comp_pkts *new_evt = (struct hci_ev_num_comp_pkts*)( ((uint8_t *) le_evt->data) + HCI_EVENT_HDR_SIZE);

			hci_skb_pkt_type(le_evt) = HCI_EVENT_PKT;
			new_hdr->evt = HCI_EV_NUM_COMP_PKTS;

			new_evt->num_hndl = 0;
			for (i = 0; i < evt->num_hndl; i++) {

				pkts = __le16_to_cpu(evt->handles[i].count);

				if (pkts && cid_is_le_conn(__le16_to_cpu(evt->handles[i].handle))) {

					new_evt->handles[new_evt->num_hndl].handle = evt->handles[i].handle;
					new_evt->handles[new_evt->num_hndl].count = evt->handles[i].count;
					new_evt->num_hndl++;
				}
			}

			hci_le_splitter_enq_packet(le_evt);
		}
	}

	//if we had le conns at all, shrink the packet to remove them
	if (le_conns) {

		for (i = 0, j = 0; i < evt->num_hndl; i++) {
			if (cid_is_le_conn(__le16_to_cpu(evt->handles[i].handle)))
				continue;
			evt->handles[j].handle = evt->handles[i].handle;
			evt->handles[j].count = evt->handles[i].count;
			j++;
		}

		//record how many bytes we shed
		*len_chng = (j - i) * sizeof(struct hci_comp_pkts_info);

		//adjust counter
		evt->num_hndl = j;
	}

	//if any EDR packets left in the event, it is not ours to claim
	return !evt->num_hndl;
}


static bool hci_le_splitter_rx_evt(struct sk_buff *skb) //called with lock held
{
	struct hci_event_hdr *hdr = (void *) skb->data;
	uint8_t *evt_data = ((uint8_t *) skb->data) + HCI_EVENT_HDR_SIZE;
	struct hci_ev_le_meta *le_meta = (struct hci_ev_le_meta *)evt_data;
	struct hci_ev_cmd_status *cmd_status = (struct hci_ev_cmd_status*)evt_data;
	struct hci_ev_cmd_complete *cmd_complete = (struct hci_ev_cmd_complete*)evt_data;
	struct hci_ev_encrypt_change *encr_chg = (struct hci_ev_encrypt_change*)evt_data;
	struct hci_ev_disconn_complete *disconn = (struct hci_ev_disconn_complete*)evt_data;
	struct hci_ev_num_comp_pkts *num_comp_pkts = (struct hci_ev_num_comp_pkts*)evt_data;
	struct hci_ev_key_refresh_complete *key_refr = (struct hci_ev_key_refresh_complete*)evt_data;
	bool isours = false, enq_if_ours = true;
	int len_chng = 0;

	switch (hdr->evt) {
	case HCI_EV_DISCONN_COMPLETE:
		isours = hci_le_splitter_filter_disconn(disconn);
		break;
	case HCI_EV_ENCRYPT_CHANGE:
		isours = cid_is_le_conn(__le16_to_cpu(encr_chg->handle));
		break;
	case HCI_EV_CMD_COMPLETE:
		if (cmd_complete->ncmd) {
			up(&cmd_sem);
		}
		isours = hci_le_splitter_filter_cmd_complete(cmd_complete);
		break;
	case HCI_EV_CMD_STATUS:
		if (cmd_status->ncmd) {
			up(&cmd_sem);
		}
		isours = hci_le_splitter_filter_cmd_status(cmd_status);
		break;
	case HCI_EV_NUM_COMP_PKTS:
		isours = hci_le_splitter_filter_num_comp_pkt(num_comp_pkts, &len_chng);
		enq_if_ours = false;
		break;
	case HCI_EV_KEY_REFRESH_COMPLETE:
		isours = cid_is_le_conn(__le16_to_cpu(key_refr->handle));
		break;
	case HCI_EV_LE_META:
		isours = hci_le_splitter_filter_le_meta(le_meta);
		break;
	}

	skb->len += len_chng;

	if (isours && enq_if_ours)
		hci_le_splitter_enq_packet(skb);

	return !isours;
}

bool hci_le_splitter_rx(struct hci_dev *hdev, struct sk_buff *skb)
{
	__u16 acl_handle, acl_flags;
	bool ret = true;

	spin_lock(&lock);
	
	if (hdev == cur_dev) {
		
		switch (hci_skb_pkt_type(skb)) {
		case HCI_EVENT_PKT:
			if (HCI_EVENT_HDR_SIZE > skb->len)	//invalid (too small) packet - let bluez handle it
				break;

			ret = hci_le_splitter_rx_evt(skb);
			break;

		case HCI_ACLDATA_PKT:
			//data - could be ours. look into it

			if (HCI_ACL_HDR_SIZE > skb->len)	//invalid (too small) packet - let bluez handle it
				break;

			acl_handle = __le16_to_cpu(((struct hci_acl_hdr*)skb->data)->handle);
			acl_flags  = hci_flags(acl_handle);
			acl_handle = hci_handle(acl_handle);

			if (cid_is_le_conn(acl_handle)) {
				hci_le_splitter_enq_packet(skb);
				ret = false;
			}
			break;

		case HCI_SCODATA_PKT:
			//SCO data is never for LE
			break;

		default:
			//let weird things go to bluez
			break;
		}
	}
	spin_unlock(&lock);

	return ret;
}

