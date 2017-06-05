#include "hideep.h"
#include "hideep_isp.h"

int hideep_pgm_r_reg(struct hideep_t *ts, unsigned int addr, unsigned int *val)
{
	int ret = 0;
	struct pgm_packet packet;

	packet.header.w[0] = htonl(0x00);
	packet.header.w[1] = htonl(addr);

	ret = hideep_pgm_r_mem(ts, addr, &packet, 4);

	if (ret < 0) {
		goto err;
	}
	
	*val = packet.payload[0];

err:
	return ret;
}

int hideep_pgm_w_reg(struct hideep_t *ts, unsigned int addr, unsigned int data)
{
	int ret = 0;
	struct pgm_packet packet;

	packet.header.w[0] = htonl(0x80);
	packet.header.w[1] = htonl(addr);
	packet.payload[0] = data;

	ret = hideep_pgm_w_mem(ts, addr, &packet, 4);

	return ret;
}

int hideep_pgm_w_mem(struct hideep_t *ts, unsigned int addr, struct pgm_packet *packet, unsigned int len)
{
	int ret = 0;
	int i;

	if ((len % 4) != 0)
		return -1;

	mutex_lock(&ts->i2c_mutex);
	packet->header.w[0] = htonl((0x80 | (len / 4-1)));
	packet->header.w[1] = htonl(addr);

	for (i = 0; i < NVM_PAGE_SIZE / sizeof(unsigned int); i++)
		packet->payload[i] = htonl(packet->payload[i]);

	ret = i2c_master_send(ts->client, (unsigned char*)&packet->header.b[3], (len+5));
	if (ret < 0) {
		goto err;
	}
err:
	mutex_unlock(&ts->i2c_mutex);
	return ret;
}

int hideep_pgm_r_mem(struct hideep_t *ts, unsigned int addr, struct pgm_packet *packet, unsigned int len)
{
	int ret = 0;
	int i;

	if ((len % 4) != 0)
		return -1;

	mutex_lock(&ts->i2c_mutex);
	packet->header.w[0] = htonl((0x00 | (len / 4-1)));
	packet->header.w[1] = htonl(addr);

	ret = i2c_master_send(ts->client, (unsigned char*)&packet->header.b[3], 5);
    
	if (ret < 0) {
		goto err;
	}

	ret = i2c_master_recv(ts->client, (unsigned char*)packet->payload, len);
	
	if (ret < 0) {
		goto err;
	}

	for(i = 0; i < NVM_PAGE_SIZE / sizeof(unsigned int); i++)
		packet->payload[i] = htonl(packet->payload[i]);

err:
	mutex_unlock(&ts->i2c_mutex);
	return ret;
}
