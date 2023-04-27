struct aux_msg {
	u8 cmd;
	u32 addr;
	u8 len;
	u8 data[16];
};

enum {
	AUX_MSG_REQUEST,
	AUX_MSG_RESPONSE,
};

void push_aux_msg(struct aux_msg *msg, int type);
void print_aux_messages(void);

extern u8 default_edid[256];
extern u8 default_edid_blocks;
