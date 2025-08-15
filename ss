#!/bin/sh

#
# Sergey Senozhatsky <senozhatsky@chromium.org>
#
# GPLv2
#

declare -a BLOATFILES=("vmlinux")

# export BOARD=dut
# cros_workon --board ${BOARD} start chromeos-kernel-5_10
# cros_workon_make --board=${BOARD} chromeos-kernel-5_10 --install

# chromeos-firmwareupdate -m autoupdate --force

VER=5_10
KERNEL=chromeos-kernel-${VER}
DIR=/build/${BOARD}/var/cache/portage/sys-kernel/${KERNEL}/
SILENT=${S}

function fugitive
{
	git config --local core.worktree $PWD
}

function run_mem_pressure
{
#	echo "RUN: while [ 1 ]; do cat /proc/meminfo | grep ShmemHuge >> /tmp/huge-stats; sleep 10s; done"
#	tast run -var platform.MemoryPressure.enableARC=1 $BOARD platform.MemoryPressure.vm
#	scp $BOARD:/tmp/huge-stats .

#	tast run $BOARD memory.Stress.vm
	tast run $BOARD platform.MemoryPressure

#	ssh -q -o "StrictHostKeyChecking no" $BOARD 'reboot & exit'

#	echo "vmstat --------------------------------------------------------"
#	ssh -q -o "StrictHostKeyChecking no" $BOARD 'cat /proc/vmstat'
#
#	echo "meminfo -------------------------------------------------------"
#	ssh -q -o "StrictHostKeyChecking no" $BOARD 'cat /proc/meminfo'
#
#	echo "pagetypeinfo --------------------------------------------------"
#	ssh -q -o "StrictHostKeyChecking no" $BOARD 'cat /proc/pagetypeinfo'
#
#	echo "buddyinfo -----------------------------------------------------"
#	ssh -q -o "StrictHostKeyChecking no" $BOARD 'cat /proc/buddyinfo'
#
#	echo "goneinfo ------------------------------------------------------"
#	ssh -q -o "StrictHostKeyChecking no" $BOARD 'cat /proc/zoneinfo'
}

function run_suspend_test
{
	ssh -q -o "StrictHostKeyChecking no" $BOARD \
	'
	function filter_messages
	{
		local pattern=$1
		local n=`dmesg | grep -c "${pattern}"`
		echo -n "Looking up ${pattern} in dmesg: "
		if [ $n -ne 0 ]; then
			echo "........... ERROR"
			exit 1
		else
			echo "........... OK"
		fi
	}

	cp /var/log/messages /var/log/messages.old
	truncate --size 0 /var/log/messages

	for i in {1..3}; do
		echo "Suspend";

		suspend_stress_test -c 1 --suspend_min 7 --suspend_max 11 --nopm_print_times;
		if [ $? -ne 0 ]; then
			echo "Failed to suspend the VM";
			exit 1;
		fi

		filter_messages "Call Trace:" 1
		filter_messages "BUG: KASAN:" 1

		sleep 17s;
		echo "Continue";
	done'
}

function dut_reboot
{
	ssh -q -o "StrictHostKeyChecking no" $BOARD \
	'
	function filter_messages
	{
		local pattern=$1
		local n=`cat /sys/fs/pstore/console-ramoops-0 | grep -c "${pattern}"`
		echo -n "Looking up ${pattern} in ramoops: "
		if [ $n -ne 0 ]; then
			echo "Pattern ${pattern} found"
			exit 1
		else
			echo "........... OK"
		fi
	}

	echo "Connected"
	filter_messages "Call Trace:"
	filter_messages "BUG: KASAN:"

	sleep 2s

	echo "Reboot, bye bye"
	reboot & exit'
}

function run_vm
{
	tast run $BOARD arc.Boot.vm
	ssh -q -o "StrictHostKeyChecking no" $BOARD 'cat /proc/meminfo | grep Huge'
}

function run_multivm
{
	tast run $BOARD multivm.LifecycleShifting.arc_host
}

function run_lacrosvm
{
	tast run $BOARD multivm.LifecycleShifting.arc_host_lacros
}

function copyold
{
	for i in "${BLOATFILES[@]}"; do
		if [ -f ${DIR}/${i} ]; then
			echo ${i}

			if [ -f ${DIR}/${i}.old ]; then
				rm ${DIR}/${i}.old
			fi
			mv ${DIR}/${i} ${DIR}/${i}.old
		fi
	done
}

function bloatometer
{
	echo '' > report

	for i in "${BLOATFILES[@]}"; do
		if [ -f ${DIR}/${i}.old ]; then
			echo ${i} >> report

			./scripts/bloat-o-meter ${DIR}/${i}.old ${DIR}/${i} >> report
			echo '-------------------------' >> report
		fi
	done
}

function kaka
{
	# git fetch cros chromeos-6.1
	# git checkout cros/chromeos-6.1 -b kaka
	# work work work
	# repo upload -cbr .

	local V=`echo ${VER} | sed -r 's/_/./'`

	git fetch cros chromeos-${V}
	git checkout cros/chromeos-${V} -b kaka
}

function flash
{
	# --ab_update --bootonce
	~/chromiumos/src/scripts/update_kernel.sh --clean --remote_bootargs --ab_update --remote ${BOARD}
}

KERN_USE=""

function build
{
	local INSTALL="$1"

	if [ "g$SILENT" == "g" ]; then
		copyold
	fi

	if [ -f /build/${BOARD}/usr/lib/debug/boot/vmlinux ]; then
		sudo rm /build/${BOARD}/usr/lib/debug/boot/vmlinux.debug
		sudo rm /build/${BOARD}/usr/lib/debug/boot/vmlinux
		sudo rm /build/${BOARD}/boot/vmlinuz
	fi

	export FEATURES="-sandbox -ipc-sandbox -network-sandbox -usersandbox"
	time USE="$USE $KERN_USE" FEATURES="$FEATURES noclean" cros_workon_make --board=${BOARD} ${INSTALL} ${KERNEL}
	if [ $? -ne 0 ]; then
		echo "ERROR: abort"
		exit 1
	fi

	if [ "g$SILENT" == "g" ]; then
		bloatometer
	fi
}

function build_install
{
	build --install
}

function build_noinstall
{
	build
}

function emerge
{
	if [ "g$SILENT" == "g" ]; then
		copyold
	fi

	# list USE flags
	# emerge -av $(package)

	#"pcserial lockdebug kasan kgdb vtconsole"
	export FEATURES="-sandbox -ipc-sandbox -network-sandbox -usersandbox"
	time USE="$USE $KERN_USE" emerge-${BOARD} ${KERNEL}
	if [ $? -ne 0 ]; then
		echo "ERROR: abort"
		exit 1
	fi

	if [ "g$SILENT" == "g" ]; then
		bloatometer
	fi
}

function deploy
{
	cros deploy ssh://${BOARD} ${KERNEL}
	if [ $? -ne 0 ]; then
		echo "ERROR: abort"
		exit 1
	fi
}

function report
{
	if [ -f ./report ]; then
		cat ./report | less
	fi
}

function run_mem_test
{
	gsutil cp gs://chromiumos-test-assets-public/tast/cros/arcapp/ArcAppLoadingTest_x86_20210428.apk .
	if [ $? != 0 ]; then
		echo "Cannot obtain arcapploading"
		exit 1
	fi

	scp ArcAppLoadingTest_x86_20210428.apk ${BOARD}:/home/
	if [ $? != 0 ]; then
		echo "Cannot scp arcapploading"
		exit 2
	fi

	echo "adb install ArcAppLoadingTest_x86_20210428.apk"
	echo "adb shell am instrument -w -e class org.chromium.arc.testapp.apploading.MemoryTest org.chromium.arc.testapp.apploading"
}

function app_loading_filter
{
	local DATE=`date +"%Y%m%d"`
	local FILE=$1

	if [ ! -f /tmp/tast/results/${DATE}*/tests/arc.AppLoadingPerf.vm/${FILE} ]; then
		return
	fi

	echo $FILE
	cat /tmp/tast/results/${DATE}*/tests/arc.AppLoadingPerf.vm/${FILE}

	cat /tmp/tast/results/${DATE}*/tests/arc.AppLoadingPerf.vm/${FILE} | grep 'Time:' | sed -e "s/Time: //" >> TOTALS-time-${FILE}
	cat /tmp/tast/results/${DATE}*/tests/arc.AppLoadingPerf.vm/${FILE} | grep '_score=' | sed -e "s/.*_score=//" >> TOTALS-score-${FILE}
	cat /tmp/tast/results/${DATE}*/tests/arc.AppLoadingPerf.vm/${FILE} | grep '_duration=' | sed -e "s/.*_duration=//" >> TOTALS-duration-${FILE}
}

function show_app_loading
{
	local DATE=`date +"%Y%m%d"`

	if [ ! -d /tmp/tast/results/${DATE}*/tests/arc.AppLoadingPerf.vm ]; then
		for f in TOTALS-*; do
			echo "------------- ${f} -------------"
			cat ${f}
		done
		exit 0
	fi

	rm TOTALS-*

	app_loading_filter decompression_test_log.txt
	app_loading_filter file_esd_test_log.txt
	app_loading_filter file_ext4_test_log.txt
	app_loading_filter file_obb_test_log.txt
	app_loading_filter file_squashfs_test_log.txt
	app_loading_filter memory_test_log.txt
	app_loading_filter network_test_log.txt
	app_loading_filter opengl_test_log.txt
	app_loading_filter ui_test_log.txt

	rm -fr /tmp/tast/results/${DATE}*/tests/arc.AppLoadingPerf.vm
}

function run_app_loading
{
	tast run -var platform.MemoryPressure.enableARC=1 $BOARD arc.AppLoadingPerf.vm
}

function run_perfetto
{
	ssh -q -o "StrictHostKeyChecking no" $BOARD 'perfetto -t 120s -b 32mb -o /tmp/pf-host.trace sched freq am idle'
	echo "/tmp/perfetto-trace-host"
}

function run_guest_perfetto
{
	ssh -q -o "StrictHostKeyChecking no" $BOARD 'adb shell "perfetto -t 64s -b 32mb --out /data/misc/perfetto-traces/pf-guest.trace sched freq am idle"'
	ssh -q -o "StrictHostKeyChecking no" $BOARD 'cd /tmp; adb pull /data/misc/perfetto-traces/pf-guest.trace'
	scp $BOARD:/tmp/pf-guest.trace .
}

bless() {
	local REV=$1

	# --reviewers hidenorik@chromium.org --reviewers ribalda@chromium.org --reviewers fshao@chromium.org
	gerrit --log-level info review -l V+1 `gerrit --raw deps ${REV}`
}

land() {
	local REV=$1

	gerrit --log-level info review -l V+1 `gerrit --raw deps ${REV}`
	gerrit label-cq $(gerrit --raw deps ${REV}) 2
}

wipe() {
	if [ -e /build/${BOARD}/tmp/portage/sys-kernel/chromeos-kernel-${VER}-9999/ ]; then
		echo "Wipe: /build/${BOARD}/tmp/portage/sys-kernel/chromeos-kernel-${VER}-9999"
		sudo rm -fr /build/${BOARD}/tmp/portage/sys-kernel/chromeos-kernel-${VER}-9999
	fi

	if [ -e /build/${BOARD}/var/cache/portage/sys-kernel/chromeos-kernel-${VER} ]; then
		echo "Wipe: /build/${BOARD}/var/cache/portage/sys-kernel/chromeos-kernel-${VER}"
		rm -fr /build/${BOARD}/var/cache/portage/sys-kernel/chromeos-kernel-${VER}
	fi
}

jump() {
	local dst=`echo $1 | sed -r 's/\./_/'`
	local src=$(equery-${BOARD} list "*" | grep "chromeos-kernel")

	echo ":: unmerge ${src} and merge chromeos-kernel-${dst}"

	emerge-${BOARD} --unmerge ${src}
	emerge-${BOARD} chromeos-kernel-${dst}

	sudo rm -rf /build/${BOARD}/var/cache/portage/sys-kernel/
}

stacktrace() {
	./scripts/decode_stacktrace.sh ../../../../out/build/$BOARD/var/cache/portage/sys-kernel/chromeos-kernel-$VER/vmlinux ../../../../out/build/$BOARD/var/cache/portage/sys-kernel/chromeos-kernel-$VER/  < trace
}

case "g$1" in
	"gwipe")
		wipe
		;;
	"gs")
		build_install
		flash
		#emerge
		;;
	"gmem_pressure")
		run_mem_pressure
		;;
	"gmem_test")
		run_mem_test
		;;
	"gsuspend")
		run_suspend_test
		;;
	"gmultivm")
		run_multivm
		;;
	"gland")
		land $2
		;;
	"gbless")
		bless $2
		;;
	"gkaka")
		kaka
		;;
	"gjump")
		jump $2
		;;
	"gtrace")
		stacktrace
		;;
	"greboot")
		for i in {1..2048}; do
			echo ":: dut reboot iteration #$i"
			dut_reboot
			echo ":: sleep 56s"
			sleep 56s
		done
		;;
	*)
		build_noinstall
		;;
esac
