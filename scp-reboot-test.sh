#!/bin/bash

DUT_IP=172.18.193.23

for (( ; ; ))
do
rm reboot.log
ssh root@$DUT_IP reboot
sleep 30s
ssh root@$DUT_IP dmesg > reboot.log 2>&1

for (( ; ; ))
do
	if grep -e 'No route to host' -e 'Connection refused' reboot.log
	then
		ssh root@$DUT_IP dmesg > reboot.log
	else
		break
	fi
	sleep 5s
done

if ! grep 'scp-c1 is now up' reboot.log
then
	echo 'scp-c1 boot fail'
	break
fi

if ! grep 'scp is now up' reboot.log
then
	echo 'scp boot fail'
	break
fi
done
