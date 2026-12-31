#---------------------------------------------------------------------------------
# Gen6 Plugin - build file
#
# Usage (from the devkitPro shell):
#   make                  builds all the products of the selected game
#   make overlay          builds one product (the name of its folder: overlay,
#                         myhack...)
#   make GAME=X           builds for Pokemon X instead of Alpha Sapphire
#   make GAME=Y           builds for Pokemon Y
#   make GAME=OR          builds for Pokemon Omega Ruby
#   make GAME=AS          builds for Pokemon Alpha Sapphire (the default)
#   make run-overlay      builds one product, copies it to the SD card of the
#                         emulator and starts the game (needs config.mk)
#   make send-overlay     builds one product and sends it by FTP to the console
#                         (CONSOLE_FTP in config.mk, for example 192.168.1.94:5000)
#   make release-pack     builds the Alpha Sapphire plugin
#                         and makes dist/Gen6-Studio-Plugin-<version>.zip
#   make release          makes the zip, then publishes it on GitHub (needs gh)
#   make clean            removes all the build output
#
# Put your local settings (emulator, game dump, SD card) in config.mk.
# Copy config.mk.example to config.mk to start. Git ignores config.mk.
#---------------------------------------------------------------------------------
.SUFFIXES:
#---------------------------------------------------------------------------------

ifeq ($(strip $(DEVKITARM)),)
$(error "Please set DEVKITARM in your environment. export DEVKITARM=<path to>devkitARM")
endif

export TOPDIR ?= $(CURDIR)
include $(DEVKITARM)/3ds_rules

# Local settings. The file is optional: only `make run-<product>` needs it.
-include $(TOPDIR)/config.mk

# The target game: X, Y, OR or AS. XY and ORAS are the old names of X and AS.
GAME      ?= AS
ifeq ($(GAME),XY)
override GAME := X
endif
ifeq ($(GAME),ORAS)
override GAME := AS
endif

# The version that the plugin shows. A release on GitHub gives the number of
# its tag instead (see .github/workflows/release.yml).
PLUGIN_VERSION  := 8.0.0
# The three numbers of the version, for the .plgInfo (a suffix such as -rc1 is
# not a number).
VERSION_NUMBERS  = $(subst ., ,$(firstword $(subst -, ,$(PLUGIN_VERSION))))
PLUGIN_CREATOR  := ZettaD
# The name that the plugin shows, one for each game.
PLUGIN_NAME_X   := Kujira-1
PLUGIN_NAME_Y   := Kujira-2
PLUGIN_NAME_OR  := Sango-1
PLUGIN_NAME_AS  := Sango-2
PLUGIN_NAME     := $(PLUGIN_NAME_$(GAME))

# The links of the packs that the release README and notes show. Set them
# in config.mk.
POKEMON_MODELS_URL   ?= https://drive.google.com/file/d/1YgFf7eNm3bpnUxJ7xFQod6HtvWV6rjDw/view?usp=sharing
OVERWORLD_MODELS_URL ?= https://drive.google.com/file/d/1WghmLRZqxeH2gd0CmWTEP1VDFywphScH/view?usp=sharing
MUSIC_URL            ?= https://drive.google.com/file/d/16e-uJYl0zZbzPWCIFwjPsiPHwnlXFXBv/view?usp=sharing
TRAINER_MODELS_URL   ?= https://drive.google.com/file/d/1ph_P6EI7QYiVbTJeHZSUxzml-wrt1lsF/view?usp=sharing
GRASS_URL            ?= https://drive.google.com/file/d/1e54uM764ne0L0SSxjbT6bAY6Uq5h5Hfl/view?usp=sharing
BACKGROUNDS_URL      ?= https://drive.google.com/file/d/16jckbnAk6luJBVWIDAOiRWpp11xOjfUk/view?usp=sharing
PYTHON     ?= $(shell command -v python3 2>/dev/null || command -v python)

# The optimization of the release plugin. The plugin, its data and its heap
# share the memory of the .plgInfo (MemorySize): a smaller plugin leaves a
# bigger heap. -Os makes the smallest code. LTO=1 (the default) also removes
# the code and the data that no function uses, in all the files. `make LTO=0`
# builds without it, for example to compare the two.
LTO        ?= 1

