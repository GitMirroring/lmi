#!/bin/sh

# Create a chroot for cross-building "Let me illustrate...".
#
# Copyright (C) 2016, 2017, 2018, 2019, 2020 Gregory W. Chicares.
#
# This program is free software; you can redistribute it and/or modify
# it under the terms of the GNU General Public License version 2 as
# published by the Free Software Foundation.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with this program; if not, write to the Free Software Foundation,
# Inc., 51 Franklin St, Fifth Floor, Boston, MA 02110-1301, USA
#
# http://savannah.nongnu.org/projects/lmi
# email: <gchicares@sbcglobal.net>
# snail: Chicares, 186 Belle Woods Drive, Glastonbury CT 06033, USA

# CODENAME: debian release wanted in chroot (like `lsb_release --codename`)
# CHRTVER : local serial number (nothing to do with /etc/debian_version)
# CHRTNAME: physical name of chroot (SCHROOT_CHROOT_NAME)

# shellcheck disable=SC2034
#   (this file should only be sourced)

# $(logname) should do what POSIX says, even if gnome disagrees:
#   https://bugzilla.gnome.org/show_bug.cgi?id=747046
# A more complicated method can be considered if this becomes an
# actual problem for lmi.

set -vx

CODENAME=bullseye
CHRTVER=1
CHRTNAME=lmi_${CODENAME}_${CHRTVER}
#NORMAL_USER=$(id -un "$(logname)")
#NORMAL_USER_UID=$(id -u "$(logname)")
#NORMAL_GROUP=$(id -gn "$(logname)")
#NORMAL_GROUP_GID=$(id -g "$(logname)")
NORMAL_USER=${HOST_NORMAL_USER}
NORMAL_USER_UID=${HOST_NORMAL_USER_UID}
NORMAL_GROUP=${HOST_NORMAL_GROUP}
NORMAL_GROUP_GID=${HOST_NORMAL_GROUP_GID}
# GIT_URL_BASE=https://git.savannah.nongnu.org/cgit/lmi.git/plain
# For a server that, bizarrely, blocks gnu.org but allows github.com:
GIT_URL_BASE=https://github.com/vadz/lmi/raw/master

set +vx

assert_su()
{
if [ "$(id -u)" -ne 0 ]; then
   echo "Must be run as root."
   exit 1
fi
}

assert_not_su()
{
if [ "$(id -u)" -eq 0 ]; then
   echo "Must not be run as root."
   exit 1
fi
}

assert_chrooted()
{
if [ -z "$SCHROOT_CHROOT_NAME" ]; then
   echo "Must be run in chroot."
   exit 1
fi
}

assert_not_chrooted()
{
if [ -n "$SCHROOT_CHROOT_NAME" ]; then
   echo "Must not be run in chroot."
   exit 1
fi
}
