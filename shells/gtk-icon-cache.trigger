#!/bin/sh

#
# Copyright (c) KylinSoft  Co., Ltd. 2024. All rights reserved.
#
# kaiming is licensed under the GPL v2.0+.
#
# See the LICENSE file for more details.
#

#. /etc/profile.d/kaiming.sh
#
#if command -v gtk-update-icon-cache >/dev/null && test -d "$1/exports/share/icons/hicolor"; then
#    cp /usr/share/icons/hicolor/index.theme "$1/exports/share/icons/hicolor/"
#    for dir in "$1"/exports/share/icons/*; do
#        if test -f "$dir/index.theme"; then
#            if ! gtk-update-icon-cache --quiet "$dir"; then
#                echo "Failed to run gtk-update-icon-cache for $dir"
#                exit 1
#            fi
#        fi
#    done
#fi
#
#if command -v gtk-update-icon-cache >/dev/null && test -d "$1/share/icons/hicolor"; then
#    cp /usr/share/icons/hicolor/index.theme "$1/share/icons/hicolor/"
#    for dir in "$1"/share/icons/*; do
#        if test -f "$dir/index.theme"; then
#            if ! gtk-update-icon-cache --quiet "$dir"; then
#                echo "Failed to run gtk-update-icon-cache for $dir"
#                exit 1
#            fi
#        fi
#    done
#fi
