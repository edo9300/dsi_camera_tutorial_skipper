# SPDX-License-Identifier: CC0-1.0
#
# SPDX-FileContributor: Antonio Niño Díaz, 2023-2024

BLOCKSDS	?= /opt/blocksds/core

# User config

NAME		:= camera_tutorial_skipper
GAME_TITLE	:= Camera Tutorial Skipper
GAME_SUBTITLE :=
GAME_AUTHOR	:= edo9300

# Source code paths

NITROFSDIR	:= nitrofs

CXXFLAGS := -std=gnu++26

include $(BLOCKSDS)/sys/default_makefiles/rom_arm9/Makefile