LTO_FLAGS  := $(if $(filter 1,$(LTO)),-flto=auto)

#---------------------------------------------------------------------------------
# The target game.
#   AS: Pokemon Alpha Sapphire v1.4 (title id 000400000011C500), the main game.
#   OR: Pokemon Omega Ruby v1.4 (title id 000400000011C400).
#   X:  Pokemon X v1.5 (title id 0004000000055D00), experimental, overlay only.
#   Y:  Pokemon Y v1.5 (title id 0004000000055E00), experimental, overlay only.
# Each game has its own address for each function (see lib/include/core/game.h).
#---------------------------------------------------------------------------------
#---------------------------------------------------------------------------------
# The products. Each folder of the project with a .plgInfo file and a src/
# folder is a product. Its name is the name of the folder (`make myhack`).
# Its plugin file has the name of the .plgInfo file (myhack.plgInfo gives
# myhack-release.3gx). tools/new_hack.py makes a new product.
#---------------------------------------------------------------------------------
FOUND_PRODUCTS := $(foreach info,$(wildcard */*.plgInfo),\
	$(if $(wildcard $(dir $(info))src),$(patsubst %/,%,$(dir $(info)))))
# The overlay comes first.
FOUND_PRODUCTS := $(filter overlay,$(FOUND_PRODUCTS)) \
	$(sort $(filter-out overlay,$(FOUND_PRODUCTS)))

ifeq ($(GAME),X)
GAME_DEFINE   := -DGAME_XY -DGAME_X
GAME_PRODUCTS := overlay
TITLE_ID      := 0004000000055D00
GAME_PATH     ?= $(XY_GAME_PATH)
else ifeq ($(GAME),Y)
GAME_DEFINE   := -DGAME_XY -DGAME_Y
GAME_PRODUCTS := overlay
TITLE_ID      := 0004000000055E00
GAME_PATH     ?= $(Y_GAME_PATH)
else ifeq ($(GAME),OR)
GAME_DEFINE   := -DGAME_ORAS -DGAME_OMEGA_RUBY
GAME_PRODUCTS := $(FOUND_PRODUCTS)
TITLE_ID      := 000400000011C400
GAME_PATH     ?= $(OR_GAME_PATH)
else ifeq ($(GAME),AS)
GAME_DEFINE   := -DGAME_ORAS -DGAME_ALPHA_SAPPHIRE
GAME_PRODUCTS := $(FOUND_PRODUCTS)
TITLE_ID      := 000400000011C500
GAME_PATH     ?= $(ORAS_GAME_PATH)
else
$(error GAME must be X, Y, OR or AS)
endif

# The plugin folder of the game on the SD card.
ifneq ($(strip $(SDMC)),)
DEST      ?= $(SDMC)/luma/plugins/$(TITLE_ID)
endif

#---------------------------------------------------------------------------------
# One library, several plugins built on it. `make` builds them all,
# `make overlay` just one; each gets its own build directory.
#
# To add your own ROM hack, type `python tools/new_hack.py myhack`.
# See docs/tutorials/01-create-your-rom-hack.md.
#---------------------------------------------------------------------------------
PRODUCTS	:=	$(GAME_PRODUCTS)

# Every folder of lib/src (the sources are in sub-folders).
LIB_SOURCES	:=	$(shell find lib/src -type d)
LIB_INCLUDES	:=	lib/include \
				lib/src

# The settings of each product:
#   overlay/  gen6_studio_plugin.3gx: every page of the library under one menu
# The data folder of a product on the SD card (see lib/include/core/data_folder.h):
# plugin for the overlay, plugin/<product> for the others, in the folder of the game.
define PRODUCT_SETTINGS
$(1)_PSF		:=	$(firstword $(wildcard $(1)/*.plgInfo))
$(1)_TARGET		:=	$$(basename $$(notdir $$($(1)_PSF)))
$(1)_SOURCES	:=	$(LIB_SOURCES) $(shell find $(1)/src -type d)
$(1)_INCLUDES	:=	$(LIB_INCLUDES) $(1)/include
$(1)_SUBFOLDER	:=	$(if $(filter overlay,$(1)),,/$(1))
endef
$(foreach product,$(FOUND_PRODUCTS),$(eval $(call PRODUCT_SETTINGS,$(product))))

#---------------------------------------------------------------------------------
# options for code generation
#---------------------------------------------------------------------------------
ARCH	:=	-march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft

CFLAGS	:=	-mword-relocations \
 			-ffunction-sections -fdata-sections -fno-strict-aliasing \
			$(ARCH) $(BUILD_CFLAGS) $(G) \
		   -DPLUGIN_CREATOR=\"$(PLUGIN_CREATOR)\" -DPLUGIN_VERSION=\"$(PLUGIN_VERSION)\" -DPLUGIN_NAME=\"$(PLUGIN_NAME)\" \
		   -DUSE_GEN6_PLUGIN $(GAME_DEFINE) $(PRODUCT_DEFINES)

CFLAGS		+=	$(INCLUDE) -D__3DS__ $(DEFINES)

#-Wall -Wextra -Wdouble-promotion -Werror

# The plugin runs inside the memory of the game: no exceptions, no RTTI.
# -fno-threadsafe-statics: a static of a function has no guard, so no mutex
# and no abort() (see core/singleton.h). -fcheck-new: the code checks the
# result of new (core/allocation.cc gives null when the heap is full).
CXX_ONLY	:= -fno-rtti -fno-exceptions -fno-threadsafe-statics -fcheck-new \
		   -std=gnu++11
CXXFLAGS	:= $(CFLAGS) $(CXX_ONLY)

ASFLAGS		:= $(ARCH) $(G)
# With LTO, the link compiles the code: it needs the same options.
LDFLAGS		:= -T $(TOPDIR)/3gx.ld $(ARCH) $(BUILD_CFLAGS) $(CXX_ONLY) -Wl,$(WL)--gc-sections,--section-start,.text=0x07000100 #-specs=3dsx.specs

LIBS 		:=  $(BUILD_LIBS) -lm
LIBDIRS		:= 	$(CTRULIB) $(PORTLIBS)

#---------------------------------------------------------------------------------
ifeq ($(strip $(PRODUCT)),)
#---------------------------------------------------------------------------------
# top level: one recursive make per product
#---------------------------------------------------------------------------------
.PHONY: all clean re $(PRODUCTS)

all: $(PRODUCTS)

$(PRODUCTS):
	@$(MAKE) --no-print-directory PRODUCT=$@

clean:
	@echo clean ...
	@rm -fr $(foreach p,$(PRODUCTS),release-$(p) debug-$(p) release-$(p)-* debug-$(p)-*) release debug dist *.elf *.3gx *.game

# `make release-pack` builds the overlay for Alpha Sapphire and puts it in
# dist/Gen6-Studio-Plugin-<version>.zip with a README.txt.
# `make release` then publishes the zip on GitHub (`make release DRAFT=1`
# makes a draft, `make release YES=1` does not ask first).
.PHONY: release-pack release

release-pack:
	@$(MAKE) --no-print-directory GAME=AS overlay
	@$(PYTHON) tools/release.py pack --version $(PLUGIN_VERSION) \
		--plugin $(overlay_TARGET)-release.3gx \
		--pokemon-models-url "$(POKEMON_MODELS_URL)" \
		--overworld-models-url "$(OVERWORLD_MODELS_URL)" \
		--music-url "$(MUSIC_URL)" \
		--trainer-models-url "$(TRAINER_MODELS_URL)" \
		--grass-url "$(GRASS_URL)" \
		--backgrounds-url "$(BACKGROUNDS_URL)"

release: release-pack
	@$(PYTHON) tools/release.py publish --version $(PLUGIN_VERSION) \
		$(if $(DRAFT),--draft) $(if $(YES),--yes)

re: clean all

# `make run-<product>` builds one product, installs it as the plugin the
# emulator loads (always gen6_studio_plugin.3gx, so products never pile up) and
# launches the game. `make relink` is `make run-overlay`. It builds without
# LTO, because the link with LTO is slow: the plugin is a bit bigger. `make
# run-overlay LTO=1` builds as the release.
.PHONY: relink $(addprefix run-,$(PRODUCTS))

relink: run-overlay

$(addprefix run-,$(PRODUCTS)): run-%:
	@rm -f *.elf *.3gx
	@$(MAKE) --no-print-directory LTO=$(if $(filter command line,$(origin LTO)),$(LTO),0) $*
	@mkdir -p "$(DEST)"
	@cp $($*_TARGET)-release.3gx "$(DEST)/gen6_studio_plugin.3gx"
	@$(EMULATOR) $(GAME_PATH)

# `make send-<product>` builds one product and sends it by FTP to the folder of the
# plugins of the console (the FTP server of the console must run, and CONSOLE_FTP
# is set in config.mk). The console loads it the next time that the game starts.
.PHONY: $(addprefix send-,$(PRODUCTS))

$(addprefix send-,$(PRODUCTS)): send-%:
	@test -n "$(CONSOLE_FTP)" || { echo "Set CONSOLE_FTP in config.mk, like 192.168.1.94:5000"; exit 1; }
	@rm -f *.elf *.3gx
	@$(MAKE) --no-print-directory $*
	curl --silent --show-error --ftp-create-dirs -T $($*_TARGET)-release.3gx "ftp://$(CONSOLE_FTP)/luma/plugins/$(TITLE_ID)/gen6_studio_plugin.3gx"
	@echo "Sent to $(CONSOLE_FTP). Start the game again on the console."

#---------------------------------------------------------------------------------
else ifneq ($(BUILD),$(notdir $(CURDIR)))
#---------------------------------------------------------------------------------
# product level: resolve the product's sources, then build in its own directory
#---------------------------------------------------------------------------------
TARGET		:=	$($(PRODUCT)_TARGET)
SOURCES		:=	$($(PRODUCT)_SOURCES)
INCLUDES	:=	$($(PRODUCT)_INCLUDES)
PSF			:=	$($(PRODUCT)_PSF)
export PRODUCT_DEFINES	:=	-DPRODUCT_SUBFOLDER=\"$($(PRODUCT)_SUBFOLDER)\"

export VPATH	:=	$(foreach dir,$(SOURCES),$(CURDIR)/$(dir)) \
					$(foreach dir,$(DATA),$(CURDIR)/$(dir))

export DEPSDIR	:=	$(CURDIR)/$(BUILD)

CFILES			:=	$(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.c)))
CPPFILES		:=	$(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.cpp)))
CCFILES         := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.cc)))
SFILES			:=	$(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.s)))

export LD 		:= 	$(CXX)
export OFILES	:=	$(CPPFILES:.cpp=.o)  $(CCFILES:.cc=.o) $(CFILES:.c=.o) $(SFILES:.s=.o)

export INCLUDE	:=	$(foreach dir,$(INCLUDES),-I$(CURDIR)/$(dir)) \
					$(foreach dir,$(LIBDIRS),-I$(dir)/include) \
					-I$(CURDIR)/$(BUILD)

export LIBPATHS	:=	$(foreach dir,$(LIBDIRS),-L $(dir)/lib)

export PSF

# One build directory for each game: a change of GAME does not build all the
# files again.
RELEASE_DIR	:=	release-$(PRODUCT)-$(GAME)
DEBUG_DIR	:=	debug-$(PRODUCT)-$(GAME)

.PHONY: all $(RELEASE_DIR) $(DEBUG_DIR)

#---------------------------------------------------------------------------------
all: $(TARGET)-release.3gx

$(RELEASE_DIR) $(DEBUG_DIR):
	@[ -d $@ ] || mkdir -p $@

$(TARGET)-release.3gx : $(RELEASE_DIR)
	@$(MAKE) BUILD=$(RELEASE_DIR) OUTPUT=$(CURDIR)/$@ BUILD_LIBS="-lctru" WL=--strip-discarded,--strip-debug, \
	BUILD_CFLAGS="-DNDEBUG=1 -Os -fomit-frame-pointer $(LTO_FLAGS)" DEPSDIR=$(CURDIR)/$(RELEASE_DIR) \
	--no-print-directory -C $(RELEASE_DIR) -f $(CURDIR)/Makefile

$(TARGET)-debug.3gx : $(DEBUG_DIR)
	@$(MAKE) BUILD=$(DEBUG_DIR) OUTPUT=$(CURDIR)/$@ BUILD_LIBS="-lctrud" BUILD_CFLAGS="-DDEBUG=1 -Og" G=-g \
	DEPSDIR=$(CURDIR)/$(DEBUG_DIR) --no-print-directory -C $(DEBUG_DIR) -f $(CURDIR)/Makefile

#---------------------------------------------------------------------------------
else
#---------------------------------------------------------------------------------
# build directory level: compile and link
#---------------------------------------------------------------------------------

DEPENDS	:=	$(OFILES:.o=.d)

# The first rule of the file is the default goal: keep it the plugin, not the
# rules of the macro files below.
.DEFAULT_GOAL := $(OUTPUT)

#---------------------------------------------------------------------------------
# The macros of the command line (-D...). The files of the build directory do not
# depend on the Makefile, so a change of a value did not rebuild anything. Each
# group of macros has a small file with its values: the make rule writes the file
# only when a value changed, and the object files depend on it.
#   game.flag    the target game (GAME_X, GAME_Y, GAME_OMEGA_RUBY or
#                GAME_ALPHA_SAPPHIRE): all the files
#   plugin.flag  the name, the version, the creator and the data folder: the
#                files that use them
#---------------------------------------------------------------------------------
GAME_VALUES   := $(GAME_DEFINE)
PLUGIN_VALUES := $(PLUGIN_NAME) $(PLUGIN_VERSION) $(PLUGIN_CREATOR) $(PRODUCT_DEFINES)

.PHONY: FORCE
FORCE:

game.flag: FORCE
	@echo '$(GAME_VALUES)' | cmp -s - $@ || echo '$(GAME_VALUES)' > $@

plugin.flag: FORCE
	@echo '$(PLUGIN_VALUES)' | cmp -s - $@ || echo '$(PLUGIN_VALUES)' > $@

# The source files that use the macros of the plugin.
PLUGIN_USERS := $(patsubst %.cc,%.o,$(notdir $(shell grep -lE \
	'PLUGIN_(NAME|VERSION|CREATOR)|GEN6_DATA_' $(wildcard $(addsuffix /*.cc,$(VPATH))) \
	2>/dev/null)))

$(OFILES): game.flag
$(PLUGIN_USERS): plugin.flag


$(OUTPUT) : $(basename $(OUTPUT)).elf
$(basename $(OUTPUT)).elf : $(OFILES) $(basename $(OUTPUT)).game

# The plugins of all the games have the same file name: a change of GAME must
# link again, also when no object file changed.
$(basename $(OUTPUT)).game: FORCE
	@echo '$(GAME)' | cmp -s - $@ || echo '$(GAME)' > $@

#---------------------------------------------------------------------------------
# you need a rule like this for each extension you use as binary data
#---------------------------------------------------------------------------------
%.bin.o	:	%.bin
#---------------------------------------------------------------------------------
	@echo $(notdir $<)
	@$(bin2o)

#---------------------------------------------------------------------------------
%.o: %.cc
	$(SILENTMSG) $(notdir $<)
	$(ADD_COMPILE_COMMAND) add $(CXX) "$(_EXTRADEFS) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@" $<
	$(SILENTCMD)$(CXX) -MMD -MP -MF $(DEPSDIR)/$*.d $(_EXTRADEFS) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@ $(ERROR_FILTER)

#---------------------------------------------------------------------------------
%.3gx: %.elf
	@echo creating $(notdir $@)
	@sed -e 's/^Title:.*/Title: $(PLUGIN_NAME) Plugin/' -e 's/Gen6 Plugin/$(PLUGIN_NAME) Plugin/' \
		-e 's/Major:.*/Major: $(word 1,$(VERSION_NUMBERS))/' -e 's/Minor:.*/Minor: $(word 2,$(VERSION_NUMBERS))/' \
		-e 's/Revision:.*/Revision: $(word 3,$(VERSION_NUMBERS))/' $(TOPDIR)/$(PSF) > game.plgInfo
	@3gxtool -s $^ game.plgInfo $@

-include $(DEPENDS)

#---------------------------------------------------------------------------------------
endif
#---------------------------------------------------------------------------------------
