#
# Makefile include for projects based on PIC 18F26K80
# C 2026 Rainer Müller
#

OBJ := $(BRA)/obj
MOD = $(addprefix $(OBJ)/, $(patsubst %.c, %.p1, $(SSRC) $(CSRC)))

# --------------------- PRODUCTION ---------------------

all: $(BRA)/$(PRO).elf
debug: $(BRA)/$(PRO).elf

$(BRA)/$(PRO).elf: $(MOD)
	$(CC) $(OPTL) -o $(BRA)/$(PRO).elf $(MOD)

$(OBJ)/%.p1 : %.c
	$(CC) $(OPT) $< -o $@

$(OBJ)/%.p1 : ../common/%.c
	$(CC) $(OPT) $< -o $@

-include $(OBJ)/*.d

# ------------------ MKDIR AND CLEAN -------------------

$(MOD): | $(OBJ)

ifneq ($(findstring Windows,$(shell echo %os%)),)
$(OBJ):
	-mkdir prod\obj
	-mkdir debug\obj

clean:
	del /F /Q prod\obj\*.* prod\*.*
	del /F /Q debug\obj\*.* debug\*.*
else
$(OBJ):
	-mkdir -p prod/obj
	-mkdir -p debug/obj

clean:
	rm -f prod/obj/*.* prod/*.*
	rm -f debug/obj/*.* debug/*.*

# ---------------------- CPPCHECK ----------------------

check:
	cppcheck $(CHKOPT) $(SSRC) $(addprefix ../common/, $(CSRC)) 2> cppcheck.txt 1| cat
endif
