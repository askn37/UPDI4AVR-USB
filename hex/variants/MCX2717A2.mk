###
### make -f MCX2717A2.mk [build|compile|clean]
###

SKETCH  = UPDI4AVR-USB
VARIANT = MCX2717A2
TARGET  = AVR64DU32

CODE_HEX = $(SKETCH).ino.hex
FUSE_HEX = $(SKETCH).ino.fuse

# Additional environment variables can be specified here.

BUILD_OPT = --clean --warnings all --build-path ./build --build-property "build.buildopt=-DHAL_PROFILE=\"HAL/$(VARIANT).h\""

### arduino-cli @1.0.x is required. ###

ACLIPATH=
SDKURL = --additional-urls https://askn37.github.io/package_multix_zinnia_index.json

# FQBN : You only need to specify the menu items that differ from the defaults.

FQBN = "MultiX-Zinnia:modernAVR:AVRDU_noloader:\
01_variant=$(TARGET),\
02_clock=20MHz,\
21_resetpin=Reset,\
27_fusefile=Upload,\
90_console_baud=500000bps"

### Make rule ###

MF := $(MAKEFILE_LIST)

build: FORCE
	$(MAKE) -f $(MF) compile
#	@$(eval TOOLS := $(shell dirname $(shell cat ../build/compile_commands.json | grep toolchain | head -n1) | tr -d '"'))
#	@$(TOOLS)/avr-size -A ../build/$(SKETCH).ino.elf
	@mv ./build/$(CODE_HEX) hex/$(VARIANT).hex
	@mv ./build/$(FUSE_HEX) hex/$(VARIANT).fuse
	@ls -lh hex/$(VARIANT).*
	@$(MAKE) -f $(MF) clean

compile:
	$(ACLIPATH)arduino-cli compile --fqbn $(FQBN) $(BUILD_OPT) $(SDKURL) ../..

clean:
	@touch ./build/__temp
	@rm -rf ./build/*

FORCE:
