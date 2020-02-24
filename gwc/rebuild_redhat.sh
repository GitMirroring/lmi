#!/bin/sh

export HOST_NORMAL_USER
export HOST_NORMAL_USER_UID
export HOST_NORMAL_GROUP
export HOST_NORMAL_GROUP_GID
HOST_NORMAL_USER=$(id -un "$(logname)")
HOST_NORMAL_USER_UID=$(id -u "$(logname)")
HOST_NORMAL_GROUP=$(id -gn "$(logname)")
HOST_NORMAL_GROUP_GID=$(id -g "$(logname)")
cd /opt/lmi/src/lmi || exit 9
git pull
stamp=$(date -u +'%Y%m%dT%H%MZ')
# run as superuser, but redirect output as normal user
# shellcheck disable=SC2024
sudo -E ./install_redhat.sh >/home/REDACTED/rhlog_"${stamp}" 2>&1
cp -a /srv/chroot/lmi_bullseye_1/home/REDACTED/log  ~/lmi_rhlog_"${stamp}"
cp /srv/chroot/lmi_bullseye_1/tmp/lmi_bullseye_1-apt-get-log ~/apt-get-log-"${stamp}"
