#
# Makefile for the RaiBooster Application for PIC 18F26K80
# C 2024 - 2026 Rainer Müller
#
.PHONY:	all debug clean check

# adapt the following lines to your production environment:
ifneq ($(findstring Windows,$(shell echo %os%)),)
CC = "C:\Program Files\Microchip\xc8\v3.10\bin\xc8-cc.exe"
DFP = -mdfp=$(shell echo %userprofile%)/.mchp_packs/Microchip/PIC18F-K_DFP/1.15.303/xc8
else
CC = /opt/microchip/xc8/v3.00/bin/xc8-cc
# DFP = -mdfp=$(shell echo $$HOME)/.mchp_packs/Microchip/PIC18F-K_DFP/1.15.303/xc8
endif

# --------------------- PROJECT SETUP ------------------

# specific and common source files used:
SSRC = main.c application.c railcom.c
CSRC = can.c uart.c

# project name, processor and options:
PRO = raibooster
CPU = 18F26K80
OPT := -mcpu=$(CPU) $(DFP) -I"." -I"../common" -std=c99 -c -Wa,-a -mdefault-config-bits
OPTL := -mno-keep-startup
CHKOPT = --enable=all --suppress=missingInclude --suppress=missingIncludeSystem

ifneq ($(findstring debug,$(MAKECMDGOALS)),)
TYPE_IMAGE = DEBUG_RUN
endif

ifeq ($(TYPE_IMAGE), DEBUG_RUN)
BRA := debug
OPT += -D__DEBUG=1 -mdebugger=pickit3 -Og
else
BRA := prod
OPT += -O2
endif

OPTL += $(OPT) -Wl,-Map=$(BRA)/$(PRO).map -Wl,--memorysummary,$(BRA)/memoryfile.xml

include ../common/common.mk
